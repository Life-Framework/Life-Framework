// Clicks each button of the playtest launcher's choice window (tools/release/launcher/play.ps1
// inputs: tools/**, agent-box/**, .githooks/**
// -ClickTest) and checks the pick comes back. playtest-m2-2 shipped a launcher whose buttons threw
// "The property 'Tag' cannot be found" on the first real click; the -ShotTo screenshot never clicks.
// red-proof (#4793 flake): the old window-based click (Shown event + PerformClick) timed out at 30 s on a loaded runner; with a 1 s timeout it fails every run (ETIMEDOUT). Now no window is shown.
// red-proof 2026-12-04 (frozen runner): a 120 s spawnSync timeout still failed both picks ("spawnSync powershell ETIMEDOUT", 24 s of own time plus 244 s of frozen runner) because the timer is wall-clock; spawnWithBudget counts only the child's own time (its freeze handling is proved red/green in check-budget-selftest).
// red-proof: with the click handler restored to `$form.Tag = $result` it printed
// "solo: no pick (picked=)", with no window on screen.
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnWithBudget } from "../lib/spawn-budget.mjs";

if (process.platform !== "win32") {
  console.log("launcher-click-selftest: skipped (Windows only)");
  process.exit(0);
}
const script = join(dirname(fileURLToPath(import.meta.url)), "..", "release", "launcher", "play.ps1");
const failures = [];
for (const pick of ["solo", "join"]) {
  // hang guard only, and counted in the child's own time (a frozen runner does not use it up): the click is synchronous (#4793)
  const r = await spawnWithBudget("powershell", ["-NoProfile", "-ExecutionPolicy", "Bypass", "-File", script, "-ClickTest", pick], { budgetMs: 120000 });
  const out = `${r.stdout || ""}${r.stderr || ""}`;
  if (r.timedOut) failures.push(`${pick}: hung (killed after ${Math.round(r.ownMs / 1000)} s of its own time)`);
  else if (!out.includes(`picked=${pick}`)) failures.push(`${pick}: no pick (${out.trim().split(/\r?\n/)[0] || `exit ${r.status}`})`);
}
if (failures.length) {
  for (const f of failures) console.error(`launcher-click-selftest: ${f}`);
  process.exit(1);
}
console.log("launcher-click-selftest: ok (solo and join clicks return their pick)");
