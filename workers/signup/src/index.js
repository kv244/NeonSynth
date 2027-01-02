// NeonSynth sign-up Worker.
//   POST /             form POST from the site -> a confirmation email; nothing joins the list yet
//   GET, POST /confirm      the link in that email: a page with a button, then the address is on the list
//   GET, POST /unsubscribe  the link in every release email (POST also serves the mail apps' one-click)
// With the EXPORT_TOKEN secret only:
//   GET  /export       CSV of the list
//   POST /reconfirm    sends the confirmation email to addresses stored before confirmation existed
//   POST /send         sends a release email, one page of the list per call (scripts/send_release_email.py)
//
// KV keys:  e:<email>  a person on the list        u:<token>  unsubscribe token -> email
//           t:<token>  sign-up awaiting a click, gone after 7 days
//           p:<email>  how many confirmation emails an address got lately
//           d:<day>    confirmation emails sent that day      s:<campaign>:<hash>  release email sent

import { TEXT, confirmMail, page, releaseMail, sendMail } from "./mail.js";

const DAY = 86400;
const MAX_PER_ADDRESS = 3;      // confirmation emails to one address in 7 days
const MAX_PER_DAY = 60;         // confirmation emails in all; Resend's free plan allows 100 emails a day
const SEND_PAGE = 20;           // release emails per /send call (a free Worker may make 50 requests a call)

