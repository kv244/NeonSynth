#!/usr/bin/env python3
"""Send a release email to the NeonSynth sign-up list, through the Worker in workers/signup.

  python3 scripts/send_release_email.py v1.18.8 emails/v1.18.8            count who would get it
  python3 scripts/send_release_email.py v1.18.8 emails/v1.18.8 --test me@example.com
  python3 scripts/send_release_email.py v1.18.8 emails/v1.18.8 --send     really send (asks first)

The folder holds en.txt and, if wanted, ro.txt and id.txt. People whose language has no file get English.
Line 1 of each file is "Subject: ...", then a blank line, then the text. Blank lines split paragraphs and
bare links become links. The Worker adds the unsubscribe link.

Only confirmed addresses that ticked the topic get it (--topic desktop, the default, or beta).
The Worker records each send under the version name, so a second run skips everyone already reached.
That is also how to carry on after Resend's daily limit: run the same command the next day.

The token is the Worker's EXPORT_TOKEN, from that environment variable or asked for (hidden).
No address ever reaches this computer. Standard library only.
"""
import argparse
import getpass
import json
import os
import pathlib
import re
import sys
import urllib.error
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
LANGS = ("en", "ro", "id")


def parse_message(text, name="message"):
    """'Subject: x' + blank line + body -> {"subject", "body"}."""
    head, _, body = text.replace("\r\n", "\n").lstrip("\ufeff").partition("\n")
    if not head.startswith("Subject:") or not head[8:].strip() or not body.strip():
        sys.exit(f"{name}: line 1 must be 'Subject: ...', followed by the text")
    return {"subject": head[8:].strip(), "body": body.strip()}


def load_messages(folder):
    found = {lang: folder / f"{lang}.txt" for lang in LANGS if (folder / f"{lang}.txt").is_file()}
    if "en" not in found:
        sys.exit(f"{folder}/en.txt is missing")
    return {lang: parse_message(p.read_text(encoding="utf-8"), p.name) for lang, p in found.items()}


def worker_url():
    m = re.search(r'const SIGNUP_ENDPOINT = "(https://[^"]+)"', (ROOT / "site" / "app.js").read_text(encoding="utf-8"))
    return m.group(1).rstrip("/") if m else sys.exit("SIGNUP_ENDPOINT not found in site/app.js")


def call(url, token, body):
    req = urllib.request.Request(url + "/send", json.dumps(body).encode(), method="POST", headers={
        "Authorization": "Bearer " + token, "Content-Type": "application/json", "User-Agent": "neonsynth-release-email"})
    try:
        with urllib.request.urlopen(req, timeout=120) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        if e.code == 404:
            sys.exit("The Worker refused the token (or is an older version: deploy workers/signup).")
        sys.exit(f"The Worker answered {e.code}: {e.read().decode(errors='replace')[:300]}")
    except urllib.error.URLError as e:
        sys.exit(f"Can't reach the Worker: {e.reason}. If you were sending, run the same command again.")


def run_pages(post, body):
    """Walk the whole list, one page per call. Returns the totals."""
    total = {"sent": 0, "already": 0, "failed": 0, "stopped": False, "error": ""}
    cursor = None
    while True:
        r = post({**body, "cursor": cursor})
        for k in ("sent", "already", "failed"):
            total[k] += r.get(k, 0)
        total["error"] = r.get("error") or total["error"]
        cursor = r.get("cursor")
        if r.get("stopped"):
            total["stopped"] = True
        if r.get("stopped") or not cursor:
            return total


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("version", help="names this mailing, e.g. v1.18.8; nobody gets the same one twice")
    ap.add_argument("folder", type=pathlib.Path)
    ap.add_argument("--topic", choices=("desktop", "beta"), default="desktop")
    how = ap.add_mutually_exclusive_group()
    how.add_argument("--test", metavar="ADDRESS", help="send one copy per language here, and nothing else")
    how.add_argument("--send", action="store_true", help="send to the list")
    a = ap.parse_args()

    body = {"campaign": a.version, "topic": a.topic, "messages": load_messages(a.folder)}
    url = worker_url()
    token = os.environ.get("EXPORT_TOKEN") or getpass.getpass("EXPORT_TOKEN: ")

    if a.test:
        print(f"Sent {call(url, token, {**body, 'test': a.test})['sent']} test email(s).")
        return
    t = run_pages(lambda b: call(url, token, b), {**body, "dryRun": True})
    print(f"{a.version} ({a.topic}): {t['sent']} people to write to, {t['already']} already have it.")
    for lang, m in body["messages"].items():
        print(f"  {lang}: {m['subject']}")
    if not a.send or not t["sent"]:
        return
    if input(f"Type {a.version} to send it: ").strip() != a.version:
        sys.exit("Not sent.")
    t = run_pages(lambda b: call(url, token, b), body)
    print(f"Sent {t['sent']}, skipped {t['already']}, failed {t['failed']}.")
    if t["failed"]:
        sys.exit(f"Last error: {t['error']}. " + ("Sending stopped early; run the same command again later."
                 if t["stopped"] else "Run the same command again to retry those."))


if __name__ == "__main__":
    main()
