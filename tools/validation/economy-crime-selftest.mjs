// Proves the crime section of `tools\cli economy` (X-2, #4715; docs/roadmap/next-release-0.3.0.md "The economy table",
// crime). Each crime line's expected clean $/h (gross after the pack's wash cut, less fail share and inputs) must sit in
// its band from the plan, and a line under the civilian rung it sits above is flagged. Fixtures are fed by hand; the
// pack's wash cut (35) and moonshine buyer price (80) are read from the real configs.
// inputs: tools/lib/economy-crime.mjs, tools/lib/economy-perks.mjs (RUNGS),
//         addons/LF_Everon1989/Configs/Crime/LF_Launder_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_BuyerPrices_Everon1989.conf
// red-proof: written first, before tools/lib/economy-crime.mjs existed; the run failed at the import with
// "Cannot find module .../economy-crime.mjs", so no expectation below could pass. Section 9 (the command prints the table)
// was added on the unwired command: it failed "tools\cli economy prints the crime header", "...the Fuel crew till (rung 1b)
// line", "...every crime line" and "--json carries the crime rows"; with the wiring it prints "economy-crime-selftest: OK".
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { CRIME_LINES, cleanPerHour, crimeSection, plannedInputs, readCrimeReadings } from "../lib/economy-crime.mjs";
import { CREW_ROB_CONF, CREW_TILL_PREFAB, crewTillGross, crewTillInput } from "../lib/economy-crime-till.mjs";
import { main as economyMain } from "../commands/economy.mjs";
import { scratchDir } from "../lib/scratch.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };

// 1. The arithmetic: $1,000 gross, no fail share, 35% wash, $100 inputs is $550 clean; a 10% fail share first.
expect(cleanPerHour({ gross: 1000, failShare: 0, cost: 100 }, 35) === 550, `$1,000 gross after a 35% wash less $100 is $550 (got ${cleanPerHour({ gross: 1000, failShare: 0, cost: 100 }, 35)})`);
expect(cleanPerHour({ gross: 1000, failShare: 0.1, cost: 100 }, 35) === 485, `a 10% fail share first gives $485 (got ${cleanPerHour({ gross: 1000, failShare: 0.1, cost: 100 }, 35)})`);

// 2. Every plan line is in the table with its band, and the civilian rung it sits above.
const ids = CRIME_LINES.map((l) => l.id).join(",");
expect(ids === "moonshine,chop-shop,run,till,crew-till,crew,gang", `seven crime lines in plan order (got ${ids})`);
expect(CRIME_LINES.find((l) => l.id === "moonshine")?.band.join("-") === "500-650", "moonshine band is $500 to $650");
expect(CRIME_LINES.find((l) => l.id === "crew")?.rung === "master", "the crew evening sits on the master rung");

// 3. A fixture where every line is in band: no flag, every line says in band.
const inBand = {
  moonshine: { gross: 960, failShare: 0.05, cost: 60 }, // 912 x 0.65 - 60 = 533
  "chop-shop": { gross: 1300, failShare: 0.1, cost: 150 }, // 610
  run: { gross: 1900, failShare: 0.15, cost: 250 }, // 800
  till: { gross: 1900, failShare: 0.2, cost: 200 }, // 788
  "crew-till": { gross: 2400, failShare: 0.3, cost: 150 }, // 942
  crew: { gross: 3000, failShare: 0.25, cost: 400 }, // 1062
  gang: { gross: 2800, failShare: 0.3, cost: 300 }, // 974
};
const ok = crimeSection({ cutPct: 35, inputs: inBand });
expect(ok.rows.length === 7, `seven rows (got ${ok.rows.length})`);
expect(ok.rows.every((r) => r.inBand), `every fixture line is inside its band (got ${ok.rows.filter((r) => !r.inBand).map((r) => r.id).join(",")})`);
expect(ok.rows.find((r) => r.id === "moonshine")?.clean === 533, `moonshine reads $533 (got ${ok.rows.find((r) => r.id === "moonshine")?.clean})`);
expect(ok.flags.length === 0, `no flag when every line clears its rung (got ${ok.flags.map((f) => f.id).join(",")})`);
expect(ok.lines.some((l) => l.includes("CRIME Moonshine") && l.includes("$533/h")), "the moonshine line prints $533/h");

