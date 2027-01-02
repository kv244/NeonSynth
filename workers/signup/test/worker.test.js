import test from "node:test";
import assert from "node:assert/strict";
import worker, { csvCell } from "../src/index.js";

function fakeKV() {
  const m = new Map(), ttl = new Map();
  return {
    m, ttl,
    get: async (k, t) => (m.has(k) ? (t === "json" ? JSON.parse(m.get(k)) : m.get(k)) : null),
    put: async (k, v, o) => { m.set(k, v); ttl.set(k, o?.expirationTtl); },
    delete: async (k) => { m.delete(k); },
    list: async ({ prefix, cursor, limit = 1000 }) => {
      const all = [...m.keys()].filter((k) => k.startsWith(prefix)).sort(), at = Number(cursor || 0);
      const done = at + limit >= all.length;
      return { keys: all.slice(at, at + limit).map((name) => ({ name })), list_complete: done, cursor: done ? undefined : String(at + limit) };
    },
  };
}
const SITE = "https://kv244.github.io";
const env = (more) => ({ SIGNUPS: fakeKV(), ALLOWED_ORIGINS: SITE, EXPORT_TOKEN: "secret", RESEND_API_KEY: "k", MAIL_FROM: "N <n@x.test>", ...more });
const post = (fields, origin = SITE) => {
  const fd = new FormData();
  for (const [k, v] of fields) fd.append(k, v);
  return new Request("https://w.test/", { method: "POST", body: fd, headers: { Origin: origin } });
};
const admin = (path, body, token = "secret") => new Request("https://w.test" + path, {
  method: "POST", body: JSON.stringify(body ?? {}), headers: { Authorization: "Bearer " + token } });
const MSG = { campaign: "v9", topic: "desktop", messages: { en: { subject: "S", body: "Hi <b>\n\nhttps://x.test/a." } } };

// Stands in for Resend: keeps what was sent; answer(mail) may return a failure status.
let mails = [], answer = () => 200;
globalThis.fetch = async (url, init) => {
  assert.equal(url, "https://api.resend.com/emails");
  const mail = { ...JSON.parse(init.body), key: init.headers["Idempotency-Key"] }, status = answer(mail);
  if (status === 200) mails.push(mail);
  return new Response(JSON.stringify(status === 200 ? { id: "1" } : { name: "err" + status }), { status });
};
test.beforeEach(() => { mails = []; answer = () => 200; });

const linkIn = (mail) => mail.text.match(/https:\/\/w\.test\/\S+/)[0];
const click = (e, link, method = "POST") => worker.fetch(new Request(link, { method }), e);
async function join(e, email, topics = ["desktop"], lang = "en") {
  await worker.fetch(post([["email", email], ...topics.map((t) => ["topics", t]), ["language", lang]]), e);
  await click(e, linkIn(mails.pop()));
}
const csv = async (e) => (await (await worker.fetch(new Request("https://w.test/export?token=secret"), e)).text()).trim().split("\r\n");

