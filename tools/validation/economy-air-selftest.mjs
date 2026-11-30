// Proves the air section of `tools\cli economy` (#5297, epic #4142, decision D7): the pilot license and the civil UH-1H
// as hours of work on each rung, flagged when the helicopter leaves 15 to 18 hours on the master rung. The shipped
// prices ($14,000 and $750) read from the real files must sit in the window and flag nothing; a planted $9,000
// helicopter must raise the window flag; a missing price must raise a price flag, not print a zero.
// inputs: tools/lib/economy-air.mjs, tools/commands/economy.mjs, tools/validation/economy-air-selftest.mjs, addons/LifeFramework/Scripts/Game/Feature/License/LF_FlightCheck.c, addons/LF_Everon1989/Configs/Vehicles/LF_VehiclePrices_Everon1989/LF_Hangar_Everon1989.conf
// red-proof: written first, before tools/lib/economy-air.mjs existed: the import failed and it printed no "OK" line;
// with a stub that returned no rows or flags it printed "FAIL the shipped helicopter price is read" and "FAIL a $9,000
// helicopter is flagged outside 15 to 18 hours". With the lib it prints "economy-air-selftest: OK".
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { AIR_RUNGS, airReport, helicopterPrice, licensePrice } from "../lib/economy-air.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const addons = join(root, "addons");
const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };

// 1. The shipped prices, read from the files.
expect(helicopterPrice(addons) === 14000, `the shipped helicopter price is read ($14,000, got ${helicopterPrice(addons)})`);
expect(licensePrice(addons) === 750, `the shipped license fee is read ($750, got ${licensePrice(addons)})`);

// 2. The section lists every rung with both hours, and the shipped prices sit in the master window.
const shipped = airReport({ addonsDir: addons });
expect(shipped.rows.length === AIR_RUNGS.length, "the air section lists one row per rung");
for (const r of shipped.rows) expect(r.licenseHours > 0 && r.helicopterHours > r.licenseHours && r.totalHours >= r.helicopterHours, `rung ${r.rung} lists license, helicopter and both hours`);
const master = shipped.rows.find((r) => r.rung === "master");
expect(master && master.helicopterHours >= 15 && master.helicopterHours <= 18, `the $14,000 helicopter is 15 to 18 h on the master rung (got ${master?.helicopterHours})`);
expect(shipped.flags.length === 0, `the shipped prices flag nothing (got ${shipped.flags.map((f) => f.text).join("; ")})`);
expect(shipped.lines.length === AIR_RUNGS.length + 1 && shipped.lines.some((l) => /AIR master/.test(l) && /helicopter 15\./.test(l)), "the section prints a header and one AIR line per rung");

// 3. A planted $9,000 helicopter lands under 15 hours on the master rung and is flagged.
const cheap = airReport({ addonsDir: addons, opts: { air: { helicopter: 9000 } } });
expect(cheap.flags.some((f) => f.kind === "air-window"), "a $9,000 helicopter is flagged outside 15 to 18 hours");
expect(cheap.lines.some((l) => /OUTSIDE 15 TO 18 H/.test(l)), "the flagged line says so");
// ...and a $20,000 one lands over 18.
expect(airReport({ addonsDir: addons, opts: { air: { helicopter: 20000 } } }).flags.some((f) => f.kind === "air-window"), "a $20,000 helicopter is flagged outside 15 to 18 hours");

// 4. A price that cannot be found is a flag, never a silent zero.
const none = airReport({ addonsDir: join(root, "tmp", "no-such-addons") });
expect(none.rows.length === 0 && none.flags.length === 2 && none.flags.every((f) => f.kind === "air-price"), "a missing price raises a price flag");

// 5. The command wires the section in.
const cmd = readFileSync(join(root, "tools", "commands", "economy.mjs"), "utf8");
expect(/airReport/.test(cmd) && /report\.air\b/.test(cmd), "tools/commands/economy.mjs prints the air section and puts it in --json");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-air-selftest: OK");
