#!/usr/bin/env python3
"""Build site/news.json from the CDM, Synth Anatomy and Mixmag RSS feeds.

Only headline, link and date are kept; the page links back to the original articles.
Never fails the build: a feed that is down is simply left empty.
"""
import datetime as dt
import email.utils
import json
import sys
import urllib.request
import xml.etree.ElementTree as ET

FEEDS = [
    ("CDM", "https://cdm.link/", "https://cdm.link/feed/"),
    ("Synth Anatomy", "https://synthanatomy.com/", "https://synthanatomy.com/feed/"),
    ("Mixmag", "https://mixmag.net/", "https://mixmag.net/rss.xml"),
]
PER_FEED = 5
UA = "NeonSynth-site-news/1.0 (+https://github.com/kv244/NeonSynth)"
ATOM = "{http://www.w3.org/2005/Atom}"


def parse_date(text):
    if not text:
        return None
    text = text.strip()
    try:
        d = email.utils.parsedate_to_datetime(text)
    except Exception:
        try:
            d = dt.datetime.fromisoformat(text.replace("Z", "+00:00"))
        except Exception:
            return None
    if d.tzinfo is None:
        d = d.replace(tzinfo=dt.timezone.utc)
    return d.astimezone(dt.timezone.utc)


def read_items(root):
    out = []
    for it in root.iter("item"):
        out.append((it.findtext("title"), it.findtext("link"), it.findtext("pubDate")))
    for en in root.iter(ATOM + "entry"):
        link = en.find(ATOM + "link")
        out.append((en.findtext(ATOM + "title"), link.get("href") if link is not None else None,
                    en.findtext(ATOM + "published") or en.findtext(ATOM + "updated")))
    return out


def fetch(name, home, url):
    items = []
    try:
        req = urllib.request.Request(url, headers={"User-Agent": UA})
        with urllib.request.urlopen(req, timeout=20) as r:
            root = ET.fromstring(r.read())
        for title, link, date in read_items(root):
            title = " ".join((title or "").split())
            link = (link or "").strip()
            if not title or not link.startswith(("http://", "https://")):
                continue
            d = parse_date(date)
            items.append({"title": title, "url": link, "published": d.isoformat() if d else None})
        items.sort(key=lambda i: i["published"] or "", reverse=True)
    except Exception as exc:
        print(f"warning: {name} feed failed: {exc}", file=sys.stderr)
    return {"name": name, "home": home, "items": items[:PER_FEED]}


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "site/news.json"
    data = {
        "generated": dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds"),
        "sources": [fetch(*f) for f in FEEDS],
    }
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(data, fh, ensure_ascii=False, indent=2)
    print(f"wrote {out}: " + ", ".join(f"{s['name']}={len(s['items'])}" for s in data["sources"]))


if __name__ == "__main__":
    main()
