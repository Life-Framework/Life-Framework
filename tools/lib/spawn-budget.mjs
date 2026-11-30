// tools/lib/spawn-budget.mjs - run a child with a time budget that does not count a freeze of this machine.
//
// `spawnSync(..., { timeout })` is a wall-clock timer. When the box stalls (sleep, a hypervisor pause, a 6-minute
// scanner hang: the main guard saw "plus 368 s this process was frozen" on 2026-11-29) the timer is already past its
// limit when the machine wakes, and a healthy child is killed with exit null, so a selftest that spawns one fails its
// assertions on a run that was fine (validate-worktrees-selftest, 11-29 19:42). This runs the child asynchronously
// under the validate runner's watchdog (tools/lib/check-budget.mjs): a tick that arrives late is a freeze, and the
// child's own time is its wall time minus every freeze it sat through. A child that really hangs is still killed
// with its process tree once its own time passes the budget.
//
//   const r = await spawnWithBudget("powershell.exe", args, { cwd, env, budgetMs: 120000 });
//   r = { status, signal, stdout, stderr, timedOut, ownMs, frozenMs }   (status 124 on a timeout, like the runner)
import { spawn } from "node:child_process";
import { createWatchdog } from "./check-budget.mjs";
import { killTreeSync } from "./wb-until.mjs";

export function spawnWithBudget(cmd, args, { budgetMs = 120000, now = Date.now, tickMs = 1000, graceMs = 3000, ...spawnOpts } = {}) {
  return new Promise((resolveRun) => {
    let stdout = "";
    let stderr = "";
    let settled = false;
    let child = null;
    const finish = (r) => {
      if (settled) return;
      settled = true;
      dog.stop();
      resolveRun({ stdout, stderr, ...r });
    };
    const dog = createWatchdog({
      now,
      tickMs,
      graceMs,
      onTimeout: (_key, ms) => {
        if (child?.pid) killTreeSync(child.pid);
        finish({ status: 124, signal: null, timedOut: true, ownMs: ms, frozenMs: dog.frozenMs(), stderr: `${stderr}\nspawnWithBudget: killed after ${Math.round(ms / 1000)} s of its own time (budget ${Math.round(budgetMs / 1000)} s)\n` });
      },
    });
    dog.start("child", budgetMs);
    child = spawn(cmd, args, { windowsHide: true, stdio: ["ignore", "pipe", "pipe"], ...spawnOpts });
    child.stdout.setEncoding("utf8");
    child.stderr.setEncoding("utf8");
    child.stdout.on("data", (d) => { stdout += d; });
    child.stderr.on("data", (d) => { stderr += d; });
    child.on("error", (e) => {
      const end = dog.end("child");
      finish({ status: 1, signal: null, timedOut: false, ownMs: end?.ownMs ?? 0, frozenMs: end?.frozenMs ?? 0, stderr: `${stderr}failed to spawn ${cmd}: ${e.message}` });
    });
    child.on("close", (code, signal) => {
      const end = dog.end("child"); // ticks first: a freeze that ended just before the close is counted, not blamed
      if (!end) return; // already timed out
      finish({ status: code, signal, timedOut: false, ownMs: end.ownMs, frozenMs: end.frozenMs });
    });
  });
}
