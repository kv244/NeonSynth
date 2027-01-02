# NeonSynth sign-up Worker

Receives the "Stay in the loop" form from the site, emails a link to confirm, and keeps the confirmed
addresses in Cloudflare KV. It also sends the release emails, and gives you a CSV download that only you
can open. The emails go out through [Resend](https://resend.com) (free: 100 a day, 3,000 a month).

1. The form is posted: a confirmation email goes out. Nothing joins the list yet.
2. The link opens a page with a button (mail scanners open links by themselves, but don't press buttons).
   Pressing it puts the address on the list. Without that, the sign-up is deleted after 7 days.
3. Every release email has an unsubscribe link, which deletes the address.

Stored per address: email, ticked topics (desktop / ios / beta), page language, sign-up and confirmation
times, and an unsubscribe token. No IP and no user agent. One row per address.
Abuse protection: hidden honeypot box, strict email check, allowed origins only, 5 sign-ups a minute per
visitor, 3 confirmation emails a week per address, 60 a day in all. The numbers are at the top of `src/index.js`.

## Deploy (once)

Easiest: `python3 scripts/deploy_cloudflare.py` does all of the below plus the Web Analytics and GitHub settings (`--dry-run` shows what it would run). The manual steps:

```sh
cd workers/signup
npm install
npx wrangler login
npx wrangler kv namespace create SIGNUPS      # prints an id: paste it into wrangler.toml
openssl rand -hex 24                          # make a long random token, keep it
npx wrangler secret put EXPORT_TOKEN          # paste the token
npx wrangler secret put RESEND_API_KEY        # from resend.com > API Keys, "Sending access" only
npx wrangler deploy                           # prints https://neonsynth-signup.<you>.workers.dev
```

Then open `site/app.js`, set `SIGNUP_ENDPOINT` to that workers.dev URL, commit and push (pages.yml
deploys the site). Until it is set, the form keeps posting to Web3Forms.

`MAIL_FROM` in wrangler.toml is the sender. Its domain must be verified at Resend (DNS records), and replies
to it need a mailbox or forwarding. Without `RESEND_API_KEY` the form answers "try again later".

## Send a release email

Write `en.txt` (and `ro.txt`, `id.txt` if wanted) in a folder: line 1 is `Subject: ...`, then a blank line,
then the text. Then, from the repository root:

```sh
python3 scripts/send_release_email.py v1.18.8 <folder> --test you@example.com   # a copy to yourself
python3 scripts/send_release_email.py v1.18.8 <folder>                          # how many would get it
python3 scripts/send_release_email.py v1.18.8 <folder> --send                   # asks, then sends
```

Nobody gets the same version's email twice, so after an error or Resend's daily limit, run it again.

Addresses stored before confirmation existed get no release emails until they confirm. To ask them, once:

```sh
curl -X POST -H "Authorization: Bearer <token>" https://neonsynth-signup.<you>.workers.dev/reconfirm
```

## Get the CSV

```sh
curl -H "Authorization: Bearer <token>" https://neonsynth-signup.<you>.workers.dev/export -o signups.csv
```

or open `https://neonsynth-signup.<you>.workers.dev/export?token=<token>` in a browser (the token then
sits in your browser history; the header form is cleaner). Without the right token it answers 404.

## Test / change

`npm test` runs the Worker's tests (Node 20+, no network). `npx wrangler dev` runs it locally.
Delete a person: `npx wrangler kv key delete --binding SIGNUPS "e:name@example.com"` (they can also use the unsubscribe link).
If you add a custom domain to the site, add it to `ALLOWED_ORIGINS` in wrangler.toml and redeploy.
