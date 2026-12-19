#!/usr/bin/env python3
"""Pages build step: download redirect pages and the Cloudflare Web Analytics beacon.

Usage: build_download_pages.py SITE_DIR VERSION

The site's download buttons point at /download/<kind>/ pages on the site itself. Each page
redirects to the GitHub release asset after a short pause, so Cloudflare Web Analytics (which
counts page views, not clicks) records one view per download, with the visitor's country. The
daily stats email (scripts/download_stats_email.py) counts those views: its default path filter
is %download%, which matches these pages.

The pages are noindex and not in the sitemap. The beacon is added to every HTML page when the
environment variable CF_BEACON_TOKEN (the site token from Cloudflare Web Analytics) is set;
otherwise the placeholder comment is simply removed.
"""
import html
import os
import pathlib
import sys

REL = "https://github.com/kv244/NeonSynth/releases"
HOME = "https://kv244.github.io/NeonSynth/"


def targets(ver):
    return {
        "installer": (f"{REL}/download/v{ver}/NeonSynth-{ver}-Windows-Setup.exe", "the Windows installer"),
        "manual": (f"{REL}/download/v{ver}/NeonSynth-User-Manual-{ver}.pdf", "the user manual"),
        "book": (f"{REL}/download/v{ver}/The-DSP-Behind-NeonSynth-v{ver}.pdf", "the companion book"),
        "release": (f"{REL}/tag/v{ver}", "the release page"),
    }


PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <title>NeonSynth download</title>
  <meta name="robots" content="noindex, follow">
  <link rel="canonical" href="{home}">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="3;url={url}">
  <!-- @CF_BEACON@ -->
</head>
<body style="background:#0a0a14;color:#e6e6f0;font-family:system-ui,sans-serif;text-align:center;padding:4rem 1rem">
  <p>Starting your download of {what}&hellip;</p>
  <p><a href="{url}" style="color:#5cf">If nothing happens, click here</a></p>
  <p><a href="{home}" style="color:#999">Back to NeonSynth</a></p>
  <script>
    // The pause lets the analytics beacon report the visit before the page is left.
    window.addEventListener("load", function () {{ setTimeout(function () {{ location.replace({js_url}); }}, 600); }});
  </script>
</body>
</html>
"""


def main(site, ver):
    site = pathlib.Path(site)
    for kind, (url, what) in targets(ver).items():
        d = site / "download" / kind
        d.mkdir(parents=True, exist_ok=True)
        (d / "index.html").write_text(PAGE.format(
            home=HOME, url=html.escape(url), what=what, js_url='"' + url + '"'), encoding="utf-8")
    token = os.environ.get("CF_BEACON_TOKEN", "").strip()
    if token and not all(c.isalnum() or c in "-_" for c in token):
        sys.exit("CF_BEACON_TOKEN has unexpected characters")
    tag = ("<script defer src=\"https://static.cloudflareinsights.com/beacon.min.js\" "
           f"data-cf-beacon='{{\"token\": \"{token}\"}}'></script>") if token else ""
    n = 0
    for page in site.rglob("*.html"):
        s = page.read_text(encoding="utf-8")
        if "<!-- @CF_BEACON@ -->" in s:
            page.write_text(s.replace("<!-- @CF_BEACON@ -->", tag), encoding="utf-8")
            n += 1
    print(f"download pages written; beacon {'added to' if token else 'skipped on'} {n} pages")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
