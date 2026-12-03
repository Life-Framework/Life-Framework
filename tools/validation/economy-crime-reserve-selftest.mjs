// Proves the reserve depot lines of `tools\cli economy` (RV-11, #5707; D14): the $/h row in the crime table and the per head
// after laundering, held above the bank bag's per head ($15,000 for three). Builds a fixture pack at D14's numbers, then a
// red case whose boxes pay a head less than the bank bag (flagged `crime-reserve:bank`), a missing job file (no figure,
// `crime-reserve:missing`), and the real pack (no reserve flag).
// inputs: tools/lib/economy-crime-reserve.mjs, tools/lib/economy-crime.mjs, tools/lib/economy-crime-bank.mjs, tools/lib/economy-crime-turf.mjs,
//         addons/LF_Everon1989/Configs/Crime/LF_ReserveJob_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_ReserveRota_Everon1989.conf,
//         addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_Launder_Everon1989.conf,
//         tools/validation/economy-crime-reserve-selftest.mjs, addons/LF_Everon1989/Configs/Crime/*.conf, addons/LifeFramework/Configs/Crime/*.conf, addons/LF_Everon1989/Configs/Market/*.conf, addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer
// red-proof: with tools/lib/economy-crime.mjs put back to main (no reserve wiring) the run printed "FAIL the crime table
// has a reserve row", "FAIL one run a head ... (got undefined)", "FAIL the reserve row is in its band" and more; with the
// wiring it prints OK.
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { crimeReport, LAUNDER_CONF } from "../lib/economy-crime.mjs";
import { SAFE_TYPES_CONF } from "../lib/economy-crime-bank.mjs";
import { RESERVE_JOB_CONF, RESERVE_ROTA_CONF } from "../lib/economy-crime-reserve.mjs";
import { STREET_TAX_SCRIPT } from "../lib/economy-crime-turf.mjs";
import { scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const expect = (ok, msg) => {
  if (!ok) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};

function fixture({ boxCash = 10000, drop = null } = {}) {
  const root = scratchDir("lf-economy-reserve-");
  const files = {
    [LAUNDER_CONF]: "LF_LaunderConfig {\n m_iCutPct 35\n}\n",
    [SAFE_TYPES_CONF]: `LF_SafeTypesConfig {\n m_aRows {\n  LF_SafeTypeRow "{1}" {\n   m_sId "bank_room"\n   m_iBagCount 1\n   m_iCashPerBag 15000\n   m_fCooldownSeconds 10800\n  }\n }\n}\n`,
    [RESERVE_JOB_CONF]: `LF_ReserveJobConfig {\n m_iMinCrew 4\n m_iMinPoliceWeight 3\n m_iBoxCount 4\n m_iBoxCash ${boxCash}\n m_iAlarmWindowSeconds 600\n}\n`,
    [RESERVE_ROTA_CONF]: `LF_ReserveRotaConfig {\n m_sOutpostId "north"\n m_iPrice 1500\n m_iMinTier 3\n m_iValidDays 7\n}\n`,
    [STREET_TAX_SCRIPT]: "class LF_StreetTax\n{\n\tstatic const int STREET_TAX_PCT = 10;\n\tstatic const int DAILY_CAP = 1500;\n}\n",
  };
  if (drop) delete files[drop];
  for (const [rel, text] of Object.entries(files)) {
    const path = join(root, rel);
    mkdirSync(dirname(path), { recursive: true });
    writeFileSync(path, text);
  }
  return root;
}

// 1. D14's numbers: $10,000 a head before the wash, $6,500 after; the bank bag is $5,000 for three, $3,250 after.
const good = crimeReport(fixture());
const row = good.rows.find((r) => r.id === "reserve");
expect(row, "the crime table has a reserve row");
expect(row?.clean === 2950, `one run a head: 10000 x 0.55 x 0.65 - (375 rota + 250 gear) = $2,950/h (got ${row?.clean})`);
expect(row?.inBand === true, "the reserve row is in its band");
expect(row?.assumed === false, "the reserve row is read from the pack, not assumed");
expect(good.reserve?.perHead === 6500, `a head takes $6,500 after the 35% wash (got ${good.reserve?.perHead})`);
expect(good.reserve?.bankPerHead === 3250, `the bank bag is $3,250 a head for three after the wash (got ${good.reserve?.bankPerHead})`);
expect(good.lines.some((l) => l.includes("CRIME Reserve depot (per head after laundering)") && l.includes("$6,500 a head") && l.includes("above the bank bag")), "the per head line prints");
expect(!good.flags.some((f) => f.kind === "crime-reserve" || f.id.endsWith(":reserve")), `no reserve flag at D14 (got ${good.flags.map((f) => f.id).join(",")})`);
expect(good.lines.some((l) => l.includes("CRIME Street tax") && l.includes("under the reserve ($2,950")), "the street tax cap sits under one reserve run");

// 2. Red: boxes of $1,000 pay a head $650 after the wash, under the bank bag's $3,250.
const low = crimeReport(fixture({ boxCash: 1000 }));
expect(low.reserve?.belowBank === true, "a $1,000 box is under the bank bag a head");
expect(low.flags.some((f) => f.id === "crime-reserve:bank"), "crime-reserve:bank flag");
expect(low.flags.some((f) => f.id === "crime-ladder:reserve"), "crime-ladder:reserve flag (the $/h row at or under the bank's)");

// 3. A missing job file prints no figure and flags it.
const missing = crimeReport(fixture({ drop: RESERVE_JOB_CONF }));
expect(missing.reserve === null, "no per head row without the job file");
expect(missing.rows.find((r) => r.id === "reserve")?.clean === null, "no $/h figure without the job file");
expect(missing.flags.some((f) => f.id === "crime-reserve:missing"), "crime-reserve:missing flag");

// 4. The real pack: no reserve flag.
const repo = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const real = crimeReport(repo);
expect(real.reserve && !real.reserve.belowBank, "the pack's reserve pays a head above the bank bag");
expect(!real.flags.some((f) => f.kind === "crime-reserve" || f.id.endsWith(":reserve")), `the pack raises no reserve flag (got ${real.flags.map((f) => f.id).join(",")})`);

if (failed) {
  console.log(`economy-crime-reserve-selftest: ${failed} failed`);
  process.exit(1);
}
console.log("economy-crime-reserve-selftest: OK");
