# NeonSynth stats timer

A Cloudflare Worker that starts the [Download stats](../../.github/workflows/download-stats.yml)
workflow every day at 01:00 UTC (08:00 in Jakarta). GitHub's own schedule ran it 5 to 6 hours late,
or later. Free plan; no public URL.

GitHub's two scheduled runs stay as a backup, for a day when the Worker or its token fails. Whichever
run comes first records the day and sends the email; the others find the day recorded and send nothing.
A run you start by hand always sends the email.

## The GitHub token

At <https://github.com/settings/personal-access-tokens/new>:

- Resource owner: `kv244`. Expiration: up to a year; put a reminder in your calendar.
- Repository access: **Only select repositories**, `NeonSynth`.
- Permissions: Repositories > **Actions: Read and write**. (GitHub adds Metadata: Read-only itself.)
  Nothing else.

This is the narrowest permission GitHub offers for starting a workflow. It cannot change code or
releases, or read secrets, but it can start, cancel and disable any workflow in this repository.

## Deploy (once)

The workflow change must be on `master` first: GitHub refuses the `timer` input until then.

```sh
cd workers/stats-timer
npm install
npx wrangler login                      # skip if already logged in
npx wrangler deploy
npx wrangler secret put GITHUB_TOKEN    # paste the token
```

A new timer can take up to 15 minutes to become active.

## Test it, or look for a failure

Without waiting for the morning: put `GITHUB_TOKEN=<token>` in a file `.dev.vars` in this folder
(git ignores it), run `npx wrangler dev`, and in a second terminal
`curl "http://localhost:8787/cdn-cgi/local/scheduled"`. A "Download stats" run appears on the
repository's Actions page. Delete `.dev.vars` afterwards.

Past runs: Cloudflare dashboard > Workers & Pages > neonsynth-stats-timer > Settings > Trigger Events >
View events. A 401 in the logs means that the token has expired: make a new one and run
`npx wrangler secret put GITHUB_TOKEN` again. Until then the email comes late, from GitHub's schedule.

`npm test` runs the tests (Node 20+, no network). To change the time, edit `crons` in wrangler.toml
(UTC) and deploy again.
