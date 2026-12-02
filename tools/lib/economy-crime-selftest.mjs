// Selftest for the tobacco line of the crime table (SO-14, #5284). Builds a fixture pack with the tobacco rows, then checks
// the line's $/h, its band and rung flags, and that a missing row leaves the line out.
// The street tax row (TU-17, #5694): the cap per held pole per day, flagged over an evening of the chains or one reserve run.
// red-proof (TU-17): with economy-crime.mjs unwired the run failed "AssertionError: no street tax row"; green once wired.
// red-proof: before economy-crime-tobacco.mjs was wired into economy-crime.mjs there was no `tobacco` row, so every check
// below failed ("no tobacco row").
import assert from "node:assert/strict";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { crimeReport, LAUNDER_CONF } from "./economy-crime.mjs";
import {
  TOBACCO_BUYER_CONFS, TOBACCO_CHAIN_CONF, TOBACCO_CROP_CONF, TOBACCO_STOCK_CONF, cartonsPerPlant, readTobaccoReadings, sellBestFirst,
} from "./economy-crime-tobacco.mjs";
import { STREET_TAX_SCRIPT, turfSection } from "./economy-crime-turf.mjs";
import { scratchDir } from "./scratch.mjs";

const CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
const buyerRow = (buyer, cap, hours, price) =>
  `  LF_BuyerDemandRow "{AA}" {\n   m_sOp "add"\n   m_sBuyer "${buyer}"\n   m_sGood "${CARTON}"\n   m_iCap ${cap}\n   m_iPeriodHours ${hours}\n   m_iPrice ${price}\n  }\n`;
const buyerFile = (rows) => `LF_BuyerDemandConfig {\n m_aRows {\n${rows}\n }\n}\n`;

/** A fixture pack at the plan's numbers; `cartonPrice` replaces the south and north outpost prices, `drop` removes a file. */
function fixture({ southPrice = 190, northPrice = 175, barPrices = [150, 155, 150], drop = null, taxCap = 1500 } = {}) {
  const root = scratchDir("lf-economy-crime-");
  const files = {
    [LAUNDER_CONF]: "LF_LaunderConfig {\n m_iCutPct 35\n}\n",
    [TOBACCO_CROP_CONF]: ` LF_CropRow "{1}" {\n   m_sCropId "wheat"\n   m_iYield 9\n  }\n  LF_CropRow "{2}" {\n   m_sCropId "tobacco_leaf"\n   m_iYield 4\n   m_bLegal 0\n  }\n`,
    [TOBACCO_STOCK_CONF]: `   LF_OutpostStockItem "{3}" {\n     m_sId "leaf_seeds"\n     m_iPrice 15\n    }\n`,
    [TOBACCO_CHAIN_CONF]: ` m_aSteps {\n  LF_ChainStepDef "{4}" {\n   m_sStepId "dry"\n   m_iInputAmount 8\n   m_iOutputAmount 8\n  }\n  LF_ChainStepDef "{5}" {\n   m_sStepId "press"\n   m_iInputAmount 4\n   m_iOutputAmount 1\n  }\n }\n`,
    [TOBACCO_BUYER_CONFS[0]]: buyerFile(buyerRow("outpost:south", 6, 24, southPrice) + buyerRow("outpost:north", 6, 24, northPrice)),
    [STREET_TAX_SCRIPT]: `class LF_StreetTax
{
	static const int STREET_TAX_PCT = 10;
	static const int DAILY_CAP = ${taxCap};
}
`,
    [TOBACCO_BUYER_CONFS[1]]: buyerFile(buyerRow("bar_chotain", 4, 24, barPrices[0]) + buyerRow("bar_levie", 4, 24, barPrices[1]) + buyerRow("bar_saint_philippe", 4, 24, barPrices[2])),
  };
  if (drop) delete files[drop];
  for (const [rel, text] of Object.entries(files)) {
    const path = join(root, rel);
    mkdirSync(dirname(path), { recursive: true });
    writeFileSync(path, text);
  }
  return root;
}

const tobacco = (report) => {
  const row = report.rows.find((r) => r.id === "tobacco");
  assert.ok(row, "no tobacco row");
  return row;
};

