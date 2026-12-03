// Proves the crime section of `tools\cli economy` (X-2, #4715; docs/roadmap/next-release-0.3.0.md "The economy table",
// crime). Each crime line's expected clean $/h (gross after the pack's wash cut, less fail share and inputs) must sit in
// its band from the plan, and a line under the civilian rung it sits above is flagged. Fixtures are fed by hand; the
// pack's wash cut (35) and moonshine buyer price (80) are read from the real configs.
// inputs: tools/lib/economy-crime.mjs, tools/lib/economy-crime-reserve.mjs, tools/lib/economy-crime-bank.mjs, tools/lib/economy-crime-store.mjs, tools/lib/economy-perks.mjs (RUNGS),
//         addons/LF_Everon1989/Prefabs/Props/Commercial/*.et, addons/LF_Everon1989/Prefabs/Buildings/Supermarket/*.et,
//         addons/LifeFramework/Prefabs/Props/Commercial/*.et, addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer,
//         addons/LifeFramework/Configs/Crime/LF_SafeTypes.conf, addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf,
//         addons/LF_Everon1989/Configs/Crime/LF_HeistBank_Everon1989.conf,
//         addons/LF_Everon1989/Configs/Crime/LF_Launder_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_BuyerPrices_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/*.conf, addons/LifeFramework/Configs/Crime/*.conf, addons/LF_Everon1989/Configs/Market/*.conf
// red-proof (SC-12, section 10): on the unchanged lib the run failed at the import ("does not provide an export named
// 'northBoatSection'"); with the section, the 60% north row fixture is the red case and the real pack flags nothing.
// red-proof: written first, before tools/lib/economy-crime.mjs existed; the run failed at the import with
// "Cannot find module .../economy-crime.mjs", so no expectation below could pass. Section 9 (the command prints the table)
// was added on the unwired command: it failed "tools\cli economy prints the crime header", "...the Fuel crew till (rung 1b)
// line", "...every crime line" and "--json carries the crime rows"; with the wiring it prints "economy-crime-selftest: OK".
// Sections 8b and 8c (the bank vault, #5336) ran against the pack before its bank_room row: FAIL "the planned run puts every
// line in band (got bank=-197)", "the planned run flags nothing (got crime-band:bank,crime-rung:bank,crime-ladder:bank)", "the real pack's bank_room
// is one $15,000 bag (got 1 x 500)", "the real vault row holds the heist's 2 police and 10800 s", "the real bank reads
// $1,334, over the crew till (got -197)", "the real pack raises no bank gate flag (got crime-bank-gates:police,
// crime-bank-gates:cooldown)" and "...prints the bank vault line at $1,334"; green with the row. (The police gate was
// later dropped from the vault after review: the staff door holds it.)
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { CRIME_LINES, cleanPerHour, crimeSection, northBoatSection, plannedInputs, readCrimeReadings } from "../lib/economy-crime.mjs";
import { CREW_ROB_CONF, CREW_TILL_PREFAB, crewTillGross, crewTillInput } from "../lib/economy-crime-till.mjs";
import { bankFailShare, bankGateFlags, bankGross, bankInput, layeredBankRow } from "../lib/economy-crime-bank.mjs";
import { parseTill, storeLine, storeTillInput } from "../lib/economy-crime-store.mjs";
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
expect(ids === "moonshine,chop-shop,run,till,crew-till,bank,tobacco,reserve,crew,gang", `ten crime lines in plan order (got ${ids})`);
expect(CRIME_LINES.find((l) => l.id === "moonshine")?.band.join("-") === "500-650", "moonshine band is $500 to $650");
expect(CRIME_LINES.find((l) => l.id === "crew")?.rung === "master", "the crew evening sits on the master rung");

