#!/usr/bin/env python3
"""One-shot Cloudflare setup for the NeonSynth site (PR 137): sign-up Worker + Web Analytics.

Run from the repository root, once:  python3 scripts/deploy_cloudflare.py [--dry-run]

What it does (each step is skipped if already done, so it can be run again):
  1. wrangler: creates the KV namespace SIGNUPS and writes its id into workers/signup/wrangler.toml
  2. wrangler: sets the Worker secret EXPORT_TOKEN (a fresh random token, printed once)
  3. wrangler: deploys the Worker and reads its workers.dev URL
  4. writes that URL into SIGNUP_ENDPOINT in site/app.js
  5. Cloudflare API: creates the Web Analytics site for kv244.github.io (or reuses it)
  6. gh: sets repo variable CF_BEACON_TOKEN and secrets CF_API_TOKEN, CF_ACCOUNT_ID, CF_SITE_TAG

Needs: node/npm (npx wrangler), gh logged in (gh auth login), and one Cloudflare API token.
Make the token in the dashboard (My Profile > API Tokens > Create Token > Custom token) with
  Account > Web Analytics > Edit   and   Account > Account Analytics > Read.
It is also stored as the secret CF_API_TOKEN, which the daily stats email uses to read countries.
It is read from the CF_API_TOKEN environment variable, or asked for (hidden).

Not scriptable (dashboard): creating that API token, and the first-time Cloudflare account / workers.dev
subdomain registration (wrangler asks you in the browser during `wrangler login`).
Afterwards: commit and push site/app.js and workers/signup/wrangler.toml (the PR, or master).
"""
import argparse
import getpass
import json
import os
import pathlib
import re
import secrets
import subprocess
import sys
import urllib.error
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORKER = ROOT / "workers" / "signup"
APP_JS = ROOT / "site" / "app.js"
HOST = "kv244.github.io"
REPO = "kv244/NeonSynth"
PLACEHOLDER = "REPLACE_WITH_KV_NAMESPACE_ID"
API = "https://api.cloudflare.com/client/v4"

DRY = False


def run(cmd, cwd=None, stdin=None, capture=True):
    """Run a command; in --dry-run only print it."""
    shown = " ".join(cmd)
    if DRY:
        print(f"  [dry-run] {shown}")
        return ""
    print(f"  $ {shown}")
    p = subprocess.run(cmd, cwd=cwd, input=stdin, text=True, capture_output=capture)
    out = (p.stdout or "") + (p.stderr or "")
    if p.returncode:
        sys.exit(f"command failed ({p.returncode}): {shown}\n{out}")
    return out


def find_kv_id(text):
    """Pull the namespace id out of wrangler's output (TOML snippet or JSON)."""
    m = re.search(r'"?id"?\s*[=:]\s*"([0-9a-f]{32})"', text)
    return m.group(1) if m else None


def find_worker_url(text):
    m = re.search(r"https://[a-z0-9-]+\.[a-z0-9-]+\.workers\.dev", text)
    return m.group(0) if m else None


def set_endpoint(js, url):
    """Set `const SIGNUP_ENDPOINT = "...";` in app.js; returns the new text."""
    new, n = re.subn(r'(const SIGNUP_ENDPOINT = )"[^"]*";', lambda m: f'{m.group(1)}"{url}";', js, count=1)
    if n != 1:
        sys.exit("SIGNUP_ENDPOINT not found in site/app.js")
    return new


