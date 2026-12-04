// Output budget: the heavy commands print one compact summary by default (tools/lib/quiet-run.mjs).
// inputs: tools/**, agent-box/**, .githooks/**
// This runs the quick commands (help, wt help, pool status, validate with every check but one
// skipped) and feeds large transcripts through the summariser, and fails when the default
// output goes over its line budget or a failure, a skip or a timeout is hidden.
//
// red-proof 2026-11-14: with the per-lane cap of 4 queue rows in cmdPoolStatus removed, "pool status stays inside 40 lines with 30 queued jobs" failed (got 66); restored.
// red-proof: with MAX_FAILURE_LINES set to 1000 in quiet-run.mjs, "a 300-failure transcript stays
// inside its budget" failed; with LF_VERBOSE=1 forced into the child environment, "validate stays
// inside 14 lines" and "help stays inside 12 lines" failed. Both restored. With the RED-OK/RED PROOF OK
// alternatives removed from KEEP_RE in quiet-run.mjs, "a passing --red run keeps its RED-OK lines" failed; restored.
// red-proof 2026-12-04 (frozen runner): the fixture ran under spawnSync with a 60 s wall-clock timeout and failed on a frozen CI runner; it now runs under spawnWithBudget, whose freeze handling is proved red/green in check-budget-selftest.
// red-proof 2026-11-27: on the old quiet-run.mjs (no verb-error bucket) the five proof checks failed ("failures=3" on a PASS proof).
import { mkdirSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { spawnSync } from "node:child_process";
import { gitSync } from "../lib/git-retry.mjs";
import { fileURLToPath, pathToFileURL } from "node:url";
import { PASSTHROUGH, summarize } from "../lib/quiet-run.mjs";
import { scratchDir } from "../lib/scratch.mjs";
import { sections } from "../lib/selftest-sections.mjs";
import { spawnWithBudget } from "../lib/spawn-budget.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
// Each part below is a section that runs in its own process, in parallel (tools/lib/selftest-sections.mjs): the
// five `cli` runs and the pool fixture are independent and each takes seconds.
const S = sections(import.meta.url);
let failed = 0;
const check = (ok, msg) => {
  if (!ok) {
    failed++;
    console.log(`  ${msg}`);
  }
};

// ---- the summariser, on transcripts of known shape
S.add("summariser", () => {
const log = "tmp/logs/x.log";
const sum = (label, code, lines) => summarize({ label, code, text: lines.join("\n"), logPath: log, seconds: 1 });

const bigPass = sum("validate", 0, Array.from({ length: 300 }, (_, i) => `PASS  validate/c${i}.mjs (0.5 s)\nc${i}: OK`));
check(bigPass.length <= 14, `a 600-line passing transcript stays inside 14 lines (got ${bigPass.length})`);
check(/^SUMMARY validate ok exit=0 /.test(bigPass[0]) && bigPass[0].includes(log), "the summary line says ok and names the log");

const manyFail = sum("test", 1, Array.from({ length: 300 }, (_, i) => `FAIL  LF_Test_X${i}: Scripts/Game/Foo.c:${i}: expected 1 got 2`));
check(manyFail.length <= 45, `a 300-failure transcript stays inside its budget (got ${manyFail.length})`);
check(manyFail[0].startsWith("SUMMARY test fail exit=1 "), "a failing run says fail");
check(manyFail.some((l) => l.includes("Scripts/Game/Foo.c:0: expected 1 got 2")), "the first failure keeps file:line and the exact error");
check(manyFail.some((l) => /more failure line/.test(l)), "failures beyond the cap are counted, not dropped silently");

// 2026-11-27: a passing proof whose harness transcript holds retried verb errors says failures=0 (the x6 dry run
// printed failures=8 on a PASS); the verb errors get their own count, and a failed proof still names its FAIL step first.
const verbLines = [
  "client 1: s:8c10d90ad42d click WelcomeGuideDismissButton -> error widget_not_found",
  "client 2: s:8c10d90ad42d click WelcomeGuideDismissButton -> error widget_not_found",
  "client 2: s:8c10d90ad42d state -> error no_session",
  ...Array.from({ length: 20 }, (_, i) => `PASS  step ${i}`),
];
const proofPass = sum("booking-desk-proof", 0, [...verbLines, "booking desk proof: PASS (22 steps)"]);
check(/ failures=0 verb-errors=3 /.test(proofPass[0]), `a PASS proof counts retried verb errors apart, not as failures (got '${proofPass[0]}')`);
check(!proofPass.some((l) => /widget_not_found/.test(l)), "a PASS proof does not print its verb errors");
const proofFail = sum("booking-desk-proof", 1, [...verbLines, "FAIL  2e B takes the time: jail 0 -> 0", "booking desk proof: FAIL (1 of 22)"]);
check(/ failures=1 verb-errors=3 /.test(proofFail[0]), `a FAIL proof counts only its failed step (got '${proofFail[0]}')`);
check(proofFail[1]?.startsWith("FAIL  2e"), "a FAIL proof shows the failed step first");
check(proofFail.some((l) => /verb: .*no_session/.test(l)), "a FAIL proof still shows the verb errors under the step");
const noVerdict = sum("harness", 1, ["client 1: s:1 click X -> error widget_not_found"]);
check(/ failures=1 /.test(noVerdict[0]), "without a proof verdict a verb error stays a failure");

const timeout = sum("e2e", 1, ["boot", "TIMEOUT after 300s", "..."]);
check(timeout.some((l) => l.includes("TIMEOUT after 300s")), "a timeout is shown");

const skipped = sum("validate", 0, [...Array.from({ length: 20 }, (_, i) => `PASS  validate/c${i}.mjs (0.1 s)`), "SKIP  validate/validate-scripts.ps1 (LF_VALIDATE_SKIP)", "validate: 20 check(s), 0 failed (3 s)"]);
check(skipped.some((l) => l.includes("validate-scripts.ps1")), "a skipped check is named in the summary");
check(skipped.some((l) => l.startsWith("validate: 20 check(s)")), "validate's own verdict line is kept");

const redPass = sum("test", 0, [...Array.from({ length: 30 }, (_, i) => `noise ${i}`), "test-e2e: red proof (every listed test must go red with its RedProof() hook on)", "  RED-OK zz/a (fails with the hook on, 2 assertions)", "  red: the act produced five (expected 5, got 0)", "test-e2e: RED PROOF OK (all 1 listed test(s) fail with the hook on)"]);
check(redPass.some((l) => l.includes("RED-OK zz/a")) && redPass.some((l) => l.includes("RED PROOF OK")) && redPass[0].includes("failures=0"), "a passing --red run keeps its RED-OK lines and verdict, and counts no failure");

const warned = sum("session-up", 0, [...Array.from({ length: 20 }, (_, i) => `session: queued ${i}`), "pool: the session of x is past its 20 min cap with 3 waiting; warned, it closes in 5 min", "session: ready in 25.7 s; 1 client(s) joined"]);
check(warned.some((l) => l.includes("past its 20 min cap")), "a pool warning that changes a decision is shown");
check(warned.some((l) => l.includes("session: ready")), "the ready line is kept");

const fixture = sum("wt-ship", 0, [...Array.from({ length: 12 }, (_, i) => `PASS  validate/c${i}.mjs (0.1 s)`), "PASS  validate/pool-selftest.mjs (0.5 s)", "pool: the session of x is past its 20 min cap with 1 waiting; warned, it closes in 5 min", "WARN  pool: the scheduler reclaimed this run's slot", "PASS  validate/validate-worktrees.ps1 (1 s)", "WARN  worktree 'a' is clean"]);
check(fixture.some((l) => l.includes("warnings=1 ")) && !fixture.some((l) => l.includes("scheduler reclaimed")), "warnings printed by a passing selftest (pool fixtures) are not this run's warnings, a check's own WARN is");

const short = sum("look", 0, ["look: 17/17 shot(s) in 30.8 s", "  bank: tmp\\look\\bank\\contact.jpg"]);
check(short.length === 3 && short[2].includes("contact.jpg"), `a run of at most ${PASSTHROUGH} lines prints as it is`);

const silentFail = sum("build", 2, Array.from({ length: 40 }, (_, i) => `line ${i}`));
check(silentFail.length > 12 && silentFail.some((l) => l === "line 39"), "a failure with no recognisable error shows the end of the transcript");

const stepFail = sum("keys-proof", 1, [...Array.from({ length: 20 }, (_, i) => `client 1: s:abc step ${i} -> ok x`), "client 2: s:abc use LF_X Door -> error no_target", "keys proof: FAIL"]);
check(stepFail.some((l) => l.includes("-> error no_target")) && stepFail.some((l) => l.includes("keys proof: FAIL")), "a failing proof step and its verdict are shown");

// A gate whose suite was reused: the CACHED line survives the six-line keep cap (it was squeezed out once).
const gateCached = sum("wt-gate", 0, ["=== ci: test ===", "test: CACHED pass, same inputs as the run at T on pc in w (5/5 passed, tier=all); key abc", ...Array.from({ length: 12 }, (_, i) => `test-e2e: SUMMARY tier=all passed=${i} failed=0 total=${i} (1 s)`)]);
check(gateCached.some((l) => l.startsWith("test: CACHED pass")), "a reused test pass is always shown");

});

// ---- the real quick commands
function run(args, env = {}) {
  const r = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), ...args], {
    cwd: ROOT,
    encoding: "utf8",
    windowsHide: true,
    env: { ...process.env, LF_QUIET_CHILD: "", LF_VERBOSE: "", LF_OUTPUT: "", ...env },
  });
  const lines = `${r.stdout}${r.stderr}`.split(/\r?\n/).filter((l, i, a) => l !== "" || i < a.length - 1);
  return { lines, code: r.status };
}

