# NeonSynth sign-up Worker

Receives the "Stay in the loop" form from the site, stores each address in Cloudflare KV, and gives
you a CSV download that only you can open. Free tier is plenty (100k requests/day).

Stored per address: email, ticked topics (desktop / ios / beta), page language, first and last
sign-up time. Nothing else (no IP, no user agent). One row per address; signing up again updates it.
Spam protection: hidden honeypot box, strict email check, topics/language whitelisted, only the
origins in `ALLOWED_ORIGINS` may post.

## Deploy (once)

Easiest: `python3 scripts/deploy_cloudflare.py` does all of the below plus the Web Analytics and GitHub settings (`--dry-run` shows what it would run). The manual steps:

```sh
cd workers/signup
npm install
npx wrangler login
npx wrangler kv namespace create SIGNUPS      # prints an id: paste it into wrangler.toml
openssl rand -hex 24                          # make a long random token, keep it
npx wrangler secret put EXPORT_TOKEN          # paste the token
npx wrangler deploy                           # prints https://neonsynth-signup.<you>.workers.dev
```

Then open `site/app.js`, set `SIGNUP_ENDPOINT` to that workers.dev URL, commit and push (pages.yml
deploys the site). Until it is set, the form keeps posting to Web3Forms.

## Get the CSV

```sh
curl -H "Authorization: Bearer <token>" https://neonsynth-signup.<you>.workers.dev/export -o signups.csv
```

or open `https://neonsynth-signup.<you>.workers.dev/export?token=<token>` in a browser (the token then
sits in your browser history; the header form is cleaner). Without the right token it answers 404.

## Test / change

`npm test` runs the Worker's tests (Node 20+, no network). `npx wrangler dev` runs it locally.
Delete a person: `npx wrangler kv key delete --binding SIGNUPS "e:name@example.com"`.
If you add a custom domain to the site, add it to `ALLOWED_ORIGINS` in wrangler.toml and redeploy.