def api(method, path, token, body=None):
    req = urllib.request.Request(API + path, method=method,
                                 data=json.dumps(body).encode() if body is not None else None,
                                 headers={"Authorization": f"Bearer {token}", "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            data = json.load(r)
    except urllib.error.HTTPError as e:
        sys.exit(f"Cloudflare API {method} {path}: HTTP {e.code} {e.read().decode()[:300]}\n"
                 "Check the token has Web Analytics Edit + Account Analytics Read.")
    if not data.get("success"):
        sys.exit(f"Cloudflare API {method} {path} failed: {data.get('errors')}")
    return data["result"]


def step_kv():
    print("1. KV namespace")
    toml = WORKER / "wrangler.toml"
    text = toml.read_text()
    if PLACEHOLDER not in text:
        print("  already set in wrangler.toml, skipping")
        return
    out = run(["npx", "--yes", "wrangler", "kv", "namespace", "create", "SIGNUPS"], cwd=WORKER)
    if DRY:
        return
    kv = find_kv_id(out)
    if not kv:
        sys.exit("could not find the namespace id in wrangler's output:\n" + out +
                 "\nIf it already exists, run `npx wrangler kv namespace list`, then paste the id into wrangler.toml.")
    toml.write_text(text.replace(PLACEHOLDER, kv))
    print(f"  wrote id {kv} into wrangler.toml")


def step_secret():
    print("2. EXPORT_TOKEN secret")
    token = secrets.token_hex(24)
    run(["npx", "--yes", "wrangler", "secret", "put", "EXPORT_TOKEN"], cwd=WORKER, stdin=token)
    if not DRY:
        print(f"\n  YOUR CSV EXPORT TOKEN (shown once; keep it in your password manager):\n  {token}\n")


def step_deploy():
    print("3. Deploy the Worker")
    out = run(["npx", "--yes", "wrangler", "deploy"], cwd=WORKER)
    if DRY:
        return "https://neonsynth-signup.example.workers.dev"
    url = find_worker_url(out)
    if not url:
        sys.exit("could not find the workers.dev URL in wrangler's output:\n" + out)
    print(f"  Worker URL: {url}")
    return url


def step_endpoint(url):
    print("4. SIGNUP_ENDPOINT in site/app.js")
    js = APP_JS.read_text(encoding="utf-8")
    if DRY:
        print(f"  [dry-run] would set SIGNUP_ENDPOINT = {url}")
        return
    APP_JS.write_text(set_endpoint(js, url), encoding="utf-8")
    print("  done")


def step_analytics(token):
    print("5. Web Analytics site")
    if DRY:
        print(f"  [dry-run] GET /accounts, then POST /accounts/<id>/rum/site_info for {HOST}")
        return "ACCOUNT", "TAG", "BEACON"
    accounts = api("GET", "/accounts", token)
    if len(accounts) == 1:
        acct = accounts[0]["id"]
    else:
        for i, a in enumerate(accounts):
            print(f"  [{i}] {a['name']} ({a['id']})")
        acct = accounts[int(input("  account number: "))]["id"]
    sites = api("GET", f"/accounts/{acct}/rum/site_info/list?per_page=100", token)
    site = next((s for s in sites if s.get("host") == HOST), None)
    if site:
        print(f"  {HOST} already has a Web Analytics site, reusing it")
    else:
        site = api("POST", f"/accounts/{acct}/rum/site_info", token, {"host": HOST, "auto_install": False})
        print(f"  created Web Analytics site for {HOST}")
    return acct, site["site_tag"], site["site_token"]


def step_github(token, acct, tag, beacon):
    print("6. GitHub variable and secrets")
    run(["gh", "variable", "set", "CF_BEACON_TOKEN", "--repo", REPO, "--body", beacon])
    for name, value in (("CF_API_TOKEN", token), ("CF_ACCOUNT_ID", acct), ("CF_SITE_TAG", tag)):
        run(["gh", "secret", "set", name, "--repo", REPO], stdin=value)


def main():
    global DRY
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dry-run", action="store_true", help="print the commands, change nothing")
    args = ap.parse_args()
    DRY = args.dry_run
    if not WORKER.is_dir() or not APP_JS.is_file():
        sys.exit("run this from a NeonSynth checkout that has workers/signup (PR 137)")
    token = os.environ.get("CF_API_TOKEN") or ("DRYRUN" if DRY else getpass.getpass("Cloudflare API token (hidden): ").strip())
    if not token:
        sys.exit("no token")
    if not DRY:
        run(["gh", "auth", "status"])
        print("Make sure `npx wrangler login` has been done once (it opens the browser).")
    step_kv()
    step_secret()
    url = step_deploy()
    step_endpoint(url)
    acct, tag, beacon = step_analytics(token)
    step_github(token, acct, tag, beacon)
    print("\nDone. Next:\n"
          "  git add site/app.js workers/signup/wrangler.toml && git commit -m 'Cloudflare: sign-up Worker URL and KV id' && git push\n"
          "  then merge PR 137 (or push to master); pages.yml redeploys the site with the beacon.\n"
          f"  CSV: curl -H 'Authorization: Bearer <export token>' {url}/export -o signups.csv\n"
          "  Finally click each download button once and check Web Analytics (path /download/...).")


if __name__ == "__main__":
    main()