const budgets = [
  ["help", ["help"], 12],
  ["wt help", ["wt", "help"], 6],
];
S.add("help budgets", () => {
  for (const [name, args, max] of budgets) {
    const r = run(args);
    check(r.lines.length <= max, `${name} stays inside ${max} lines (got ${r.lines.length})`);
  }
  const full = run(["help", "--verbose"]);
  check(full.lines.length > 60, `help --verbose still prints the full usage (got ${full.lines.length} lines)`);
});
// pool status prints one row per busy lane and per queued job, so its length follows the live pool:
// 43 lines on a busy afternoon (2026-11-14) failed this check for a reason that is not a bug. The
// budget is for a fixed pool state: a scratch checkout with only this PC, an empty hub, and a queue
// of 30 waiting jobs (the per-lane cap of 4 must keep it short).
S.add("pool status fixture", async () => {
  const fx = scratchDir("lf-pool-budget-");
  try {
    gitSync(["init", "-q", fx], { windowsHide: true });
    writeFileSync(join(fx, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "lf-testbox", disabled: true }, { name: "lf-cloud", disabled: true }] } }));
    mkdirSync(join(fx, "tmp", "wt", "pool", "queue"), { recursive: true });
    const script = join(fx, "status.mjs");
    const pool = pathToFileURL(join(ROOT, "tools", "remote", "pool.mjs")).href;
    writeFileSync(script, `import { cmdPoolStatus, writeTicket } from ${JSON.stringify(pool)};
const root = process.argv[2];
const jobs = Number(process.argv[3]);
for (let i = 0; i < jobs; i++) writeTicket(root, { pid: process.pid, at: new Date().toISOString(), lane: i % 2 ? "test" : "session", slug: "fx-" + i, purpose: i % 2 ? "test" : "session", priority: "normal", machines: ["local"], clients: 1, profile: "lowspec" }, Date.now() + i);
cmdPoolStatus(root, false);
`);
    for (const jobs of [0, 30]) {
      // Not spawnSync's wall-clock `timeout`: it expired on a healthy child when the CI runner froze for minutes (2026-12-04,
      // "section 'pool status fixture' ended with exit 1 after 73221 ms"). spawnWithBudget counts the child's own time only.
      const r = await spawnWithBudget(process.execPath, [script, fx, String(jobs)], { cwd: fx, budgetMs: 120000, env: { ...process.env, LF_TESTBOX: "", LF_QUIET_CHILD: "1" } });
      const lines = `${r.stdout}${r.stderr}`.split(/\r?\n/).filter((l, i, a) => l !== "" || i < a.length - 1);
      check(r.status === 0 && lines.some((l) => l.startsWith("queue: ")), `pool status (fixture, ${jobs} queued) ran (exit ${r.status}): ${lines.slice(0, 3).join(" | ")}`);
      check(lines.length <= 40, `pool status stays inside 40 lines with ${jobs} queued jobs (got ${lines.length})`);
      if (jobs) check(lines.some((l) => /^queue: 30 waiting/.test(l)), "the fixture queue of 30 jobs is the one printed");
    }
  } finally {
    rmSync(fx, { recursive: true, force: true });
  }
});