test("a sign-up joins the list only after the button on the confirm page", async () => {
  const e = env();
  const r = await worker.fetch(post([["email", "A@b.com"], ["topics", "desktop"], ["topics", "beta"], ["language", "ro"]]), e);
  assert.equal(r.status, 200);
  assert.equal(mails[0].to[0], "a@b.com");
  assert.match(mails[0].subject, /Confirmă/);
  assert.equal((await csv(e)).length, 1);
  const link = linkIn(mails[0]);
  assert.equal(e.SIGNUPS.ttl.get("t:" + link.split("=")[1]), 604800);
  assert.match(await (await click(e, link, "GET")).text(), /<button>/);
  assert.equal((await csv(e)).length, 1, "opening the link is not enough");
  assert.equal((await click(e, link)).status, 200);
  assert.match((await csv(e))[1], /^a@b\.com,yes,,yes,ro,.*Z$/);
  assert.equal(e.SIGNUPS.ttl.get("e:a@b.com"), undefined);
});
test("repeat sign-up keeps one row, its dates and its unsubscribe link", async () => {
  const e = env();
  await join(e, "a@b.com");
  const before = await e.SIGNUPS.get("e:a@b.com", "json");
  await join(e, "A@B.com", ["beta"]);
  const after = await e.SIGNUPS.get("e:a@b.com", "json");
  assert.deepEqual([after.topics, after.unsub, after.created], [["beta"], before.unsub, before.created]);
  assert.equal((await csv(e)).length, 2);
});
test("rejects bad email, wrong origin, and hides export without token", async () => {
  const e = env();
  assert.equal((await worker.fetch(post([["email", "nope"]]), e)).status, 400);
  assert.equal((await worker.fetch(post([["email", "a@b.com"]], "https://evil.example"), e)).status, 403);
  assert.equal((await worker.fetch(new Request("https://w.test/export?token=wrong"), e)).status, 404);
  assert.equal((await worker.fetch(new Request("https://w.test/export"), { ...e, EXPORT_TOKEN: undefined })).status, 404);
  assert.equal(mails.length, 0);
});
test("honeypot stores and sends nothing", async () => {
  const e = env();
  assert.equal((await worker.fetch(post([["email", "bot@b.com"], ["botcheck", "on"]]), e)).status, 200);
  assert.equal(e.SIGNUPS.m.size + mails.length, 0);
});
test("limits: per address (silently), per day, per visitor; failure to send is reported", async () => {
  const e = env();
  for (let i = 0; i < 5; i++) assert.equal((await worker.fetch(post([["email", "a@b.com"]]), e)).status, 200);
  assert.equal(mails.length, 3);
  for (let i = 0; i < 70; i++) await worker.fetch(post([["email", `u${i}@b.com`]]), e);
  assert.equal(mails.length, 60);
  const busy = env({ LIMITER: { limit: async () => ({ success: false }) } });
  assert.equal((await worker.fetch(post([["email", "a@b.com"]]), busy)).status, 429);
  answer = () => 500;
  const f = env();
  assert.equal((await worker.fetch(post([["email", "a@b.com"]]), f)).status, 503);
  assert.equal(f.SIGNUPS.m.size, 0);
  assert.equal((await worker.fetch(post([["email", "a@b.com"]]), env({ RESEND_API_KEY: undefined }))).status, 503);
});
test("bad or missing confirm token", async () => {
  for (const q of ["", "?t=zz", "?t=" + "a".repeat(48)]) assert.equal((await click(env(), "https://w.test/confirm" + q)).status, 404);
});
test("release email reaches only confirmed people with the topic, once, with a working unsubscribe", async () => {
  const e = env();
  await join(e, "a@b.com", ["desktop"], "id");
  await join(e, "b@b.com", ["beta"]);
  await e.SIGNUPS.put("e:old@b.com", JSON.stringify({ email: "old@b.com", topics: ["desktop"], lang: "en", created: "1", updated: "1" }));
  assert.equal((await (await worker.fetch(admin("/send", { ...MSG, dryRun: true }), e)).json()).sent, 1);
  assert.equal(mails.length, 0);
  assert.equal((await (await worker.fetch(admin("/send", MSG), e)).json()).sent, 1);
  const [mail] = mails;
  assert.equal(mail.to[0], "a@b.com");
  assert.ok(mail.key.startsWith("v9-"));
  assert.match(mail.html, /Hi &lt;b&gt;.*\n<p><a href="https:\/\/x\.test\/a">https:\/\/x\.test\/a<\/a>\./s);
  const link = mail.headers["List-Unsubscribe"].slice(1, -1);
  assert.deepEqual(await (await worker.fetch(admin("/send", MSG), e)).json(), { sent: 0, already: 1, failed: 0, cursor: null });
  await click(e, link, "GET");
  assert.ok(e.SIGNUPS.m.has("e:a@b.com"), "opening the link is not enough");
  await click(e, link);
  assert.ok(!e.SIGNUPS.m.has("e:a@b.com"));
  assert.equal((await click(e, link)).status, 200);
});
test("release email pages through a long list; a limit stops it and a rerun finishes it", async () => {
  const e = env();
  for (let i = 0; i < 45; i++) await e.SIGNUPS.put(`e:u${i}@b.com`, JSON.stringify({ email: `u${i}@b.com`, topics: ["desktop"], lang: "en", confirmed: "1", unsub: "x" }));
  const run = async () => { let cursor = null, r; do { r = await (await worker.fetch(admin("/send", { ...MSG, cursor }), e)).json(); cursor = r.cursor; } while (cursor && !r.stopped); return r; };
  answer = () => (mails.length < 30 ? 200 : 429);
  assert.equal((await run()).stopped, true);
  answer = (m) => (m.to[0] === "u7@b.com" ? 422 : 200);
  await run();
  assert.equal(new Set(mails.map((m) => m.to[0])).size, mails.length);
  assert.ok(mails.length >= 44);
});
test("test copy goes to one address and leaves no trace; admin paths need the token", async () => {
  const e = env();
  assert.equal((await worker.fetch(admin("/send", { ...MSG, test: "me@b.com" }), e)).status, 200);
  assert.match(mails[0].subject, /^\[TEST\]/);
  assert.equal(e.SIGNUPS.m.size, 0);
  assert.equal((await worker.fetch(admin("/send", MSG, "no"), e)).status, 404);
  assert.equal((await worker.fetch(admin("/reconfirm", {}, "no"), e)).status, 404);
  assert.equal((await worker.fetch(admin("/send", { ...MSG, messages: {} }), e)).status, 400);
});
test("reconfirm asks old addresses once and lets them lapse", async () => {
  const e = env();
  await e.SIGNUPS.put("e:old@b.com", JSON.stringify({ email: "old@b.com", topics: ["desktop"], lang: "en", created: "2026", updated: "2026" }));
  assert.deepEqual(await (await worker.fetch(admin("/reconfirm"), e)).json(), { asked: 1, failed: 0 });
  assert.equal(e.SIGNUPS.ttl.get("e:old@b.com"), 604800);
  assert.deepEqual(await (await worker.fetch(admin("/reconfirm"), e)).json(), { asked: 0, failed: 0 });
  await click(e, linkIn(mails[0]));
  const row = await e.SIGNUPS.get("e:old@b.com", "json");
  assert.ok(row.confirmed && row.created === "2026");
  assert.equal(e.SIGNUPS.ttl.get("e:old@b.com"), undefined);
});
test("csv cells neutralise formulas and quote commas", () => {
  assert.equal(csvCell("=1+1"), "'=1+1");
  assert.equal(csvCell('a,"b"'), '"a,""b"""');
});
