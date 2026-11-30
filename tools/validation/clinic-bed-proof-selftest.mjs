// tools/validation/clinic-bed-proof-selftest.mjs
// inputs: agent-box/proofs/clinic-bed-proof.mjs
//
// #5473: clinic-bed-proof read the patient's height once, 0.7 s after the wake, from the medic's replicated copy of the
// patient. That copy trailed the server: the read still showed the old floor spot (0.00 m) while the server had put the
// patient on the mattress, and the proof failed a bed that works (2026-11-30 round part 2; the same proof passed at
// 0.50 m an hour later). `layHeight` takes the highest reading over the lying window. This checks it and the judge.
// red-proof: 2026-11-30, with `layHeight` returning its first reading this printed "FAIL layHeight keeps the highest
// reading of a stale-then-moved series" and exited 1; restored, it passes.
import { cameraOffset, judgeLay, layHeight } from "../../agent-box/proofs/clinic-bed-proof.mjs";

let failed = 0;
const ok = (cond, what) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${what}`);
  }
};

// A stale first read, then the replicated move onto the mattress, then the step-down already under way.
ok(layHeight([0, 0.5, 0.5, 0.1]) === 0.5, "layHeight keeps the highest reading of a stale-then-moved series");
ok(judgeLay(layHeight([0, 0.5, 0.5, 0.1]), 0, false).length === 0, "a stale first read does not fail a bed that works");
ok(layHeight([0, 0, 0, 0]) === 0, "layHeight of four floor readings is the floor");
ok(judgeLay(layHeight([0, 0, 0, 0]), 0, false).length === 1, "a patient who never left the floor still fails the lay step");
ok(Number.isNaN(layHeight([])), "layHeight of no readings is NaN");
ok(layHeight([NaN, 0.42]) === 0.42, "layHeight skips a non-number reading");
ok(judgeLay(0.5, 0.6, false).length === 1, "a patient left on the mattress with no warning still fails the step");
ok(judgeLay(0.5, 0.6, true).length === 0, "a patient left on the mattress with the no-room warning passes");

// The camera stands 1.7 m off toward the medic, its eye a metre over the target.
const [ox, oy, oz] = cameraOffset([10, 11.2, 20], [12, 11, 20]);
ok(Math.abs(ox - 1.7) < 1e-9 && Math.abs(oz) < 1e-9, "the camera offset points at the medic");
ok(Math.abs(oy - (1.0 - 1.6)) < 1e-9, "the camera offset puts the eye a metre over the target");
const [bx, , bz] = cameraOffset([10, 11, 20], [10, 11, 20]);
ok(bx === 1.7 && bz === 0, "a medic on top of the patient still gives a camera side");

if (failed) {
  console.log(`clinic-bed-proof-selftest: ${failed} failure(s)`);
  process.exit(1);
}
console.log("clinic-bed-proof-selftest: ok");
