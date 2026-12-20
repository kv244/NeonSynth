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

The demo WAV zip (v1.18.2): the pages carry a card between <!-- @DEMO_WAVS_START@ ... --> and
<!-- @DEMO_WAVS_END@ -->. The workflow looks for NeonSynth-demos-v<version>-wav.zip on the latest
release and passes its size in MB as DEMO_WAVS_MB. With it, the card stays (its markers and the
@DEMO_WAVS_MB@ placeholder filled in) and /download/demo-wavs/ is written; without it (the zip is
uploaded by hand after the tag) the card is cut out, so the page never links to a missing file.
The daily scheduled build picks the zip up, or run the workflow by hand after the upload.
"""
import re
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


DEMO_WAVS = re.compile(r"[ \t]*<!-- @DEMO_WAVS_START@.*?-->\n(.*?)[ \t]*<!-- @DEMO_WAVS_END@ -->\n?", re.S)


def demo_wavs(site, ver, mb):
    """Keeps or cuts the WAV zip card; returns how many pages had one."""
    n = 0
    for page in site.rglob("*.html"):
        s = page.read_text(encoding="utf-8")
        if "@DEMO_WAVS_START@" not in s:
            continue
        s = DEMO_WAVS.sub((lambda m: m.group(1).replace("@DEMO_WAVS_MB@", mb)) if mb else "", s)
        if "@DEMO_WAVS" in s:
            sys.exit(f"{page}: unbalanced @DEMO_WAVS@ markers")
        page.write_text(s, encoding="utf-8")
        n += 1
    return n


def main(site, ver):
    site = pathlib.Path(site)
    mb = os.environ.get("DEMO_WAVS_MB", "").strip()
    if mb and not mb.isdigit():
        sys.exit("DEMO_WAVS_MB must be a whole number")
    links = targets(ver)
    if mb:
        links["demo-wavs"] = (f"{REL}/download/v{ver}/NeonSynth-demos-v{ver}-wav.zip", "the demo WAV zip")
    cards = demo_wavs(site, ver, mb)
    print(f"demo WAV zip card {'kept' if mb else 'cut'} on {cards} pages")
    for kind, (url, what) in links.items():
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