// 3. A fixture where every line is in band: no flag, every line says in band.
const inBand = {
  moonshine: { gross: 960, failShare: 0.05, cost: 60 }, // 912 x 0.65 - 60 = 533
  "chop-shop": { gross: 1300, failShare: 0.1, cost: 150 }, // 610
  run: { gross: 1900, failShare: 0.15, cost: 250 }, // 800
  till: { gross: 1900, failShare: 0.2, cost: 200 }, // 788
  "crew-till": { gross: 2400, failShare: 0.3, cost: 150 }, // 942
  bank: { gross: 3750, failShare: 0.35, cost: 250 }, // 3750 x 0.65 x 0.65 - 250 = 1334
  tobacco: { gross: 1405, failShare: 0.15, cost: 120 }, // 1405 x 0.85 x 0.65 - 120 = 656
  reserve: { gross: 10000, failShare: 0.45, cost: 625 }, // 10000 x 0.55 x 0.65 - 625 = 2950 (RV-11, #5707)
  crew: { gross: 3000, failShare: 0.25, cost: 400 }, // 1062
  gang: { gross: 2800, failShare: 0.3, cost: 300 }, // 974
};
const ok = crimeSection({ cutPct: 35, inputs: inBand });
expect(ok.rows.length === 10, `ten rows (got ${ok.rows.length})`);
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

// 8b. The bank vault (#5336): one placed bag's haul split by a crew of 4 over the job hour, a lost-run share that grows
//     with the police the job needs, and the vault row's gates held to the heist's. Fixtures: the layered row reader, the
//     band, the ladder over the crew till and the gate flags.
const core = `LF_SafeTypeConfig {\n m_aTypes {\n  LF_SafeTypeRow "{A}" {\n   m_sId "bank_room"\n   m_sAlarmKind "bank"\n  }\n }\n}\n`;
const packRow = (fields) => `LF_SafeTypeConfig {\n m_aTypes {\n  LF_SafeTypeRow "{B}" {\n   m_sId "store_box"\n   m_iCashPerBag 120\n  }\n  LF_SafeTypeRow "{C}" {\n   m_sId "bank_room"\n${fields}  }\n }\n}\n`;
const coreOnly = layeredBankRow(core, "");
expect(coreOnly?.bagCount === 1 && coreOnly.cashPerBag === 500 && coreOnly.cooldownSeconds === 60 && coreOnly.minPolice === 0, `a core bank_room row with no pack row loads the row defaults: 1 bag, $500, 60 s, 0 police (got ${JSON.stringify(coreOnly)})`);
const patched = layeredBankRow(core, packRow("   m_iCashPerBag 9000\n"));
expect(patched?.cashPerBag === 9000 && patched.bagCount === 1 && patched.cooldownSeconds === 60, `a pack row patches only the fields it sets (got ${JSON.stringify(patched)})`);
expect(layeredBankRow(core, packRow(""))?.cashPerBag === 500, "the store_box row's cash is never read as the bank's");
expect(bankFailShare(2) === 0.35 && bankFailShare(0) === 0.25, `two officers on duty lose 35% of bank jobs, none 25% (got ${bankFailShare(2)}, ${bankFailShare(0)})`);
expect(bankGross({ cashPerBag: 15000 }) === 3750 && bankGross({ cashPerBag: 15000, crew: 3 }) === 5000, "a $15,000 bag is $3,750 a head for 4, $5,000 for 3");
const bankRow = (r) => {
  const section = crimeSection({ cutPct: 35, inputs: { ...inBand, bank: bankInput(r) } });
  return { section, row: section.rows.find((x) => x.id === "bank") };
};
const gates = { bankBagCount: 1, bankVaultPolice: 0, bankVaultCooldown: 10800, bankHeistPolice: 2, bankHeistCooldown: 10800, bankHeistCrew: 3 };
const oldBank = bankRow({ ...gates, bankCashPerBag: 500 });
expect(oldBank.row?.clean < 0, `the old $500 bag loses money a head (got ${oldBank.row?.clean})`);
expect(oldBank.section.flags.some((f) => f.id === "crime-band:bank") && oldBank.section.flags.some((f) => f.id === "crime-ladder:bank"), `the old $500 bag is flagged out of band and under the crew till (got ${oldBank.section.flags.map((f) => f.id).join(",")})`);
const newBank = bankRow({ ...gates, bankCashPerBag: 15000 });
expect(newBank.row?.clean === 1334 && newBank.row.inBand, `a $15,000 bag clears $1,334 a head of 4, in band (got ${newBank.row?.clean})`);
expect(newBank.section.flags.length === 0, `a $15,000 bag flags nothing (got ${newBank.section.flags.map((f) => f.id).join(",")})`);
const nearTill = bankRow({ ...gates, bankCashPerBag: 11000 }); // 2750 x 0.4225 - 250 = 912, under the crew till's 942
expect(nearTill.section.flags.some((f) => f.id === "crime-ladder:bank") && nearTill.section.flags.some((f) => f.id === "crime-band:bank"), `a bag that drifts back under the crew till is flagged (got ${nearTill.section.flags.map((f) => f.id).join(",")})`);
const tooRich = bankRow({ ...gates, bankCashPerBag: 30000 }); // 7500 x 0.4225 - 250 = 2919
expect(tooRich.section.flags.some((f) => f.id === "crime-band:bank"), `a bag over the band top is flagged (got ${tooRich.row?.clean})`);
expect(bankGateFlags({ ...gates, bankCashPerBag: 15000 }).length === 0, "a vault that refills with the heist's cooldown flags nothing (police stay on the staff door)");
const loose = bankGateFlags({ ...gates, bankCashPerBag: 15000, bankBagCount: 4, bankVaultCooldown: 60 }).map((f) => f.id).join(",");
expect(loose === "crime-bank-bags,crime-bank-gates:cooldown", `four bags and a 60 s refill are each flagged (got ${loose})`);
expect(bankInput({}) === null, "no bank row gives no input");
const noCrew = bankGateFlags({ ...gates, bankCashPerBag: 15000, bankHeistCrew: null }).map((f) => f.id).join(",");
expect(noCrew === "crime-bank-gates:crew", `a bank heist with no crew minimum is flagged (#5504; got ${noCrew})`);
const pair = bankGateFlags({ ...gates, bankCashPerBag: 15000, bankHeistCrew: 2 }).map((f) => f.id).join(",");
expect(pair === "crime-bank-gates:crew", `a crew minimum of 2 is flagged (got ${pair})`);