// validate with every check but one skipped: the wrapper's output, not the checks', is under test.
S.add("validate wrapper output", () => {
const keep = "validate-no-bom.mjs";
const skipAll = readdirSync(join(ROOT, "tools", "validation")).filter((f) => /\.(mjs|ps1)$/.test(f) && f !== keep);
const v = run(["validate"], { LF_VALIDATE_SKIP: skipAll.join(","), LF_VALIDATE_ALL: "1" });
check(v.lines.length <= 14 + 1, `validate stays inside 14 lines (got ${v.lines.length})`);
check(v.lines[0]?.startsWith("SUMMARY validate "), `validate starts with a SUMMARY line (got '${v.lines[0]}')`);
check(v.lines.some((l) => /^skipped \d+ check/.test(l)), "validate names the checks it skipped");
const vv = run(["validate", "--verbose"], { LF_VALIDATE_SKIP: skipAll.join(","), LF_VALIDATE_ALL: "1" });
check(vv.lines.length > v.lines.length && vv.lines.some((l) => l.startsWith("PASS")), "validate --verbose restores the per-check lines");

});

process.exit(await S.run({
  failed: () => failed,
  summary: (n) => (n ? "output-budget-selftest: FAIL" : "output-budget-selftest: OK (summaries, caps, skips and timeouts kept; help, wt help, pool status, validate inside their budgets)"),
}));
