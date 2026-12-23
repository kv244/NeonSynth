// NeonSynth stats timer: a daily cron trigger that starts the "Download stats" workflow on GitHub,
// whose own schedule runs hours late. It has no fetch handler, so nobody can call it from outside.
// The timer input makes the workflow skip the email when the day is already recorded, so a repeated
// start (a retry here, or GitHub's own cron) never sends a second one.

const TRIES = 3;
const WAIT_MS = 5000;

export async function startWorkflow(env, { fetcher = fetch, wait = WAIT_MS } = {}) {
  if (!env.GITHUB_TOKEN) throw new Error("GITHUB_TOKEN secret is not set (npx wrangler secret put GITHUB_TOKEN)");
  const url = `https://api.github.com/repos/${env.REPO}/actions/workflows/${env.WORKFLOW}/dispatches`;

  let problem;
  for (let i = 0; i < TRIES; i++) {
    if (i) await new Promise((r) => setTimeout(r, wait * i));
    let res;
    try {
      res = await fetcher(url, {
        method: "POST",
        headers: {
          Authorization: `Bearer ${env.GITHUB_TOKEN.trim()}`,
          Accept: "application/vnd.github+json",
          "Content-Type": "application/json",
          "User-Agent": "stats-timer",   // GitHub refuses requests without one
          "X-GitHub-Api-Version": "2022-11-28",
        },
        body: JSON.stringify({ ref: env.BRANCH, inputs: { timer: "true" } }),
        signal: AbortSignal.timeout(20000),
      });
    } catch (e) {
      problem = `no answer from GitHub: ${e.message}`;
      continue;
    }
    if (res.ok) return;
    problem = `GitHub answered ${res.status}: ${(await res.text()).slice(0, 300)}`;
    // A bad or expired token, or a wrong name, stays wrong: only a busy GitHub is worth another try.
    if (res.status < 500 && res.status !== 429) break;
  }
  throw new Error(problem);
}

export default {
  async scheduled(controller, env) {
    // A throw marks the run as failed in the dashboard (Settings > Trigger Events).
    await startWorkflow(env);
    console.log(`started ${env.WORKFLOW} on ${env.REPO}`);
  },
};
