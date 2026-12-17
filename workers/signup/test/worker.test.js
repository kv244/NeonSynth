import test from "node:test";
import assert from "node:assert/strict";
import worker, { csvCell } from "../src/index.js";

function fakeKV() {
  const m = new Map();
  return {
    get: async (k, t) => (m.has(k) ? (t === "json" ? JSON.parse(m.get(k)) : m.get(k)) : null),
    put: async (k, v) => { m.set(k, v); },
    list: async ({ prefix }) => ({ keys: [...m.keys()].filter((k) => k.startsWith(prefix)).map((name) => ({ name })), list_complete: true }),
  };
}
const env = () => ({ SIGNUPS: fakeKV(), ALLOWED_ORIGINS: "https://kv244.github.io", EXPORT_TOKEN: "secret" });
const post = (fields, origin = "https://kv244.github.io") => {
  const fd = new FormData();
  for (const [k, v] of fields) fd.append(k, v);
  return new Request("https://w.test/", { method: "POST", body: fd, headers: { Origin: origin } });
};

test("stores a sign-up and exports it as CSV", async () => {
  const e = env();
  const r = await worker.fetch(post([["email", "A@b.com"], ["topics", "desktop"], ["topics", "beta"], ["language", "ro"]]), e);
  assert.equal(r.status, 200);
  const csv = await (await worker.fetch(new Request("https://w.test/export?token=secret"), e)).text();
  assert.match(csv, /^email,desktop,ios,beta,language/);
  assert.match(csv, /a@b\.com,yes,,yes,ro,/);
});
test("repeat sign-up keeps one row", async () => {
  const e = env();
  await worker.fetch(post([["email", "a@b.com"]]), e);
  await worker.fetch(post([["email", "A@B.com"], ["topics", "ios"]]), e);
  const csv = await (await worker.fetch(new Request("https://w.test/export", { headers: { Authorization: "Bearer secret" } }), e)).text();
  assert.equal(csv.trim().split("\r\n").length, 2);
});
test("rejects bad email, wrong origin, and hides export without token", async () => {
  const e = env();
  assert.equal((await worker.fetch(post([["email", "nope"]]), e)).status, 400);
  assert.equal((await worker.fetch(post([["email", "a@b.com"]], "https://evil.example"), e)).status, 403);
  assert.equal((await worker.fetch(new Request("https://w.test/export?token=wrong"), e)).status, 404);
  assert.equal((await worker.fetch(new Request("https://w.test/export"), { ...e, EXPORT_TOKEN: undefined })).status, 404);
});
test("honeypot stores nothing", async () => {
  const e = env();
  const r = await worker.fetch(post([["email", "bot@b.com"], ["botcheck", "on"]]), e);
  assert.equal(r.status, 200);
  const csv = await (await worker.fetch(new Request("https://w.test/export?token=secret"), e)).text();
  assert.equal(csv.trim().split("\r\n").length, 1);
});
test("csv cells neutralise formulas and quote commas", () => {
  assert.equal(csvCell("=1+1"), "'=1+1");
  assert.equal(csvCell('a,"b"'), '"a,""b"""');
});
