// tools/validation/town-drops-refusal-selftest.mjs
// inputs: tools/town/**, docs/everon/places/saint-philippe/mapping.json
//
// Runs tools/town/drops-refusal.selftest.mjs and parked-cars-refusal.selftest.mjs so `tools\cli validate` covers them: `town drops` refuses
// every outposts slot that is not a real drop slot (square-evening, parked-cars, night-lights, ...) and names the right command.
// red-proof: see tools/town/drops-refusal.selftest.mjs; with the allowlist widened, square-evening and night-lights print FAIL.
import { spawnSync } from "node:child_process";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
for (const f of ["drops-refusal.selftest.mjs", "parked-cars-refusal.selftest.mjs"]) {
  const r = spawnSync(process.execPath, [join(ROOT, "tools", "town", f)], { cwd: ROOT, encoding: "utf8" });
  process.stdout.write(r.stdout ?? "");
  process.stderr.write(r.stderr ?? "");
  if (r.status !== 0) failed++;
}
process.exit(failed ? 1 : 0);
