import test from "node:test";
import assert from "node:assert/strict";
import worker, { startWorkflow } from "../src/index.js";

const env = { GITHUB_TOKEN: "tok\n", REPO: "o/r", WORKFLOW: "w.yml", BRANCH: "master" };

// Answers with each status in turn (null: the network fails) and keeps the calls.
function fakeGitHub(...statuses) {
  const calls = [];
  const fetcher = async (url, init) => {
    calls.push({ url, init });
    const s = statuses[calls.length - 1];
    if (s === null) throw new Error("network");
    return new Response(s === 204 ? null : "body", { status: s });
  };
  return { calls, opts: { fetcher, wait: 0 } };
}

test("starts the workflow on the branch, marked as the timer", async () => {
  const g = fakeGitHub(204);
  await startWorkflow(env, g.opts);
  assert.equal(g.calls.length, 1);
  const { url, init } = g.calls[0];
  assert.equal(url, "https://api.github.com/repos/o/r/actions/workflows/w.yml/dispatches");
  assert.equal(init.method, "POST");
  assert.equal(init.headers.Authorization, "Bearer tok");
  assert.ok(init.headers["User-Agent"]);
  assert.deepEqual(JSON.parse(init.body), { ref: "master", inputs: { timer: "true" } });
});
test("accepts 200, which newer API versions answer", async () => {
  await startWorkflow(env, fakeGitHub(200).opts);
});
test("tries again when GitHub is busy or unreachable", async () => {
  const g = fakeGitHub(502, null, 204);
  await startWorkflow(env, g.opts);
  assert.equal(g.calls.length, 3);
});
test("gives up after three tries", async () => {
  const g = fakeGitHub(503, 503, 503, 204);
  await assert.rejects(startWorkflow(env, g.opts), /503/);
  assert.equal(g.calls.length, 3);
});
test("a refused token fails at once", async () => {
  const g = fakeGitHub(401, 204);
  await assert.rejects(startWorkflow(env, g.opts), /401/);
  assert.equal(g.calls.length, 1);
});
test("a missing token is named, and there is no public handler", async () => {
  await assert.rejects(worker.scheduled({}, { ...env, GITHUB_TOKEN: undefined }), /GITHUB_TOKEN/);
  assert.equal(worker.fetch, undefined);
});