const TOPICS = ["desktop", "ios", "beta"];
const LANGS = ["en", "ro", "id"];
const EMAIL_RE = /^[^\s@<>",;:]{1,64}@[^\s@<>",;:]+\.[^\s@<>",;:]{2,}$/;

export function parseOrigins(env) {
  return String(env.ALLOWED_ORIGINS || "").split(",").map((s) => s.trim()).filter(Boolean);
}

function corsHeaders(origin, env) {
  const ok = origin && parseOrigins(env).includes(origin);
  return ok
    ? { "Access-Control-Allow-Origin": origin, "Access-Control-Allow-Methods": "POST, OPTIONS",
        "Access-Control-Allow-Headers": "Content-Type", "Vary": "Origin" }
    : { "Vary": "Origin" };
}

function json(body, status, extra) {
  return new Response(JSON.stringify(body), {
    status,
    headers: { "Content-Type": "application/json", "Cache-Control": "no-store", ...extra },
  });
}

// CSV cell; a leading = + - @ would be run as a formula by Excel, so it gets a ' in front.
export function csvCell(v) {
  let s = String(v ?? "");
  if (/^[=+\-@\t\r]/.test(s)) s = "'" + s;
  return /[",\n\r]/.test(s) ? '"' + s.replace(/"/g, '""') + '"' : s;
}

function safeEqual(a, b) {
  const x = new TextEncoder().encode(a), y = new TextEncoder().encode(b);
  let diff = x.length ^ y.length;
  for (let i = 0; i < Math.max(x.length, y.length); i++) diff |= (x[i] || 0) ^ (y[i] || 0);
  return diff === 0;
}

async function readFields(request) {
  const type = request.headers.get("Content-Type") || "";
  if (type.includes("application/json")) {
    const j = await request.json();
    return { get: (k) => (j[k] == null ? null : String(j[k])),
             getAll: (k) => [].concat(j[k] ?? []).map(String) };
  }
  return await request.formData();
}

export async function handlePost(request, env) {
  const origin = request.headers.get("Origin") || "";
  const cors = corsHeaders(origin, env);
  if (!origin || !cors["Access-Control-Allow-Origin"]) return json({ success: false, error: "origin" }, 403, cors);

  let f;
  try { f = await readFields(request); } catch { return json({ success: false, error: "bad request" }, 400, cors); }

  // Honeypot: the page adds a hidden "botcheck" box; bots tick it. Pretend success, store nothing.
  const trap = f.get("botcheck");
  if (trap && trap !== "false" && trap !== "0") return json({ success: true }, 200, cors);

  const email = String(f.get("email") || "").trim().toLowerCase();
  if (email.length > 254 || !EMAIL_RE.test(email)) return json({ success: false, error: "email" }, 400, cors);

  // "topics" may arrive as repeated fields or one comma-separated value; keep only known ones.
  const raw = f.getAll("topics").flatMap((t) => String(t).split(","));
  const topics = TOPICS.filter((t) => raw.map((x) => x.trim()).includes(t));
  const lang = LANGS.includes(f.get("language")) ? f.get("language") : "en";

  if (!env.RESEND_API_KEY) return json({ success: false, error: "not set up" }, 503, cors);
  if (env.LIMITER) {
    const ip = request.headers.get("CF-Connecting-IP") || "none";
    if (!(await env.LIMITER.limit({ key: ip })).success) return json({ success: false, error: "busy" }, 429, cors);
  }
  const r = await askToConfirm(env, new URL(request.url).origin, { email, topics, lang });
  // An address at its limit gets the same answer as any other, so the form tells nobody who signed up.
  return r === "ok" || r === "limit" ? json({ success: true }, 200, cors) : json({ success: false, error: r }, 503, cors);
}

const newToken = () => [...crypto.getRandomValues(new Uint8Array(24))].map((b) => b.toString(16).padStart(2, "0")).join("");
const isToken = (t) => /^[0-9a-f]{48}$/.test(t || "");

async function askToConfirm(env, base, who) {
  const pKey = "p:" + who.email, dKey = "d:" + new Date().toISOString().slice(0, 10);
  const sent = Number(await env.SIGNUPS.get(pKey)) || 0;
  if (sent >= MAX_PER_ADDRESS) return "limit";
  const today = Number(await env.SIGNUPS.get(dKey)) || 0;
  if (today >= MAX_PER_DAY) return "busy";
  const token = newToken();
  await env.SIGNUPS.put("t:" + token, JSON.stringify(who), { expirationTtl: 7 * DAY });
  const r = await sendMail(env, who.email, confirmMail(who.lang, `${base}/confirm?t=${token}`));
  if (!r.ok) {
    console.error("confirmation email failed:", r.status, r.error);
    await env.SIGNUPS.delete("t:" + token);
    return "mail";
  }
  try {
    await env.SIGNUPS.put(pKey, String(sent + 1), { expirationTtl: 7 * DAY });
    await env.SIGNUPS.put(dKey, String(today + 1), { expirationTtl: 2 * DAY });
  } catch { /* KV takes one write a second per key; a missed count is harmless */ }
  return "ok";
}

export async function handleConfirm(request, env) {
  const token = new URL(request.url).searchParams.get("t");
  const who = isToken(token) ? await env.SIGNUPS.get("t:" + token, "json") : null;
  if (!who) return page("en", TEXT.en.expired, null, 404);
  const t = TEXT[who.lang];
  if (request.method === "GET") return page(who.lang, t.confirmAsk, t.confirmButton);
  const key = "e:" + who.email, prev = await env.SIGNUPS.get(key, "json");
  const now = new Date().toISOString(), unsub = prev?.unsub || newToken();
  await env.SIGNUPS.put("u:" + unsub, who.email);
  await env.SIGNUPS.put(key, JSON.stringify({ ...who, created: prev?.created || now, updated: now,
    confirmed: prev?.confirmed || now, unsub }));
  return page(who.lang, t.confirmed);
}

export async function handleUnsubscribe(request, env) {
  const token = new URL(request.url).searchParams.get("u");
  const email = isToken(token) ? await env.SIGNUPS.get("u:" + token) : null;
  if (!email) return page("en", TEXT.en.unsubDone);      // already gone: say so, whoever asks
  const row = await env.SIGNUPS.get("e:" + email, "json");
  const lang = row?.lang || "en", t = TEXT[lang];
  if (request.method === "GET") return page(lang, t.unsubAsk, t.unsubscribe);
  await env.SIGNUPS.delete("e:" + email);
  await env.SIGNUPS.delete("u:" + token);
  return page(lang, t.unsubDone);
}

const hasToken = (request, env) => {
  const auth = request.headers.get("Authorization") || "";
  return Boolean(env.EXPORT_TOKEN) && auth.startsWith("Bearer ") && safeEqual(auth.slice(7), env.EXPORT_TOKEN);
};

async function rowsOf(env, opts) {
  const list = await env.SIGNUPS.list({ prefix: "e:", ...opts });
  const rows = (await Promise.all(list.keys.map((k) => env.SIGNUPS.get(k.name, "json")))).filter(Boolean);
  return { rows, cursor: list.list_complete ? null : list.cursor };
}

// Addresses from before confirmation existed: ask each once; without a click the row goes after 7 days.
export async function handleReconfirm(request, env) {
  const base = new URL(request.url).origin, out = { asked: 0, failed: 0 };
  for (let cursor; ;) {
    const pageOf = await rowsOf(env, { cursor, limit: SEND_PAGE });
    for (const row of pageOf.rows) {
      if (row.confirmed || row.asked) continue;
      const { email, topics, lang } = row;
      if ((await askToConfirm(env, base, { email, topics, lang })) !== "ok") { out.failed++; continue; }
      await env.SIGNUPS.put("e:" + email, JSON.stringify({ ...row, asked: true }), { expirationTtl: 7 * DAY });
      out.asked++;
    }
    cursor = pageOf.cursor;
    if (!cursor || out.asked + out.failed >= SEND_PAGE) return json(out, 200);
  }
}

const sha = async (s) => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s)))]
  .map((b) => b.toString(16).padStart(2, "0")).join("");

