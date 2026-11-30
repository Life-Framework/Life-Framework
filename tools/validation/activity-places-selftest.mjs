// tools/validation/activity-places-selftest.mjs - validate-activity-places (#5241).
// inputs: tools/validation/validate-activity-places.mjs, tools/validation/activity-places-selftest.mjs, tools/map/lib/places.mjs
//
// Builds a throwaway pack with one island layer (a fuel till place and an outpost component) and one activity file,
// then plants each violation and checks the validator names it:
//   - a clean tree passes (a kind with no id, an outpost by its component id, a pending place);
//   - a row whose place id no layer registers fails, which is the south outpost row's old "marcel";
//   - a step whose target id no layer registers fails;
//   - a kind no layer places fails;
//   - a pending place passes only while it is listed.
//
// red-proof: 2026-11-30, the real validator on the tree before the fix printed two `FAIL place:` lines for
// southoutpost ("marcel", row and step) and exit 1; with the row on outpost "south" it passes.
import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { checkActivityPlaces } from "./validate-activity-places.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const row = (id, kind, place, stepKind, stepId) =>
  ` LF_ActivityDef "{A00B78A173E7FA1D}" {\n  m_sId "${id}"\n  m_sPlaceKind "${kind}"\n${place ? `  m_sPlaceId "${place}"\n` : ""}` +
  `  m_aSteps {\n   LF_ActivityStep "{B00B78A173E7FA1D}" {\n    m_sStepId "s"\n    m_sTargetKind "${stepKind}"\n${stepId ? `    m_sTargetId "${stepId}"\n` : ""}   }\n  }\n }\n`;
const conf = (rows) => `LF_ActivityConfig {\n m_aActivities {\n${rows} }\n}\n`;

const dir = scratchDir("lf-activity-places-");
const pack = join(dir, "addons", "LF_Everon1989");
const layers = join(pack, "Worlds", "MainWorld", "MainWorld_Layers");
for (const d of [layers, join(pack, "Configs", "Activities"), join(pack, "Missions")]) mkdirSync(d, { recursive: true });
writeFileSync(
  join(layers, "Place_test.layer"),
  'GenericEntity Till {\n components {\n  LF_PlaceComponent "{43954724202F2C18}" {\n   m_sKind "FuelTill"\n   m_sId "test.till"\n  }\n }\n coords 1 2 3\n}\n' +
    'GenericEntity Camp {\n components {\n  LF_OutpostComponent "{5E8C31A47D92B6F0}" {\n   m_sOutpostId "south"\n  }\n }\n coords 4 5 6\n}\n',
);

const LATE = ["late"];
const PENDING = { "Townsfolk|teacher": "not placed yet" };
const set = (rows, pending = PENDING) => {
  writeFileSync(join(pack, "Configs", "Activities", "LF_Activities_Test.conf"), conf(rows));
  return checkActivityPlaces(dir, LATE, pending).fails;
};

let fails = set(row("late", "FuelTill", "", "FuelTill", ""));
check(fails.length === 0, `a kind with no id passes when the kind is placed (${fails.join("; ")})`);

fails = set(row("late", "outpost", "south", "outpost", "south"));
check(fails.length === 0, `an outpost row passes by its component id (${fails.join("; ")})`);

fails = set(row("late", "Townsfolk", "teacher", "Townsfolk", "teacher"));
check(fails.length === 0, `a listed pending place passes (${fails.join("; ")})`);

fails = set(row("late", "Townsfolk", "teacher", "Townsfolk", "teacher"), {});
check(fails.length === 2, `an unlisted unplaced place fails on the row and the step (${fails.length})`);

fails = set(row("late", "Townsfolk", "marcel", "outpost", "south"));
check(fails.some((f) => f.startsWith("place:") && f.includes('"marcel"') && f.includes("shows a distance")), "an unplaced place id on the row fails");

fails = set(row("late", "outpost", "south", "Townsfolk", "marcel"));
check(fails.some((f) => f.startsWith("place:") && f.includes('"marcel"') && f.includes("guides to")), "an unplaced target id on a step fails");

fails = set(row("late", "StillBarn", "", "StillBarn", ""));
check(fails.length === 2, `a kind no layer places fails (${fails.length})`);

fails = set(row("other", "StillBarn", "", "StillBarn", ""));
check(fails.length === 0, "a row outside the late list is not judged");

process.exit(failed ? 1 : 0);
