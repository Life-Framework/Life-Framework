// tools/town/drops-refusal.selftest.mjs - `town drops` (and `town fit`) refuse every outposts slot that is not a real drop slot.
//
// Run: node tools/town/drops-refusal.selftest.mjs
//   - a real drops slot (parcel-drops, fuel-drops, bus-stops, ...) is accepted;
//   - square-evening (event markers), parked-cars, night-lights, street-life and the hand-authored kits are refused with a line that
//     names the right command (`town parked-cars`, `town street-life`, `nightlights.mjs`) or says to leave the slot alone;
//   - `town drops saint-philippe square-evening --dry` exits 1 with that line and plans nothing;
//   - every outposts slot of the templates is either a drop slot DROP_KITS can place or refused, so a new kit cannot slip past.
// red-proof: with DROP_SLOT_KITS widened to every outposts kit (the guard off), square-evening, night-lights and street-life printed
// FAIL and `town drops saint-philippe square-evening --dry` ran on to a parcel-drop plan; the 2026-12-04 run of it rewrote the
// eight dusk-walker markers into five parcel drops.
import { readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { DROP_KITS, main as dropsMain } from "./drops.mjs";
import { DROP_SLOT_KITS, dropsRefusal, outpostsRefusal } from "./fit.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
const check = (cond, msg) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};
const slot = (id, kit) => ({ id, kit: kit ?? id, host: "outposts" });

// A real drops slot is accepted, whatever the id.
for (const kit of DROP_SLOT_KITS) {
  check(dropsRefusal("saint-philippe", kit, slot(kit)) === null, `${kit} is a drop slot and must not be refused`);
  check(!!DROP_KITS[kit], `${kit} is in DROP_SLOT_KITS but DROP_KITS has no prop for it`);
}
check(dropsRefusal("saint-philippe", "fuel-drops-east", slot("fuel-drops-east", "fuel-drops")) === null, "a second slot of a drop kit is accepted");

// Each refusal names the right command.
const say = (id, kit) => dropsRefusal("saint-philippe", id, slot(id, kit)) ?? "";
check(/leave it/.test(say("square-evening")) && /event markers/.test(say("square-evening")), `square-evening: "${say("square-evening")}"`);
check(/town parked-cars saint-philippe(?! --slot)/.test(say("parked-cars")), `parked-cars: "${say("parked-cars")}"`);
check(/town parked-cars saint-philippe --slot police-cars/.test(say("police-cars", "parked-cars")), `police-cars: "${say("police-cars", "parked-cars")}"`);
check(/nightlights\.mjs saint-philippe/.test(say("night-lights")), `night-lights: "${say("night-lights")}"`);
check(/town street-life saint-philippe/.test(say("street-life")), `street-life: "${say("street-life")}"`);
for (const kit of ["bins", "loot", "anniversary", "cashvan", "czech-signs", "road-signs"]) {
  check(/not a drop slot/.test(say(kit)) && /by hand/.test(say(kit)), `${kit}: "${say(kit)}"`);
}
check(/town drops/.test(outpostsRefusal("saint-philippe", "fuel-drops", slot("fuel-drops"))) && !/not a drop slot/.test(outpostsRefusal("saint-philippe", "fuel-drops", slot("fuel-drops"))), "town fit still points a drop slot at town drops");
check(/not a drop slot/.test(outpostsRefusal("saint-philippe", "square-evening", slot("square-evening"))), "town fit no longer sends square-evening to town drops");

// Every outposts slot of every template is placeable by drops or refused.
for (const kind of ["town", "village"]) {
  const template = JSON.parse(readFileSync(join(ROOT, "tools", "town", "templates", `${kind}.json`), "utf8"));
  for (const s of template.slots.filter((x) => x.host === "outposts")) {
    check(DROP_SLOT_KITS.includes(s.kit) === (dropsRefusal("p", s.id, s) === null), `${kind}/${s.id} (${s.kit}): refusal and allowlist disagree`);
  }
}

// `town drops` itself: dry, so the branch guard does not matter; a refused slot plans and writes nothing.
for (const [id, want] of [["square-evening", /event markers/], ["night-lights", /nightlights\.mjs/], ["parked-cars", /town parked-cars saint-philippe/]]) {
  const lines = [];
  const log = console.log;
  console.log = (...a) => lines.push(a.join(" "));
  let code;
  try {
    code = await dropsMain(["saint-philippe", id, "--dry"], { root: ROOT });
  } finally {
    console.log = log;
  }
  check(code === 1 && lines.length === 1 && /^REFUSE/.test(lines[0]) && want.test(lines[0]), `town drops saint-philippe ${id} refuses (exit ${code}: ${lines.join(" | ").slice(0, 200)})`);
}

if (failed) {
  console.log(`drops-refusal selftest: ${failed} failed`);
  process.exit(1);
}
console.log("drops-refusal selftest: OK");