// Body: { campaign, topic, messages: { en: {subject, body}, ro?, id? }, cursor?, dryRun?, test? }
// test = an address: one copy of each language there, nothing recorded. dryRun: count only.
export async function handleSend(request, env) {
  let b;
  try { b = await request.json(); } catch { return json({ error: "bad request" }, 400); }
  const good = (m) => m && typeof m.subject === "string" && m.subject && typeof m.body === "string" && m.body;
  if (!/^[\w.-]{1,60}$/.test(b.campaign || "") || !["desktop", "beta"].includes(b.topic) || !good(b.messages?.en) ||
      LANGS.some((l) => b.messages[l] && !good(b.messages[l]))) return json({ error: "bad request" }, 400);
  if (!env.RESEND_API_KEY) return json({ error: "RESEND_API_KEY is not set" }, 503);
  const base = new URL(request.url).origin;
  const mailFor = (lang, unsub) => {
    const l = b.messages[lang] ? lang : "en", m = b.messages[l];
    return { subject: m.subject, ...releaseMail(l, m.body, `${base}/unsubscribe?u=${unsub}`, env.POSTAL_ADDRESS) };
  };
  if (b.test) {
    if (!EMAIL_RE.test(b.test)) return json({ error: "bad test address" }, 400);
    for (const l of LANGS.filter((x) => b.messages[x])) {
      const mail = mailFor(l, "test");
      const r = await sendMail(env, b.test, { ...mail, subject: "[TEST] " + mail.subject });
      if (!r.ok) return json({ error: r.error }, 502);
    }
    return json({ sent: LANGS.filter((x) => b.messages[x]).length }, 200);
  }
  const { rows, cursor } = await rowsOf(env, { cursor: b.cursor || undefined, limit: SEND_PAGE });
  const out = { sent: 0, already: 0, failed: 0, cursor };
  for (const row of rows) {
    if (!row.confirmed || !row.unsub || !row.topics.includes(b.topic)) continue;
    const hash = await sha(row.email), mark = `s:${b.campaign}:${hash}`;
    if (await env.SIGNUPS.get(mark)) { out.already++; continue; }
    if (b.dryRun) { out.sent++; continue; }
    const r = await sendMail(env, row.email, mailFor(row.lang, row.unsub), `${b.campaign}-${hash}`);
    if (r.ok) { await env.SIGNUPS.put(mark, "1", { expirationTtl: 180 * DAY }); out.sent++; continue; }
    console.error("release email failed:", r.status, r.error);
    out.failed++; out.error = r.error;
    // Limit, key or network trouble hits everyone: stop here. A bad single address does not.
    if (![400, 422].includes(r.status)) { out.stopped = true; break; }
  }
  return json(out, 200);
}

export async function handleExport(request, env) {
  const url = new URL(request.url);
  const auth = request.headers.get("Authorization") || "";
  const given = auth.startsWith("Bearer ") ? auth.slice(7) : url.searchParams.get("token") || "";
  if (!env.EXPORT_TOKEN || !safeEqual(given, env.EXPORT_TOKEN)) {
    return new Response("Not found", { status: 404 });
  }
  const rows = [];
  for (let cursor; ;) {
    const part = await rowsOf(env, { cursor });
    rows.push(...part.rows);
    cursor = part.cursor;
    if (!cursor) break;
  }
  rows.sort((a, b) => a.created.localeCompare(b.created));
  const head = ["email", "desktop", "ios", "beta", "language", "first_signed_up", "last_updated", "confirmed"];
  const lines = [head.join(",")].concat(rows.map((r) =>
    [r.email, ...TOPICS.map((t) => (r.topics.includes(t) ? "yes" : "")), r.lang, r.created, r.updated, r.confirmed || ""]
      .map(csvCell).join(",")));
  const day = new Date().toISOString().slice(0, 10);
  return new Response(lines.join("\r\n") + "\r\n", {
    headers: { "Content-Type": "text/csv; charset=utf-8",
               "Content-Disposition": `attachment; filename="neonsynth-signups-${day}.csv"`,
               "Cache-Control": "no-store" },
  });
}

export default {
  async fetch(request, env) {
    const { pathname } = new URL(request.url);
    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: corsHeaders(request.headers.get("Origin") || "", env) });
    }
    if (request.method === "POST" && pathname === "/") return handlePost(request, env);
    const click = request.method === "GET" || request.method === "POST";
    if (click && pathname === "/confirm") return handleConfirm(request, env);
    if (click && pathname === "/unsubscribe") return handleUnsubscribe(request, env);
    if (request.method === "POST" && pathname === "/reconfirm" && hasToken(request, env)) return handleReconfirm(request, env);
    if (request.method === "POST" && pathname === "/send" && hasToken(request, env)) return handleSend(request, env);
    if (request.method === "GET" && pathname === "/export") return handleExport(request, env);
    return new Response("Not found", { status: 404 });
  },
};