// 4. A fixture that drops the chop shop under the mid rung ($480): $440 clean is flagged, nothing else is.
const drop = { ...inBand, "chop-shop": { gross: 1000, failShare: 0.1, cost: 200 } }; // 900 x 0.65 - 200 = 385
const d = crimeSection({ cutPct: 35, inputs: drop });
const chop = d.rows.find((r) => r.id === "chop-shop");
expect(chop && chop.clean < 480, `the fixture puts the chop shop under the mid rung (got ${chop?.clean})`);
expect(d.flags.length === 1 && d.flags[0].id === "crime-rung:chop-shop", `only the chop shop is flagged (got ${d.flags.map((f) => f.id).join(",") || "none"})`);
expect(d.lines.some((l) => l.includes("Chop shop") && l.includes("UNDER ITS RUNG")), "the chop shop line says it is under its rung");

// 5. A line with no input is printed as missing, not invented, and is not a flag.
const missing = crimeSection({ cutPct: 35, inputs: { moonshine: inBand.moonshine } });
expect(missing.rows.find((r) => r.id === "crew")?.clean === null, "a line with no input has no clean value");
expect(missing.flags.length === 0, "a missing input is not a rung flag");

// 6. The real configs: the wash cut is 35 and the moonshine buyer price is $80; the planned inputs land every line in band.
const real = readCrimeReadings(root);
expect(real.cutPct === 35, `the pack wash cut reads 35 (got ${real.cutPct})`);
expect(real.moonshinePrice === 80, `the pack moonshine buyer price reads $80 (got ${real.moonshinePrice})`);
const planned = crimeSection({ cutPct: real.cutPct, inputs: plannedInputs(real) });
expect(planned.rows.every((r) => r.inBand), `the planned run puts every line in band (got ${planned.rows.filter((r) => !r.inBand).map((r) => `${r.id}=${r.clean}`).join(",")})`);
expect(planned.flags.length === 0, `the planned run flags nothing (got ${planned.flags.map((f) => f.id).join(",")})`);

