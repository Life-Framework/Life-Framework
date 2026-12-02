// tools/validation/bounded-git-selftest.mjs
// inputs: tools/lib/bounded-git.mjs, tools/lib/validate-incremental.mjs, tools/validation/bounded-git-selftest.mjs
//
// #4291: validate-incremental-selftest hung 24 min on `git ls-files` (an unbounded execFileSync) and held the
// `prs heal` lock. Proves boundedGit() never waits past its budget: a program that never exits is killed and the
// call throws a message naming the command, the folder and the budget; a normal run returns its stdout; a failing
// run says why; a hang is tried twice (a box freeze makes a healthy timer fire early), a slow-then-fast run passes.
//
// red-proof: 2026-12-01 (#4291), with the `timeout` option removed from boundedGit()'s spawnSync the hang case
// never returned and the run was ended by the validate runner's own budget with no FAIL line (the hang itself);
// with it restored the run prints OK. With `killSignal`/the ETIMEDOUT branch removed the run printed
// `FAIL a hung command must throw LF_GIT_TIMEOUT`.
// 2026-12-02 (main guard flake): under 2x CPU oversubscription the old 1500 ms x 2 retry case threw
// `flaky.mjs did not return within 2 s (2 attempts)` in 5 of 6 runs; with 3000 ms x 3 attempts the same load passes.
import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { boundedGit, describeTimeout } from "../lib/bounded-git.mjs";
import { scratchDir } from "../lib/scratch.mjs";
import { removeScratch, useHermeticGit } from "../lib/selftest-git.mjs";
import { execGit } from "../lib/git-retry.mjs";

useHermeticGit();
const failures = [];
const check = (ok, msg) => {
  if (!ok) failures.push(msg);
};

const root = scratchDir("lf-bounded-git-");
try {
  // A real git call returns its stdout.
  execGit(["init", "-q"], { cwd: root, timeout: 60000 });
  writeFileSync(join(root, "a.txt"), "a");
  const listed = boundedGit(["ls-files", "-z", "--others", "--exclude-standard"], { cwd: root });
  check(listed === "a.txt\0", `ls-files output wrong: ${JSON.stringify(listed)}`);

  // A failing git says why (exit code and git's own words), never an empty message.
  let err = null;
  try {
    boundedGit(["rev-parse", "--verify", "no-such-ref"], { cwd: root });
  } catch (e) {
    err = e;
  }
  check(err && /exited 128|exited 1/.test(err.message) && err.code !== "LF_GIT_TIMEOUT", "a failing git must throw its exit code, not a timeout");
  check(boundedGit(["rev-parse", "-q", "--verify", "no-such-ref"], { cwd: root, allowExit: [1] }) === "", "allowExit must pass a probe's expected exit");

  // A command that never exits is killed at the budget and the call throws a clear message (two attempts).
  const hang = join(root, "hang.mjs");
  writeFileSync(hang, "setInterval(() => {}, 1000);\n");
  const t0 = Date.now();
  err = null;
  try {
    boundedGit([hang], { cwd: root, cmd: process.execPath, budgetMs: 700, attempts: 2 });
  } catch (e) {
    err = e;
  }
  const took = Date.now() - t0;
  check(err?.code === "LF_GIT_TIMEOUT", "a hung command must throw LF_GIT_TIMEOUT");
  check(err && /did not return within 1 s \(2 attempts\)/.test(err.message) && err.message.includes(root), `the timeout message must name the budget, attempts and folder: ${err?.message}`);
  check(took >= 1300 && took < 15000, `a hung command must be bounded by attempts x budget (took ${took} ms)`);

  // Hang once, then answer: the second attempt passes (a freeze made the first timer fire early).
  const flaky = join(root, "flaky.mjs");
  const marker = join(root, "flaky.marker");
  writeFileSync(flaky, `import { existsSync, writeFileSync } from "node:fs";\nconst m = ${JSON.stringify(marker)};\nif (!existsSync(m)) { writeFileSync(m, "1"); setInterval(() => {}, 1000); } else console.log("fine");\n`);
  mkdirSync(join(root, "x"), { recursive: true });
  // The answering run must start and print inside the budget even on a box the main guard has loaded (node cold start
  // measured ~1 s under 2x CPU oversubscription, 2026-12-02): a 1500 ms budget with 2 attempts failed there
  // ("flaky.mjs did not return within 2 s"). A 3 s budget and a third attempt leave room for a run killed before it
  // wrote the marker; the success path still costs one 3 s hang.
  check(boundedGit([flaky], { cwd: root, cmd: process.execPath, budgetMs: 3000, attempts: 3 }).trim() === "fine", "a first-attempt hang followed by an answer must pass");

  check(/did not return within 60 s/.test(describeTimeout("git", ["ls-files", "-z", "-s", "--cached"], "C:/x", 60000, 2)), "describeTimeout must state the budget");
} finally {
  removeScratch(root);
}

if (failures.length) {
  for (const f of failures) console.log(`FAIL ${f}`);
  process.exit(1);
}
console.log("bounded-git-selftest: OK (stdout returned, failure explained, hung command killed at the budget with a clear message, retry after a freeze)");