// The readings come from the pack rows.
const readings = readTobaccoReadings(fixture());
assert.equal(readings.tobaccoYield, 4);
assert.equal(readings.tobaccoSeedPrice, 15);
assert.deepEqual(readings.tobaccoRack, { inAmount: 8, outAmount: 8 });
assert.deepEqual(readings.tobaccoPress, { inAmount: 4, outAmount: 1 });
assert.equal(readings.cartonBuyers.length, 5);
assert.equal(cartonsPerPlant(readings), 1, "4 leaves, rack 1:1, press 4:1 is one carton a plant");

// Best price first, capped: 16 cartons fill south (6 x 190) and north (6 x 175), then 4 at the best bar.
assert.deepEqual(sellBestFirst(readings.cartonBuyers, 16), { gross: 6 * 190 + 6 * 175 + 4 * 155, sold: 16 });

// Green at the plan's numbers: in band, over the mid rung floor, no flag.
const good = crimeReport(fixture());
const row = tobacco(good);
assert.equal(row.clean, 656, "16 cartons a 2 h run: gross 1405/h, 15% lost, 35% wash, seeds $120/h");
assert.equal(row.inBand, true);
assert.equal(row.underRung, false);
assert.equal(row.assumed, false, "tobacco is read from the pack, not assumed");
assert.ok(!good.flags.some((f) => f.id.endsWith(":tobacco")), `unexpected flag: ${JSON.stringify(good.flags)}`);
assert.ok(good.lines.some((l) => l.includes("CRIME Untaxed tobacco") && l.includes("seed $15") && l.includes("press 4:1")), "line prints its pack inputs");

// Flagged when the carton price is cut to $40 at both outposts and the bars.
const cut = crimeReport(fixture({ southPrice: 40, northPrice: 40, barPrices: [40, 40, 40] }));
const flagged = tobacco(cut);
assert.equal(flagged.underRung, true);
assert.equal(flagged.inBand, false);
assert.ok(cut.flags.some((f) => f.id === "crime-rung:tobacco"), "crime-rung:tobacco flag");
assert.ok(cut.flags.some((f) => f.id === "crime-band:tobacco"), "crime-band:tobacco flag");

// A missing chain file prints no figure: no input, no flag.
const missing = crimeReport(fixture({ drop: TOBACCO_CHAIN_CONF }));
assert.equal(tobacco(missing).clean, null);
assert.ok(!missing.flags.some((f) => f.id.endsWith(":tobacco")));

// The street tax row (TU-17): $1,500 a held pole a day at 10%, under one evening of tobacco (the only chain priced here:
// $656/h x 3 h = $1,968), no reserve line yet, no flag.
assert.ok(good.turf, "no street tax row");
assert.equal(good.turf.cap, 1500);
assert.equal(good.turf.pct, 10);
assert.equal(good.turf.fill, 15000, "a village selling $15,000 a day fills the cap");
assert.equal(good.turf.chainCeiling, 656 * 3);
assert.equal(good.turf.overChains, false);
assert.ok(!good.flags.some((f) => f.kind === "crime-turf"), `unexpected turf flag: ${JSON.stringify(good.flags)}`);
assert.ok(good.lines.some((l) => l.includes("CRIME Street tax (per held pole per day)") && l.includes("$1,500/day") && l.includes("no reserve line yet")), "street tax line prints");

// Red: a cap above the rung ($2,000 over the $1,968 tobacco evening) is flagged.
const over = crimeReport(fixture({ taxCap: 2000 }));
assert.equal(over.turf.overChains, true);
assert.ok(over.flags.some((f) => f.id === "crime-turf:chains"), "crime-turf:chains flag");

// Red: over one reserve run once RV-11 adds the line.
const reserve = turfSection({ streetTaxPct: 10, streetTaxCap: 1500 }, [{ id: "reserve", label: "Reserve", clean: 1400 }]);
assert.ok(reserve.flags.some((f) => f.id === "crime-turf:reserve"), "crime-turf:reserve flag");
assert.ok(reserve.lines[0].includes("OVER the reserve"));

// A missing script prints no figure and flags it.
const noTax = crimeReport(fixture({ drop: STREET_TAX_SCRIPT }));
assert.equal(noTax.turf, null);
assert.ok(noTax.flags.some((f) => f.id === "crime-turf:missing"), "crime-turf:missing flag");

console.log("economy-crime-selftest ok");