// 8c. The real pack: one $15,000 bag that refills after the heist's 3 h; the heist's staff door needs 2 police; $1,334 a
//     head of 4, over the crew till.
expect(real.bankBagCount === 1 && real.bankCashPerBag === 15000, `the real pack's bank_room is one $15,000 bag (got ${real.bankBagCount} x ${real.bankCashPerBag})`);
expect(real.bankHeistCrew === 3, `the real bank heist needs a crew of 3 (#5504; got ${real.bankHeistCrew})`);
expect(real.bankVaultCooldown === 10800 && real.bankHeistPolice === 2 && real.bankHeistCooldown === 10800, `the real vault refills after the heist's 10800 s and the heist needs 2 police (got ${JSON.stringify(real)})`);
const realBank = planned.rows.find((r) => r.id === "bank");
expect(realBank?.clean === 1334 && realBank.clean > planned.rows.find((r) => r.id === "crew-till").clean, `the real bank reads $1,334, over the crew till (got ${realBank?.clean})`);
expect(bankGateFlags(real).length === 0, `the real pack raises no bank gate flag (got ${bankGateFlags(real).map((f) => f.id).join(",")})`);

// 8d. The till and store safe line reads the pack (#5211): a till's take is the middle of its payout range, a solo robber
//     makes 4 stops an hour, and a stop at a store with a safe cracks it while the safe's cooldown allows.
expect(parseTill("LF_RobAction {\n m_iMoneyAmount 150\n m_iMinPayout 120\n m_iMaxPayout 180\n m_fCooldown 600\n}")?.take === 150, "a $120 to $180 till takes $150 on average");
expect(parseTill("LF_RobAction {\n m_iMoneyAmount 120\n m_fCooldown 600\n}")?.take === 120 && parseTill("no action") === null, "a fixed till takes its amount; a prefab with no rob action is no till");
const storeFixture = { tills: [{ name: "a", take: 120, cooldownSeconds: 600, count: 4 }, { name: "b", take: 180, cooldownSeconds: 600, count: 1 }], storeBox: { cashPerBag: 500, bagCount: 1, cooldownSeconds: 2700 }, storeCount: 2 };
const store = storeLine(storeFixture);
expect(store?.gross === 1861 && store.meanTake === 132 && store.tillRobs === 4, `4 stops at a $132 mean till plus 2.67 safes at $500 is $1,861 gross (got ${JSON.stringify(store)})`);
const poor = storeLine({ ...storeFixture, storeBox: { ...storeFixture.storeBox, cashPerBag: 120 } });
expect(poor?.gross === 848 && cleanPerHour(storeTillInput({ ...storeFixture, storeBox: { ...storeFixture.storeBox, cashPerBag: 120 } }), 35) === 241, `the old $120 bag gave $848 gross, $241 clean (got ${poor?.gross})`);
expect(storeLine({ ...storeFixture, tills: [] }) === null, "no placed till, no line");
const realTill = planned.rows.find((r) => r.id === "till");
// Island polish adds and moves shop tills (2026-12-03: the Montignac pub's LF_CafeTill took 5 to 6 and $768 to $764 and turned main red), so the
// real pack is held to the band and to reading its tills, never to an exact till count or dollar figure.
expect(realTill?.clean > 0 && realTill.inBand && !realTill.assumed, `the real till and store safe line reads from the pack and sits in band (got ${realTill?.clean}, in band ${realTill?.inBand}, assumed ${realTill?.assumed})`);
expect(real.tills?.reduce((s, t) => s + t.count, 0) >= 5 && real.storeBox?.cashPerBag === 500, `the real pack places at least 5 shop tills and a $500 store safe bag (got ${JSON.stringify(real.tills)})`);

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
expect(/CRIME Bank vault \(rung 5, a head of 4\):\s+\$1334\/h, band \$1150 to \$2400, in band/.test(text), "tools\\cli economy prints the bank vault line at $1,334, in band");
expect(CRIME_LINES.every((l) => text.includes(`CRIME ${l.label}:`)), "tools\\cli economy prints every crime line");
const json = JSON.parse(await runEconomy(["--json"]));
expect(json.crime?.rows?.length === CRIME_LINES.length && json.crime.rows.find((r) => r.id === "crew-till")?.clean === 942, "--json carries the crime rows");
expect(Array.isArray(json.crime?.flags) && json.crime.flags.every((f) => json.flags.some((g) => g.id === f.id)), "the crime flags join the report flags");

// 10. The north boat row (SC-12, #5726; D19): 85% of the south's price, each cargo over the crime rung's entry floor. Red: a
//     north row at 60% of the south's, under $400/h, is flagged on both counts; the real pack flags nothing.
const northCargo = (price, clean) => [
  { id: "radios", buyer: "outpost:south:boat", price: 2000, cleanPerWindowHour: 650 },
  { id: "radios", buyer: "outpost:north:boat", price, cleanPerWindowHour: clean },
];
expect(northBoatSection(northCargo(1700, 553)).flags.length === 0, "a north row at 85% of the south's and $553/h flags nothing");
const lowNorth = northBoatSection(northCargo(1200, 380)).flags.map((f) => f.id).join(",");
expect(lowNorth === "crime-boat-north:radios,crime-rung:boat-north:radios", `a north row at 60% and $380/h is flagged twice (got ${lowNorth})`);
expect(json.boatNorth?.rows?.length === 5 && !json.flags.some((f) => /boat-north/.test(f.id)), "the real pack's five north boat rows are on the crime rung");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-crime-selftest: OK");
