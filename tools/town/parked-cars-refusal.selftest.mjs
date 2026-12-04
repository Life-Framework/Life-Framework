// tools/town/parked-cars-refusal.selftest.mjs - `town fit` and `town drops` send a parked-cars slot to `town parked-cars`.
//
// Run: node tools/town/parked-cars-refusal.selftest.mjs
//   - `town fit <place> parked-cars` (and --check) refuses with a line that names `town parked-cars`, not `town drops`;
//   - a parcel-drops outposts slot still points at `town drops`;
//   - `town drops <place> parked-cars` refuses and names `town parked-cars`, so it never overwrites the markers.
//   - a parked-cars rerun carries hand-seated rows (board, lamps) over and rewrites only the markers (#6087).
// red-proof: with PARKED_CARS_KIT pointed at a kit no slot uses (the guard off), four cases printed FAIL and
// `town drops montignac parked-cars --dry` ran on to its parcel-drop plan (2026-12-03).
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { main as dropsMain } from "./drops.mjs";
import { outpostsRefusal, planFit } from "./fit.mjs";
import { carriedRows } from "./parked-cars.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
const check = (cond, msg) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};

const cars = { id: "parked-cars", host: "outposts", kit: "parked-cars" };
const police = { id: "police-cars", host: "outposts", kit: "parked-cars" };
const parcels = { id: "fuel-drops", host: "outposts", kit: "parcel-drops" };

const msg = outpostsRefusal("montignac", "parked-cars", cars);
check(/town parked-cars montignac/.test(msg) && !/run tools\\cli town drops/.test(msg), "the parked-cars refusal names town parked-cars");
check(/--slot police-cars/.test(outpostsRefusal("montignac", "police-cars", police)), "a police-cars slot names its --slot");
check(/run tools\\cli town drops montignac fuel-drops/.test(outpostsRefusal("montignac", "fuel-drops", parcels)), "a parcel-drops slot still points at town drops");

// planFit itself (what `town fit` and `--check` run) returns that line as its error.
const template = { kind: "village", slots: [cars] };
const planned = planFit({ place: "montignac", slot: "parked-cars", dossier: {}, mapping: { slots: {} }, template }, { root: ROOT });
check(!planned.ok && planned.errors.some((e) => /town parked-cars montignac/.test(e)), "planFit refuses a parked-cars slot with the town parked-cars line");

// `town drops` refuses a parked-cars slot (dry, so the branch guard does not matter) and writes nothing.
const lines = [];
const log = console.log;
console.log = (...a) => lines.push(a.join(" "));
let code;
try {
  code = await dropsMain(["montignac", "parked-cars", "--dry"], { root: ROOT });
} finally {
  console.log = log;
}
check(code === 1 && lines.some((l) => /^REFUSE/.test(l) && /town parked-cars montignac/.test(l)), `town drops refuses a parked-cars slot (exit ${code}: ${lines.join(" | ").slice(0, 160)})`);

// A rerun keeps a hand-seated board and the bay's street lamps, and drops the markers it rewrites (#6087).
const layerText = [
  'GenericEntity Fit_x_car_b32_1 : "{5D2B8E41A7C3906F}Prefabs/Systems/Vehicles/LF_PoliceCarMarker.et" {\n coords 1 2 3\n}\n',
  'GenericEntity Fit_x_car_b09_1 : "{C48202E5BB6761C0}Prefabs/Systems/Vehicles/LF_ParkedCarMarker.et" {\n coords 1 2 3\n}\n',
  'GenericEntity Fit_x_board : "{AEFD}Prefabs/Props/Police/LF_PoliceCarPoolBoard.et" {\n coords 1 2 3\n}\n',
  'GenericEntity Fit_x_lamp_1 : "{E021}Prefabs/Structures/Infrastructure/Lamps/LampStreet_E_01/LampStreet_E_01_4m.et" {\n coords 1 0.1 3\n}\n',
].join("");
const kept = carriedRows(layerText).map((b) => b.split(" ")[1]);
check(kept.join(",") === "Fit_x_board,Fit_x_lamp_1", `a rerun carries the board and the lamp, not the markers (got ${kept.join(",")})`);

if (failed) {
  console.log(`parked-cars-refusal selftest: ${failed} failed`);
  process.exit(1);
}
console.log("parked-cars-refusal selftest: OK");
