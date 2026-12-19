// NeonSynth sign-up Worker.
//   POST /        form POST from the site (multipart, urlencoded or JSON) -> stored in KV
//   GET  /export  CSV of all sign-ups, only with the EXPORT_TOKEN secret
// One KV key per address (lower-cased), so a repeat sign-up updates the row instead of adding one.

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

  const key = "e:" + email;
  const prev = await env.SIGNUPS.get(key, "json");
  const now = new Date().toISOString();
  await env.SIGNUPS.put(key, JSON.stringify({
    email, topics, lang, created: prev?.created || now, updated: now,
  }));
  return json({ success: true }, 200, cors);
}

export async function handleExport(request, env) {
  const url = new URL(request.url);
  const auth = request.headers.get("Authorization") || "";
  const given = auth.startsWith("Bearer ") ? auth.slice(7) : url.searchParams.get("token") || "";
  if (!env.EXPORT_TOKEN || !safeEqual(given, env.EXPORT_TOKEN)) {
    return new Response("Not found", { status: 404 });
  }
  const rows = [];
  let cursor;
  do {
    const page = await env.SIGNUPS.list({ prefix: "e:", cursor });
    const vals = await Promise.all(page.keys.map((k) => env.SIGNUPS.get(k.name, "json")));
    rows.push(...vals.filter(Boolean));
    cursor = page.list_complete ? undefined : page.cursor;
  } while (cursor);
  rows.sort((a, b) => a.created.localeCompare(b.created));
  const head = ["email", "desktop", "ios", "beta", "language", "first_signed_up", "last_updated"];
  const lines = [head.join(",")].concat(rows.map((r) =>
    [r.email, ...TOPICS.map((t) => (r.topics.includes(t) ? "yes" : "")), r.lang, r.created, r.updated]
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
    if (request.method === "GET" && pathname === "/export") return handleExport(request, env);
    return new Response("Not found", { status: 404 });
  },
};
