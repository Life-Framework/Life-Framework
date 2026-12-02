// Pins the shutdown-save check of `tools\cli wt e2e` (#830): a pass 1 log with
// inputs: tools/**, agent-box/**, .githooks/**
// `session ended without a shutdown save`, with no host stop request, or with the
// feature statics reset before the SHUTDOWN save fails; a host-stop close that
// writes the SHUTDOWN save and then resets the statics passes.
// #3630: a leg that holds LF_Test_CargoBedPersist fails when its pass 2 log has no `e2e restart: e2e-cargo-bed-truck`
// line (missingRestartProofs; red observed 2026-11-19 with the truck seed disabled: `tools\cli e2e` printed
// `FAILED in pass 2 (restart proof): cargo bed truck keeps its logs (#3266) never reached its check`, exit 1).
// red-proof: with checkShutdownSave ignoring the reset order this printed
// "statics reset before the shutdown save passes" and exited 1.
// Same-second saves (2026-11-30): the reload loaded the MANUAL save when the SHUTDOWN save shared its whole-second
// m_iSavedAtUnix (the main guard's pre-move e2e flake). test-e2e.ps1 must wait over a second after the marker.
// red-proof: with $HostStopAfterGapMs = 0 this printed "test-e2e.ps1 waits over 1000 ms between the
// -HostStopAfter line and the stop file (got 0 ms)" and exited 1 (2026-11-30).
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { selftestE2eShutdown } from "../test/e2e-shutdown.mjs";

const failures = selftestE2eShutdown();
const ps1 = readFileSync(join(dirname(fileURLToPath(import.meta.url)), "..", "test", "test-e2e.ps1"), "utf8");
const gap = ps1.match(/\[int\]\$HostStopAfterGapMs\s*=\s*(\d+)/);
const gapMs = gap ? Number(gap[1]) : 0;
if (gapMs <= 1000) failures.push(`test-e2e.ps1 waits over 1000 ms between the -HostStopAfter line and the stop file (got ${gapMs} ms)`);
const block = ps1.slice(ps1.indexOf("if ($HostStopAfter) {"), ps1.indexOf("profile\\lf-host-stop"));
if (!/Start-Sleep -Milliseconds \$HostStopAfterGapMs/.test(block)) failures.push("test-e2e.ps1 sleeps $HostStopAfterGapMs after the marker, before it writes the stop file");
if (failures.length) {
  console.log("e2e-shutdown-selftest: FAIL");
  for (const failure of failures) console.log(`  ${failure}`);
  process.exit(1);
}
console.log("e2e-shutdown-selftest: OK (shutdown save written, host stop, statics reset after the save)");
