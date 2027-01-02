// The words of every email and page, in the three languages of the site, and the call to Resend.

export const TEXT = {
  en: {
    confirmSubject: "Confirm your NeonSynth sign-up",
    confirmBody: "Someone, hopefully you, signed this address up for NeonSynth updates. Press the link below to confirm. It works for 7 days.",
    confirmIgnore: "If it wasn't you, ignore this email: the address is deleted and you won't hear from us again.",
    confirmButton: "Confirm my address",
    confirmAsk: "One last step: press the button to join the NeonSynth list.",
    confirmed: "You're on the list. We'll write when there is a new NeonSynth release or news you ticked.",
    expired: "This link has expired or is incomplete. Please sign up again on the NeonSynth page.",
    unsubscribe: "Unsubscribe",
    unsubAsk: "Stop all NeonSynth emails and delete your address?",
    unsubDone: "Done. Your address is deleted and you won't get any more NeonSynth emails.",
    footer: "You get this email because you signed up for NeonSynth updates and confirmed your address.",
    back: "Back to the NeonSynth page",
    home: "https://kv244.github.io/NeonSynth/",
  },
  ro: {
    confirmSubject: "Confirmă înscrierea la NeonSynth",
    confirmBody: "Cineva, sperăm că tu, a înscris această adresă pentru noutăți despre NeonSynth. Apasă pe linkul de mai jos ca să confirmi. Este valabil 7 zile.",
    confirmIgnore: "Dacă nu ai fost tu, ignoră acest mesaj: adresa se șterge și nu îți mai scriem.",
    confirmButton: "Confirmă adresa",
    confirmAsk: "Un ultim pas: apasă butonul ca să intri pe lista NeonSynth.",
    confirmed: "Ești pe listă. Îți scriem când apare o versiune nouă NeonSynth sau o noutate pe care ai bifat-o.",
    expired: "Linkul a expirat sau este incomplet. Te rugăm să te înscrii din nou pe pagina NeonSynth.",
    unsubscribe: "Dezabonare",
    unsubAsk: "Oprești toate mesajele NeonSynth și ștergi adresa?",
    unsubDone: "Gata. Adresa ta a fost ștearsă și nu vei mai primi mesaje de la NeonSynth.",
    footer: "Primești acest mesaj pentru că te-ai înscris la noutățile NeonSynth și ți-ai confirmat adresa.",
    back: "Înapoi la pagina NeonSynth",
    home: "https://kv244.github.io/NeonSynth/ro/",
  },
  id: {
    confirmSubject: "Konfirmasi pendaftaran NeonSynth Anda",
    confirmBody: "Seseorang, semoga Anda sendiri, mendaftarkan alamat ini untuk kabar NeonSynth. Klik tautan di bawah untuk mengonfirmasi. Tautan berlaku 7 hari.",
    confirmIgnore: "Jika bukan Anda, abaikan email ini: alamat akan dihapus dan kami tidak akan menghubungi Anda lagi.",
    confirmButton: "Konfirmasi alamat saya",
    confirmAsk: "Satu langkah lagi: tekan tombol untuk bergabung dengan daftar NeonSynth.",
    confirmed: "Anda sudah terdaftar. Kami akan menulis saat ada rilis NeonSynth baru atau kabar yang Anda centang.",
    expired: "Tautan ini sudah kedaluwarsa atau tidak lengkap. Silakan mendaftar lagi di halaman NeonSynth.",
    unsubscribe: "Berhenti berlangganan",
    unsubAsk: "Hentikan semua email NeonSynth dan hapus alamat Anda?",
    unsubDone: "Selesai. Alamat Anda sudah dihapus dan Anda tidak akan menerima email NeonSynth lagi.",
    footer: "Anda menerima email ini karena mendaftar untuk kabar NeonSynth dan mengonfirmasi alamat Anda.",
    back: "Kembali ke halaman NeonSynth",
    home: "https://kv244.github.io/NeonSynth/id/",
  },
};

export const esc = (s) => String(s).replace(/[&<>"']/g, (c) =>
  ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

// Plain text -> simple HTML: blank lines split paragraphs, bare links become links.
export function textToHtml(text) {
  return String(text).trim().split(/\n\s*\n/).map((p) =>
    "<p>" + esc(p).replace(/https?:\/\/[^\s<]*[^\s<.,;:!?)]/g, (u) => `<a href="${u}">${u}</a>`)
      .replace(/\n/g, "<br>") + "</p>").join("\n");
}

export function confirmMail(lang, link) {
  const t = TEXT[lang];
  return { subject: t.confirmSubject, text: `${t.confirmBody}\n\n${link}\n\n${t.confirmIgnore}\n\nNeonSynth, a NeonResearch project`,
    html: `<p>${esc(t.confirmBody)}</p><p><a href="${esc(link)}">${esc(t.confirmButton)}</a></p><p>${esc(t.confirmIgnore)}</p><p>NeonSynth, a NeonResearch project</p>` };
}

// A release email: the body as written, then why they get it and the way out.
export function releaseMail(lang, body, unsubLink, postal) {
  const t = TEXT[lang];
  const foot = t.footer + (postal ? "\n" + postal : "");
  return { text: `${body.trim()}\n\n--\n${foot}\n${t.unsubscribe}: ${unsubLink}\n`,
    html: `${textToHtml(body)}\n<hr><p><small>${esc(foot).replace(/\n/g, "<br>")}<br><a href="${esc(unsubLink)}">${esc(t.unsubscribe)}</a></small></p>`,
    headers: { "List-Unsubscribe": `<${unsubLink}>`, "List-Unsubscribe-Post": "List-Unsubscribe=One-Click" } };
}

// Sends one email. idemKey: Resend drops a repeat with the same key for 24 hours.
export async function sendMail(env, to, mail, idemKey) {
  const headers = { Authorization: `Bearer ${env.RESEND_API_KEY}`, "Content-Type": "application/json" };
  if (idemKey) headers["Idempotency-Key"] = idemKey;
  let r;
  try {
    r = await fetch("https://api.resend.com/emails", {
      method: "POST", headers, body: JSON.stringify({ from: env.MAIL_FROM, to: [to], ...mail }) });
  } catch { return { ok: false, status: 0, error: "network" }; }
  if (r.ok) return { ok: true };
  let name = "";
  try { name = (await r.json()).name || ""; } catch {}
  return { ok: false, status: r.status, error: name || "http " + r.status };
}

// A small page with an optional one-button form. The button is there because mail scanners open links.
export function page(lang, message, button, status = 200) {
  const t = TEXT[lang];
  const form = button ? `<form method="POST"><button>${esc(button)}</button></form>` : `<p><a href="${t.home}">${esc(t.back)}</a></p>`;
  return new Response(`<!doctype html><html lang="${lang}"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<meta name="robots" content="noindex"><title>NeonSynth</title>
<style>body{background:#07110b;color:#b8f5cf;font:18px/1.5 monospace;max-width:34em;margin:15vh auto;padding:0 1em}
button{font:inherit;padding:.6em 1.2em;background:#39e6e6;color:#04110b;border:0;cursor:pointer}a{color:#39e6e6}</style>
<h1>NeonSynth</h1><p>${esc(message)}</p>${form}</html>`, { status, headers: {
    "Content-Type": "text/html; charset=utf-8", "Cache-Control": "no-store", "Referrer-Policy": "no-referrer",
    "Content-Security-Policy": "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'" } });
}
