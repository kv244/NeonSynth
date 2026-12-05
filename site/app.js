(() => {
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
  }

  const players = Array.from(document.querySelectorAll("audio"));
  players.forEach((audio) => {
    audio.addEventListener("play", () => {
      players.forEach((other) => {
        if (other !== audio && !other.paused) other.pause();
      });
    });
  });

  const form = document.getElementById("signup-form");
  const status = document.getElementById("form-status");
  if (form && status) {
    form.addEventListener("submit", async (e) => {
      e.preventDefault();
      const action = form.getAttribute("action") || "";
      if (!action || action === "YOUR_FORM_ENDPOINT") {
        status.textContent = "Form endpoint not configured yet (set action in site/index.html).";
        return;
      }
      status.textContent = "Submitting...";
      try {
        const res = await fetch(action, {
          method: "POST",
          body: new FormData(form),
          headers: { Accept: "application/json" },
        });
        if (res.ok) {
          form.reset();
          status.textContent = "Subscribed. Thank you for joining the NeonSynth list.";
        } else {
          status.textContent = "Could not submit right now. Please try again later.";
        }
      } catch {
        status.textContent = "Network error while submitting. Please try again.";
      }
    });
  }
})();
