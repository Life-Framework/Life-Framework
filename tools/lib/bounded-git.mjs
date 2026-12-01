// tools/lib/bounded-git.mjs - a synchronous git call that cannot wait forever (#4291).
//
// 2026-11-22: `prs heal` ran `tools\cli validate`; validate-incremental-selftest sat 24 min on
// `git ls-files -z -s --cached` with an empty log and held the heal lock. The plain execFileSync it used has no
// timeout, so a git that never returns (a stuck index read, an fsmonitor daemon that inherited the output pipe and
// keeps it open after git exits, a prompt waiting on stdin) hung the whole validate run.
//
// Here every call has a budget, no stdin (a prompt reads EOF at once) and no fsmonitor daemon, and a git that does
// not answer is run once more (a box freeze makes a healthy wall-clock timer fire early; a real hang hangs again)
// before the call throws a message that names the command, the folder, the budget and what to look at.
//
//   const out = boundedGit(["ls-files", "-z"], { cwd: root });   // stdout as a string, throws on timeout or exit != 0
//   boundedGit(args, { cwd, budgetMs, attempts, cmd })             // cmd: another program (the selftest's hang stand-in)
import { spawnSync } from "node:child_process";

export const GIT_BUDGET_MS = 60000;
export const GIT_ATTEMPTS = 2;

// The reader's one-line summary of a run that did not return (never empty).
export function describeTimeout(cmd, args, cwd, budgetMs, attempts) {
  return `${cmd} ${args.slice(0, 4).join(" ")}${args.length > 4 ? " ..." : ""} did not return within ${Math.round(budgetMs / 1000)} s (${attempts} attempt${attempts === 1 ? "" : "s"}) in ${cwd ?? process.cwd()}; it was killed. Look for a stuck git process (tools\\cli hidden, Task Manager), a .git/index.lock, or a scanner holding the index, then re-run`;
}

export function boundedGit(args, { cwd, budgetMs = GIT_BUDGET_MS, attempts = GIT_ATTEMPTS, cmd = "git", env = process.env, maxBuffer = 1 << 28, allowExit = [] } = {}) {
  const fullArgs = cmd === "git" ? ["-c", "core.fsmonitor=false", ...args] : args;
  let last = null;
  for (let attempt = 1; attempt <= attempts; attempt++) {
    const r = spawnSync(cmd, fullArgs, {
      cwd,
      encoding: "utf8",
      maxBuffer,
      windowsHide: true,
      stdio: ["ignore", "pipe", "pipe"],
      timeout: budgetMs,
      killSignal: "SIGKILL",
      env: { ...env, GIT_TERMINAL_PROMPT: "0", GIT_OPTIONAL_LOCKS: "0" },
    });
    last = r;
    const timedOut = r.error?.code === "ETIMEDOUT" || (r.signal === "SIGKILL" && r.status == null && r.error);
    if (timedOut) continue;
    if (r.error) throw new Error(`${cmd} ${args.slice(0, 4).join(" ")}: ${r.error.message}`);
    if (r.status !== 0 && !allowExit.includes(r.status)) {
      const why = String(r.stderr ?? "").trim() || String(r.stdout ?? "").trim() || "no output";
      throw new Error(`${cmd} ${args.slice(0, 4).join(" ")} exited ${r.status ?? "none"}${r.signal ? ` (${r.signal})` : ""}: ${why}`);
    }
    return r.stdout ?? "";
  }
  const err = new Error(describeTimeout(cmd, args, cwd, budgetMs, attempts));
  err.code = "LF_GIT_TIMEOUT";
  err.result = last;
  throw err;
}
