#!/usr/bin/env python3
"""Email the daily download report: GitHub release counts, plus countries from
Cloudflare Web Analytics once its secrets exist.

Usage: download_stats_email.py downloads.csv

Reads the snapshot log written by .github/workflows/download-stats.yml and
compares the newest snapshot with the one before it. Uses only the standard
library. Every part is optional: with no SMTP secrets the report is only
printed (and added to the job summary), and with no Cloudflare secrets the
countries section says so. The script never fails the workflow because a
mail or analytics service is down.

Environment (repository secrets):
  STATS_SMTP_HOST, STATS_SMTP_PORT (465 = SSL, else STARTTLS),
  STATS_SMTP_USER, STATS_SMTP_PASSWORD, STATS_EMAIL_TO, STATS_EMAIL_FROM (optional)
  CF_API_TOKEN (Account Analytics: Read), CF_ACCOUNT_ID, CF_SITE_TAG (the Web
  Analytics site for kv244.github.io; set by scripts/deploy_cloudflare.py)
  CF_DOWNLOAD_PATH (optional repository variable, SQL LIKE pattern for the
  download pages that scripts/build_download_pages.py writes; default
  /NeonSynth/download/%)
"""
import collections
import re
import csv
import datetime as dt
import json
import os
import smtplib
import ssl
import sys
import urllib.error
import urllib.request
from email.message import EmailMessage

DOWNLOAD_PATH = "/NeonSynth/download/%"
KIND = re.compile(r"/download/([^/]+)")
CF_GRAPHQL = "https://api.cloudflare.com/client/v4/graphql"
CF_QUERY = """
query ($account: String!, $filter: AccountRumPageloadEventsAdaptiveGroupsFilter_InputObject!) {
  viewer { accounts(filter: {accountTag: $account}) {
    rumPageloadEventsAdaptiveGroups(limit: 200, filter: $filter, orderBy: [count_DESC]) {
      count
      dimensions { countryName requestPath }
    }
  } }
}
"""


def load_snapshots(path):
    """Return {date: {tag: downloads}} from the CSV log."""
    snaps = collections.defaultdict(collections.Counter)
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            snaps[row["date"]][row["tag"]] += int(row["downloads"])
    return snaps


def version_key(tag):
    """Newest release first (v1.17.10 after v1.17.9); tags that are not versions, like demo, last."""
    m = re.fullmatch(r"v?(\d+(?:\.\d+)*)", tag)
    return (0, [-int(n) for n in m.group(1).split(".")]) if m else (1, tag)


def github_section(snaps):
    dates = sorted(snaps)
    today = snaps[dates[-1]]
    prev = snaps[dates[-2]] if len(dates) > 1 else collections.Counter()
    since = dates[-2] if len(dates) > 1 else "the start"
    total, prev_total = sum(today.values()), sum(prev.values())
    lines = [f"GitHub release downloads on {dates[-1]}: {total} "
             f"(+{total - prev_total} since {since})", "",
             f"{'Release':<12}{'Total':>8}{'New':>6}"]
    for tag in sorted(today, key=version_key):
        new = today[tag] - prev.get(tag, 0)
        lines.append(f"{tag:<12}{today[tag]:>8}{('+' + str(new)) if new else '':>6}")
    return dates[-1], total, total - prev_total, lines