// 7. The crew till (CN-6, #5224): the take cap split by the crew, one job per station per cooldown across two stations.
//    A fixture pack conf: cap 1800, crew 2, cooldown 2700 s (45 min) -> $900 a head a job, 2.667 jobs an hour, $2,400 gross a head.
const writePack = (rootDir, cap, crew, cooldown) => {
  mkdirSync(dirname(join(rootDir, CREW_ROB_CONF)), { recursive: true });
  mkdirSync(dirname(join(rootDir, CREW_TILL_PREFAB)), { recursive: true });
  writeFileSync(join(rootDir, CREW_ROB_CONF), `LF_CrewRobConfig {\n m_iMinCrew ${crew}\n m_iTakePerSecond 6\n m_iTakeCap ${cap}\n}\n`);
  writeFileSync(join(rootDir, CREW_TILL_PREFAB), `GenericEntity : "{95FAE941AD7E2D3C}Prefabs/Props/Commercial/LF_CrewTill.et" {\n components {\n  ActionsManagerComponent "{C8DC7A0E9734D885}" {\n   additionalActions {\n    LF_RobAction "{077BE117A4E6B3F2}" {\n     m_fCooldown ${cooldown}\n     m_iMinPoliceOnDuty 0\n    }\n   }\n  }\n }\n}\n`);
};
const fixtureRow = (cap, crew = 2, cooldown = 2700) => {
  const dir = scratchDir("lf-economy-crime-till-");
  writePack(dir, cap, crew, cooldown);
  const readings = readCrimeReadings(dir);
  const section = crimeSection({ cutPct: 35, inputs: plannedInputs({ ...readings, cutPct: 35 }) });
  return { readings, section, row: section.rows.find((r) => r.id === "crew-till") };
};
expect(crewTillGross({ takeCap: 1800, minCrew: 2, cooldownSeconds: 2700 }) === 2400, "cap 1800 split by 2, 2.667 jobs an hour, is $2,400 gross a head");
expect(crewTillInput({}) === null, "no pack reading gives no input");
const base = fixtureRow(1800);
expect(base.readings.takeCap === 1800 && base.readings.minCrew === 2 && base.readings.cooldownSeconds === 2700, `the fixture reads cap 1800, crew 2, cooldown 2700 (got ${JSON.stringify(base.readings)})`);
expect(base.row?.clean === 942, `the fixture's crew till reads $942 a head an hour (got ${base.row?.clean})`);
expect(base.row?.inBand && !base.section.flags.some((f) => f.id === "crime-band:crew-till"), "$942 is inside the $800 to $1,100 band, no flag");
expect(base.section.lines.some((l) => l.includes("Fuel crew till (rung 1b)") && l.includes("$942/h")), "the crew till prints as its own line, Fuel crew till (rung 1b)");
const low = fixtureRow(1400); // 700 x 2.667 = 1867 x 0.7 x 0.65 - 150 = 699
expect(low.row?.clean < 800 && !low.row.inBand, `a cap of 1400 lands under $800 (got ${low.row?.clean})`);
expect(low.section.flags.some((f) => f.id === "crime-band:crew-till"), "a cap under the band is flagged crime-band:crew-till");
const high = fixtureRow(2400); // 1200 x 2.667 = 3200 x 0.455 - 150 = 1306
expect(high.row?.clean > 1100 && !high.row.inBand, `a cap of 2400 lands over $1,100 (got ${high.row?.clean})`);
expect(high.section.flags.some((f) => f.id === "crime-band:crew-till"), "a cap over the band is flagged crime-band:crew-till");
expect(crimeSection({ cutPct: 35, inputs: plannedInputs({ cutPct: 35 }) }).rows.find((r) => r.id === "crew-till")?.clean === null, "a pack with no crew conf prints NO INPUT, not an invented figure");

// 8. The real pack: cap 1800, crew 2, cooldown 2700 s, which is $942 a head an hour, in band.
expect(real.takeCap === 1800 && real.minCrew === 2 && real.cooldownSeconds === 2700, `the real pack reads cap 1800, crew 2, cooldown 2700 (got ${real.takeCap}, ${real.minCrew}, ${real.cooldownSeconds})`);
expect(planned.rows.find((r) => r.id === "crew-till")?.clean === 942, `the real pack's crew till reads $942 (got ${planned.rows.find((r) => r.id === "crew-till")?.clean})`);

// 9. The command prints the crime table (it did not until now) and carries it in --json with its flags.
const runEconomy = async (args) => {
  const out = [], log = console.log;
  console.log = (...a) => out.push(a.join(" "));
  try { await economyMain(args); } finally { console.log = log; }
  return out.join("\n");
};
const text = await runEconomy([]);
expect(/^crime \(expected clean/m.test(text), "tools\\cli economy prints the crime header");
expect(/CRIME Fuel crew till \(rung 1b\):\s+\$942\/h/.test(text), "tools\\cli economy prints the Fuel crew till (rung 1b) line");
expect(CRIME_LINES.every((l) => text.includes(`CRIME ${l.label}:`)), "tools\\cli economy prints every crime line");
const json = JSON.parse(await runEconomy(["--json"]));
expect(json.crime?.rows?.length === CRIME_LINES.length && json.crime.rows.find((r) => r.id === "crew-till")?.clean === 942, "--json carries the crime rows");
expect(Array.isArray(json.crime?.flags) && json.crime.flags.every((f) => json.flags.some((g) => g.id === f.id)), "the crime flags join the report flags");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-crime-selftest: OK");
