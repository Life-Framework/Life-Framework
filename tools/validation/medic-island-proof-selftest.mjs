// tools/validation/medic-island-proof-selftest.mjs
// inputs: agent-box/proofs/medic-island-proof.mjs, agent-box/harness.mjs
//
// #5065 medic half: the regressions replay of 2026-12-01 sent `{ verb: "stand", words: [<desk>] }`; the harness built
// `stand undefined` (RegExp.test(undefined) matched the text "undefined"), the server answered entity_not_found and the
// replay wrote "the harness cannot reach the clinic desk". The desk was fine. This checks that the command line is built
// from `words` for stand and use, that a missing name is refused instead of sent, and the judge of the clock-in proof.
// red-proof: 2026-12-01, with token() the old regexp-only test this printed "FAIL a stand with no name is refused" and
// "FAIL stand words is the same command as entityName" and exited 1; restored, it passes.
import { buildLine } from "../../agent-box/harness.mjs";
import { judgeClockIn } from "../../agent-box/proofs/medic-island-proof.mjs";

let failed = 0;
const ok = (cond, what) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${what}`);
  }
};
const throws = (fn) => {
  try {
    fn();
    return false;
  } catch {
    return true;
  }
};

const DESK = "Fit_saint_philippe_clinic_lf_medic_duty_desk";
ok(buildLine(3, { verb: "stand", words: [DESK] }) === `3 stand ${DESK}`, "stand words is the same command as entityName");
ok(buildLine(3, { verb: "stand", words: [DESK, "n2"] }) === `3 stand ${DESK} n2`, "stand words carries the side");
ok(buildLine(3, { verb: "use", words: ["LF_DutyAction", DESK] }) === `3 use LF_DutyAction ${DESK}`, "use words is the same command as className and entityName");
ok(buildLine(3, { verb: "use", words: ["LF_DutyAction"] }) === "3 use LF_DutyAction", "a bare use by words has no name");
ok(throws(() => buildLine(3, { verb: "stand" })), "a stand with no name is refused");
ok(throws(() => buildLine(3, { verb: "use" })), "a use with no class is refused");

const civ = { faction: "CIVILIAN", duty: "0", idcard: "none" };
ok(judgeClockIn(civ, { faction: "MEDIC", duty: "1" }).length === 0, "a newcomer with no ID who is a medic on duty passes");
ok(judgeClockIn(civ, { faction: "CIVILIAN", duty: "0" }).length === 1, "a desk that refused the clock-in fails");
ok(judgeClockIn({ ...civ, idcard: "LF_ID" }, { faction: "MEDIC", duty: "1" }).length === 1, "a start with an ID card does not prove the no-ID claim");

if (failed) {
  console.log(`medic-island-proof-selftest: ${failed} failure(s)`);
  process.exit(1);
}
