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
  CF_API_TOKEN, CF_ACCOUNT_ID, CF_SITE_TAG, CF_DOWNLOAD_PATH (optional, SQL LIKE
  pattern for the download pages, default %download%)
"""
import collections
import csv
import datetime as dt
import json
import os
import smtplib
import ssl
import sys
import urllib.request
from email.message import EmailMessage

CF_GRAPHQL = "https://api.cloudflare.com/client/v4/graphql"
CF_QUERY = """
query ($account: String!, $filter: AccountRumPageloadEventsAdaptiveGroupsFilter_InputObject!) {
  viewer { accounts(filter: {accountTag: $account}) {
    rumPageloadEventsAdaptiveGroups(limit: 200, filter: $filter, orderBy: [count_DESC]) {
      count
      dimensions { countryName }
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


def github_section(snaps):
    dates = sorted(snaps)
    today = snaps[dates[-1]]
    prev = snaps[dates[-2]] if len(dates) > 1 else collections.Counter()
    since = dates[-2] if len(dates) > 1 else "the start"
    total, prev_total = sum(today.values()), sum(prev.values())
    lines = [f"GitHub release downloads on {dates[-1]}: {total} "
             f"(+{total - prev_total} since {since})", "",
             f"{'Release':<12}{'Total':>8}{'New':>6}"]
    for tag in sorted(today, key=lambda t: (-today[t], t)):
        new = today[tag] - prev.get(tag, 0)
        lines.append(f"{tag:<12}{today[tag]:>8}{('+' + str(new)) if new else '':>6}")
    return dates[-1], total, total - prev_total, lines


def cloudflare_countries(day):
    """Country counts of download-page views for the 24 h before `day` 01:00 UTC."""
    token, account, site = (os.environ.get(k, "") for k in ("CF_API_TOKEN", "CF_ACCOUNT_ID", "CF_SITE_TAG"))
    if not (token and account and site):
        return None, "Countries: not set up yet (Cloudflare Web Analytics, planned for v1.19.1)."
    end = dt.datetime.fromisoformat(day).replace(hour=1, tzinfo=dt.timezone.utc)
    flt = {"siteTag": site,
           "requestPath_like": os.environ.get("CF_DOWNLOAD_PATH") or "%download%",
           "datetime_geq": (end - dt.timedelta(days=1)).strftime("%Y-%m-%dT%H:%M:%SZ"),
           "datetime_lt": end.strftime("%Y-%m-%dT%H:%M:%SZ")}
    body = json.dumps({"query": CF_QUERY, "variables": {"account": account, "filter": flt}}).encode()
    req = urllib.request.Request(CF_GRAPHQL, data=body, headers={
        "Authorization": f"Bearer {token}", "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            data = json.load(r)
        if data.get("errors"):
            return None, f"Countries: Cloudflare returned an error: {data['errors'][0].get('message')}"
        groups = data["data"]["viewer"]["accounts"][0]["rumPageloadEventsAdaptiveGroups"]
    except Exception as e:  # noqa: BLE001 - a report without countries beats no report
        return None, f"Countries: Cloudflare query failed ({e.__class__.__name__}: {e})."
    return [(g["dimensions"]["countryName"] or "Unknown", g["count"]) for g in groups], None


def countries_section(day):
    rows, note = cloudflare_countries(day)
    if rows is None:
        return [note]
    if not rows:
        return ["Download clicks by country (last 24 h): none recorded."]
    lines = [f"Download clicks by country (last 24 h, Cloudflare, sampled): {sum(c for _, c in rows)}"]
    lines += [f"  {name:<24}{count:>6}" for name, count in rows]
    return lines


def send(subject, text):
    host, to = os.environ.get("STATS_SMTP_HOST", ""), os.environ.get("STATS_EMAIL_TO", "")
    if not (host and to):
        print("::notice::No STATS_SMTP_HOST / STATS_EMAIL_TO secret: report not emailed.")
        return
    port = int(os.environ.get("STATS_SMTP_PORT") or 465)
    user, password = os.environ.get("STATS_SMTP_USER", ""), os.environ.get("STATS_SMTP_PASSWORD", "")
    msg = EmailMessage()
    msg["Subject"], msg["To"] = subject, to
    msg["From"] = os.environ.get("STATS_EMAIL_FROM") or user or to
    msg.set_content(text)
    ctx = ssl.create_default_context()
    try:
        if port == 465:
            server = smtplib.SMTP_SSL(host, port, context=ctx, timeout=30)
        else:
            server = smtplib.SMTP(host, port, timeout=30)
            server.starttls(context=ctx)
        with server:
            if user:
                server.login(user, password)
            server.send_message(msg)
        print("Report emailed.")
    except Exception as e:  # noqa: BLE001
        print(f"::warning::Email failed ({e.__class__.__name__}: {e}).")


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
