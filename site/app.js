(() => {
  const htmlLang = document.documentElement.lang;
  const lang = htmlLang === "ro" || htmlLang === "id" ? htmlLang : "en";
  const STR = {
    en: {
      unavailable: "Headlines are unavailable right now. Read the sources directly: ",
      updated: (when) => "LIVE FEED // refreshed " + when + " // articles belong to their publishers",
      noEndpoint: "Form endpoint not configured yet (set action in site/index.html).",
      submitting: "Submitting...",
      ok: "Subscribed. Thank you for joining the NeonSynth list.",
      fail: "Could not submit right now. Please try again later.",
      network: "Network error while submitting. Please try again.",
      visitors: "Visitors",
      downloads: "Installer downloads",
      consentOwn: "We use your email only to send the NeonSynth updates you tick above (desktop releases, iOS waitlist, beta calls). Reply to any message to unsubscribe. Your address and ticks are stored on our own Cloudflare account and never shared.",
      consent: "We use your email only to send the NeonSynth updates you tick above (desktop releases, iOS waitlist, beta calls). Reply to any message to unsubscribe. The form is processed by Web3Forms, which passes your address on to us.",
    },
    ro: {
      unavailable: "Titlurile nu sunt disponibile momentan. Citește sursele direct: ",
      updated: (when) => "FLUX LIVE // actualizat " + when + " // articolele aparțin editorilor lor",
      noEndpoint: "Endpoint-ul formularului nu este configurat încă (setează action în site/ro/index.html).",
      submitting: "Se trimite...",
      ok: "Te-ai înscris. Mulțumim că te-ai alăturat listei NeonSynth.",
      fail: "Momentan nu am putut trimite formularul. Încearcă din nou mai târziu.",
      network: "Eroare de rețea la trimitere. Încearcă din nou.",
      visitors: "Vizitatori",
      downloads: "Descărcări instalator",
      consentOwn: "Folosim adresa ta de e-mail doar pentru a-ți trimite noutățile NeonSynth bifate mai sus (lansări desktop, lista de așteptare iOS, apeluri pentru beta testare). Te poți dezabona oricând răspunzând la orice mesaj. Adresa și opțiunile tale sunt păstrate în propriul nostru cont Cloudflare și nu sunt date nimănui.",
      consent: "Folosim adresa ta de e-mail doar pentru a-ți trimite noutățile NeonSynth bifate mai sus (lansări desktop, lista de așteptare iOS, apeluri pentru beta testare). Te poți dezabona oricând răspunzând la orice mesaj. Formularul este procesat de Web3Forms, care ne trimite adresa ta.",
    },
    id: {
      unavailable: "Berita tidak tersedia saat ini. Baca langsung dari sumbernya: ",
      updated: (when) => "FEED LANGSUNG // diperbarui " + when + " // artikel milik penerbitnya",
      noEndpoint: "Endpoint formulir belum dikonfigurasi (atur action di site/id/index.html).",
      submitting: "Mengirim...",
      ok: "Berhasil mendaftar. Terima kasih telah bergabung dengan daftar NeonSynth.",
      fail: "Tidak dapat mengirim saat ini. Coba lagi nanti.",
      network: "Kesalahan jaringan saat mengirim. Coba lagi.",
      visitors: "Pengunjung",
      downloads: "Unduhan installer",
      consentOwn: "Kami hanya memakai alamat email Anda untuk mengirim kabar NeonSynth yang Anda centang di atas (rilis desktop, daftar tunggu iOS, ajakan uji beta). Anda dapat berhenti berlangganan kapan saja dengan membalas pesan apa pun. Alamat dan pilihan Anda disimpan di akun Cloudflare kami sendiri dan tidak dibagikan.",
      consent: "Kami hanya memakai alamat email Anda untuk mengirim kabar NeonSynth yang Anda centang di atas (rilis desktop, daftar tunggu iOS, ajakan uji beta). Anda dapat berhenti berlangganan kapan saja dengan membalas pesan apa pun. Formulir ini diproses oleh Web3Forms, yang meneruskan alamat Anda kepada kami.",
    },
  }[lang];
  const dateLocale = { en: undefined, ro: "ro-RO", id: "id-ID" }[lang];

  const scanBtn = document.getElementById("scanlines-btn");
  if (scanBtn) {
    scanBtn.addEventListener("click", () => {
      const on = document.body.classList.toggle("scanlines-on");
      scanBtn.setAttribute("aria-pressed", String(on));
    });
  }

  const menuBtn = document.querySelector(".menu-toggle");
  const nav = document.getElementById("primary-nav");
  if (menuBtn && nav) {
    menuBtn.addEventListener("click", () => {
      const open = nav.classList.toggle("open");
      menuBtn.setAttribute("aria-expanded", String(open));
    });
    nav.querySelectorAll("a").forEach((link) => {
      link.addEventListener("click", () => {
        nav.classList.remove("open");
        menuBtn.setAttribute("aria-expanded", "false");
      });
    });
  }

  const players = Array.from(document.querySelectorAll("audio"));
  players.forEach((audio) => {
    audio.addEventListener("play", () => {
      players.forEach((other) => {
        if (other !== audio && !other.paused) other.pause();
      });
    });
  });

  const newsGrid = document.getElementById("news-grid");
  if (newsGrid) {
    const accents = ["cyan", "magenta", "amber"];
    const fallback = [
      ["CDM", "https://cdm.link/"],
      ["Synth Anatomy", "https://synthanatomy.com/"],
      ["Mixmag", "https://mixmag.net/"],
    ];
    const safeUrl = (u) => typeof u === "string" && /^https?:\/\//.test(u);
    const showFallback = () => {
      newsGrid.textContent = "";
      const p = document.createElement("p");
      p.className = "muted";
      p.append(STR.unavailable);
      fallback.forEach(([name, url], i) => {
        const a = document.createElement("a");
        a.href = url;
        a.target = "_blank";
        a.rel = "noopener noreferrer";
        a.textContent = name;
        p.append(a);
        if (i < fallback.length - 1) p.append(", ");
      });
      newsGrid.append(p);
    };

    fetch(newsGrid.dataset.src || "./news.json", { cache: "no-cache" })
      .then((res) => {
        if (!res.ok) throw new Error("news.json " + res.status);
        return res.json();
      })
      .then((data) => {
        const sources = (data.sources || []).filter((s) => s.items && s.items.length);
        if (!sources.length) {
          showFallback();
          return;
        }
        newsGrid.textContent = "";
        sources.forEach((src, idx) => {
          const card = document.createElement("article");
          card.className = "card news-card news-" + accents[idx % accents.length];
          const tag = document.createElement("span");
          tag.className = "tag";
          tag.textContent = "// " + src.name.toUpperCase();
          const h3 = document.createElement("h3");
          if (safeUrl(src.home)) {
            const home = document.createElement("a");
            home.href = src.home;
            home.target = "_blank";
            home.rel = "noopener noreferrer";
            home.textContent = src.name;
            h3.append(home);
          } else {
            h3.textContent = src.name;
          }
          const ul = document.createElement("ul");
          ul.className = "news-list";
          src.items.forEach((item) => {
            if (!safeUrl(item.url)) return;
            const li = document.createElement("li");
            const a = document.createElement("a");
            a.href = item.url;
            a.target = "_blank";
            a.rel = "noopener noreferrer";
            a.textContent = item.title;
            li.append(a);
            if (item.published) {
              const d = new Date(item.published);
              if (!isNaN(d)) {
                const when = document.createElement("span");
                when.className = "news-date";
                when.textContent = d.toLocaleDateString(dateLocale, { month: "short", day: "numeric" });
                li.append(when);
              }
            }
            ul.append(li);
          });
          card.append(tag, h3, ul);
          newsGrid.append(card);
        });
        const updated = document.getElementById("news-updated");
        if (updated && data.generated) {
          const g = new Date(data.generated);
          if (!isNaN(g)) updated.textContent = STR.updated(g.toLocaleString(dateLocale));
        }
      })
      .catch(showFallback);
  }

  // Signup form: Web3Forms (https://web3forms.com). The access key is public by design.
  // SIGNUP_ENDPOINT: URL of our own Cloudflare Worker (workers/signup, see its README). While it is
  // empty the form posts to Web3Forms as before. A form with a real action attribute keeps posting there.
  const form = document.getElementById("signup-form");
  const status = document.getElementById("form-status");
  if (form && status) {
    const WEB3FORMS = "https://api.web3forms.com/submit";
    const SIGNUP_ENDPOINT = "";
    const ACCESS_KEY = "e584b2ea-fec1-4160-9459-9f8ffb5d9a01";

    // Honeypot: hidden from people, ticked by bots that fill every field; Web3Forms drops those.
    const trap = document.createElement("input");
    trap.type = "checkbox";
    trap.name = "botcheck";
    trap.tabIndex = -1;
    trap.autocomplete = "off";
    trap.setAttribute("aria-hidden", "true");
    trap.style.display = "none";
    form.append(trap);

    // What the address is used for, how to leave, and who handles the form.
    const consent = document.createElement("p");
    consent.className = "muted form-consent";
    consent.textContent = SIGNUP_ENDPOINT ? STR.consentOwn : STR.consent;
    status.before(consent);

    form.addEventListener("submit", async (e) => {
      e.preventDefault();
      let action = form.getAttribute("action") || "";
      if (SIGNUP_ENDPOINT) action = SIGNUP_ENDPOINT;
      else if (!action || action === "YOUR_FORM_ENDPOINT") action = WEB3FORMS;
      status.textContent = STR.submitting;
      try {
        const data = new FormData(form);
        if (action === SIGNUP_ENDPOINT) {
          data.set("language", lang);
        } else if (action === WEB3FORMS) {
          const topics = Array.from(form.querySelectorAll('input[name="topics"]:checked')).map((box) => box.value);
          data.delete("topics");
          data.set("topics", topics.join(", ") || "none ticked");
          data.set("access_key", ACCESS_KEY);
          data.set("subject", "NeonSynth waitlist signup (" + lang + ")");
          data.set("from_name", "NeonSynth site");
          data.set("language", lang);
        }
        const res = await fetch(action, {
          method: "POST",
          body: data,
          headers: { Accept: "application/json" },
        });
        let body = {};
        try { body = await res.json(); } catch {}
        if (res.ok && body.success !== false) {
          form.reset();
          status.textContent = STR.ok;
        } else {
          status.textContent = STR.fail;
        }
      } catch {
        status.textContent = STR.network;
      }
    });
  }

  // Visitor counter (Abacus, abacus.jasoncameron.dev). One shared count for all
  // languages. A browser adds 1 at most once every 24 hours; other loads only read.
  const footer = document.querySelector(".site-footer");
  if (footer) {
    const COUNTER = "https://abacus.jasoncameron.dev";
    const NS = "kv244.github.io-neonsynth";
    const KEY = "visits";
    const DAY = 24 * 60 * 60 * 1000;
    const box = document.createElement("p");
    box.className = "visitor-counter";
    box.hidden = true;
    const label = document.createElement("span");
    label.textContent = STR.visitors;
    const num = document.createElement("span");
    num.className = "vc-num";
    box.append(label, num);
    footer.append(box);

    let shouldCount = true;
    try {
      const last = Number(localStorage.getItem("neonsynth-visit") || 0);
      shouldCount = !last || Date.now() - last > DAY;
    } catch {
      shouldCount = true;
    }

    fetch(COUNTER + (shouldCount ? "/hit/" : "/get/") + NS + "/" + KEY, { cache: "no-store" })
      .then((res) => {
        if (!res.ok) throw new Error("counter " + res.status);
        return res.json();
      })
      .then((data) => {
        if (typeof data.value !== "number") throw new Error("bad counter");
        num.textContent = data.value.toLocaleString(dateLocale);
        box.hidden = false;
        if (shouldCount) {
          try { localStorage.setItem("neonsynth-visit", String(Date.now())); } catch {}
        }
      })
      .catch(() => { box.hidden = true; });
  }

  // Installer downloads: the latest dated rows of downloads.csv on the stats branch
  // (written daily by .github/workflows/download-stats.yml), assets ending -Setup.exe only.
  // Shown with the snapshot's date; hidden if the file can't be read.
  if (footer) {
    const CSV = "https://raw.githubusercontent.com/kv244/NeonSynth/stats/downloads.csv";
    const dbox = document.createElement("p");
    dbox.className = "visitor-counter";
    dbox.hidden = true;
    const dlabel = document.createElement("span");
    dlabel.textContent = STR.downloads;
    const dnum = document.createElement("span");
    dnum.className = "vc-num";
    dbox.append(dlabel, dnum);
    footer.append(dbox);

    fetch(CSV, { cache: "no-cache" })
      .then((res) => {
        if (!res.ok) throw new Error("stats " + res.status);
        return res.text();
      })
      .then((text) => {
        const rows = text.trim().split("\n").slice(1)
          .map((line) => line.split(",").map((cell) => cell.replace(/"/g, "")));
        const latest = rows.reduce((max, r) => (r[0] > max ? r[0] : max), "");
        const total = rows
          .filter((r) => r[0] === latest && /-Setup\.exe$/.test(r[2]))
          .reduce((sum, r) => sum + (Number(r[3]) || 0), 0);
        if (!latest || !total) throw new Error("no stats");
        dnum.textContent = total.toLocaleString(dateLocale) + " (" + latest + ")";
        dbox.hidden = false;
      })
      .catch(() => { dbox.hidden = true; });
  }
})();