def cloudflare_countries(day):
    """Country counts of download-page views for the 24 h before `day` 01:00 UTC."""
    token, account, site = (env(k) for k in ("CF_API_TOKEN", "CF_ACCOUNT_ID", "CF_SITE_TAG"))
    if not (token and account and site):
        return None, "Countries: not set up (no CF_API_TOKEN / CF_ACCOUNT_ID / CF_SITE_TAG secret)."
    end = dt.datetime.fromisoformat(day).replace(hour=1, tzinfo=dt.timezone.utc)
    flt = {"siteTag": site,
           "requestPath_like": os.environ.get("CF_DOWNLOAD_PATH") or DOWNLOAD_PATH,
           "datetime_geq": (end - dt.timedelta(days=1)).strftime("%Y-%m-%dT%H:%M:%SZ"),
           "datetime_lt": end.strftime("%Y-%m-%dT%H:%M:%SZ")}
    body = json.dumps({"query": CF_QUERY, "variables": {"account": account, "filter": flt}}).encode()
    req = urllib.request.Request(CF_GRAPHQL, data=body, headers={
        "Authorization": f"Bearer {token}", "Content-Type": "application/json",
        # Cloudflare refuses urllib's default User-Agent with 403 (error 1010).
        "User-Agent": "NeonSynth-download-stats/1.0 (+https://github.com/kv244/NeonSynth)"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            data = json.load(r)
        if data.get("errors"):
            return None, f"Countries: Cloudflare returned an error: {data['errors'][0].get('message')}"
        groups = data["data"]["viewer"]["accounts"][0]["rumPageloadEventsAdaptiveGroups"]
    except urllib.error.HTTPError as e:
        return None, f"Countries: Cloudflare query failed (HTTP {e.code}: {e.read(300).decode(errors='replace')})."
    except Exception as e:  # noqa: BLE001 - a report without countries beats no report
        return None, f"Countries: Cloudflare query failed ({e.__class__.__name__}: {e})."
    return [parse_group(g) for g in groups], None


def parse_group(g):
    """(country, download kind, views) from one GraphQL group; kind is installer, manual, book or release."""
    kind = KIND.search(g["dimensions"]["requestPath"] or "")
    return g["dimensions"]["countryName"] or "Unknown", kind.group(1) if kind else "other", g["count"]


def countries_section(day):
    rows, note = cloudflare_countries(day)
    if rows is None:
        return [note]
    if not rows:
        return ["Download clicks by country (last 24 h): none recorded."]
    by_kind, by_country = collections.Counter(), collections.defaultdict(collections.Counter)
    for country, kind, count in rows:
        by_kind[kind] += count
        by_country[country][kind] += count
    kinds = ", ".join(f"{k} {n}" for k, n in by_kind.most_common())
    lines = [f"Download clicks (last 24 h, Cloudflare, sampled): {sum(by_kind.values())} ({kinds})",
             "By country:"]
    for country, c in sorted(by_country.items(), key=lambda kv: (-sum(kv[1].values()), kv[0])):
        detail = ", ".join(f"{k} {n}" for k, n in c.most_common())
        lines.append(f"  {country:<24}{sum(c.values()):>5}  ({detail})")
    return lines


def env(name):
    """A secret's value with stray whitespace (a pasted newline, say) removed."""
    return os.environ.get(name, "").strip()


def smtp_attempt(host, port, user, password, msg):
    """Send once; return None, or the stage that failed and why."""
    stage = "connect"
    try:
        ctx = ssl.create_default_context()
        if port == 465:
            server = smtplib.SMTP_SSL(host, port, context=ctx, timeout=30)
        else:
            server = smtplib.SMTP(host, port, timeout=30)
            stage = "starttls"
            server.starttls(context=ctx)
        with server:
            if user:
                stage = "login"
                server.login(user, password)
            stage = "send"
            server.send_message(msg)
        return None
    except Exception as e:  # noqa: BLE001
        return f"{stage} to {host}:{port} failed ({e.__class__.__name__}: {e})"


def send(subject, text):
    host, to = env("STATS_SMTP_HOST"), env("STATS_EMAIL_TO")
    if not (host and to):
        print("::notice::No STATS_SMTP_HOST / STATS_EMAIL_TO secret: report not emailed.")
        return
    port = int(env("STATS_SMTP_PORT") or 465)
    # App passwords are shown in groups of four; the spaces are not part of them.
    user, password = env("STATS_SMTP_USER"), env("STATS_SMTP_PASSWORD").replace(" ", "")
    msg = EmailMessage()
    msg["Subject"], msg["To"] = subject, to
    msg["From"] = env("STATS_EMAIL_FROM") or user or to
    msg.set_content(text)
    errors = []
    # Try the configured port, then the other standard one (SSL 465 / STARTTLS 587).
    for p in dict.fromkeys([port, 587 if port == 465 else 465]):
        err = smtp_attempt(host, p, user, password, msg)
        if err is None:
            print(f"Report emailed (port {p}).")
            return
        errors.append(err)
    print(f"::warning::Email failed: {'; '.join(errors)}.")


def main():
    snaps = load_snapshots(sys.argv[1])
    if not snaps:
        print("No snapshots yet.")
        return
    day, total, new, lines = github_section(snaps)
    lines += ["", *countries_section(day), "",
              "Log: https://github.com/kv244/NeonSynth/blob/stats/downloads.csv"]
    text = "\n".join(lines)
    print(text)
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a") as f:
            f.write("\n```\n" + text + "\n```\n")
    send(f"NeonSynth downloads {day}: {total} (+{new})", text)


if __name__ == "__main__":
    main()
