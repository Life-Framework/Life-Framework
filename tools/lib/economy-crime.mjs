// The crime lines of `tools\cli economy` (X-2, #4715; docs/roadmap/next-release-0.3.0.md "The economy table", crime).
// Each line's expected clean $/h is its gross after the pack's wash cut, less the share of runs lost and the inputs:
//   clean = gross x (1 - failShare) x (1 - cutPct / 100) - cost
// A line must sit inside its plan band, and at or above the floor of the civilian rung it sits above (RUNGS in
// economy-perks.mjs). A line under that floor is flagged `crime-rung:<id>`. A line with no input prints as missing.
//
// Pack-read: the wash cut (LF_Launder_Everon1989.conf, m_iCutPct) and the moonshine buyer price (LF_BuyerPrices_Everon1989.conf);
// the crew till (economy-crime-till.mjs), the bank vault (economy-crime-bank.mjs) and the till and store safe line
// (economy-crime-store.mjs, #5211) read their own pack rows; the street tax line (economy-crime-turf.mjs, #5694) reads
// LF_StreetTax.c and prints the cap per held pole per day under the chains and the reserve; the reserve depot line
// (economy-crime-reserve.mjs, #5707) reads LF_ReserveJob_Everon1989.conf and the rota and prints the per head after the
// wash over the bank bag's.
// Assumed, not yet in the pack: every other line's gross, cost and fail share (PLANNED_INPUTS). They print tagged "(assumed)"
// until a pack config carries them.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { RUNGS } from "./economy-perks.mjs";
import { crewTillInput, readCrewTillReadings } from "./economy-crime-till.mjs";
import { bankGateFlags, bankInput, readBankReadings } from "./economy-crime-bank.mjs";
import { readTobaccoReadings, tobaccoInput } from "./economy-crime-tobacco.mjs";
import { readStoreTillReadings, storeTillInput } from "./economy-crime-store.mjs";
import { readTurfReadings, turfSection } from "./economy-crime-turf.mjs";
import { readReserveReadings, reserveInput, reserveSection } from "./economy-crime-reserve.mjs";

export const LAUNDER_CONF = "addons/LF_Everon1989/Configs/Crime/LF_Launder_Everon1989.conf";
export const BUYER_CONF = "addons/LF_Everon1989/Configs/Crime/LF_BuyerPrices_Everon1989.conf";
export const MOONSHINE_PREFAB = "{5280F09CEB005042}";
/** Moonshine units a crew hour makes (assumed until the still's output is a config value). */
export const MOONSHINE_UNITS_PER_HOUR = 12;
/** The moonshine line's lost-run share and input cost an hour; the aged moonshine line (SC-12) reuses both. */
export const MOONSHINE_FAIL_SHARE = 0.05;
export const MOONSHINE_COST = 60;

/** The plan's crime table, one row each: its band ($/h, clean) and the civilian rung it sits above. */
export const CRIME_LINES = [
  { id: "moonshine", label: "Moonshine", tier: 1, band: [500, 650], rung: "entry" },
  { id: "chop-shop", label: "Chop shop (pays clean)", tier: 1, band: [600, 900], rung: "mid" },
  { id: "run", label: "Cigarette and vodka run", tier: 2, band: [750, 950], rung: "mid" },
  { id: "till", label: "Till and store safe", tier: "rungs 1, 2", band: [700, 1000], rung: "mid" },
  // CN-6 (#5224): the fuel crew till, above the high civilian rung, medics and police; flagged when it leaves its band.
  { id: "crew-till", label: "Fuel crew till (rung 1b)", tier: "rung 1b", band: [800, 1100], rung: "high", bandFlag: true },
  // #5336: the bank vault, the top crime rung. Its floor sits over the crew till's band top, so a bank share can never
  // fall back under a crew till share; flagged when it leaves its band or sits at or under the crew till line.
  { id: "bank", label: "Bank vault (rung 5, a head of 4)", tier: "rung 5", band: [1150, 2400], rung: "master", bandFlag: true, above: "crew-till" },
  // SO-14 (#5284): the untaxed-tobacco chain (seed, leaf, rack, press, carton), tier 2, above the mid civilian rung at hour 12 to 14.
  { id: "tobacco", label: "Untaxed tobacco (seed to carton)", tier: 2, band: [550, 850], rung: "mid", bandFlag: true },
  // RV-11 (#5707): the reserve depot, the top of the crime rung: one run per head over its hour, once a real day
  // server-wide. Its floor sits at the bank's band top; flagged when it leaves its band or sits at or under the bank line.
  { id: "reserve", label: "Reserve depot (a head of 4, one run a real day)", tier: "rung 6", band: [2400, 4000], rung: "master", bandFlag: true, above: "bank" },
  { id: "crew", label: "Cash van, pharmacy, bank, as a crew evening", tier: "rungs 3 to 5", band: [1000, 1500], rung: "master" },
  { id: "gang", label: "Gang member across a night", tier: "all", band: [900, 1500], rung: "high" },
];

/** Planning inputs for the lines the pack does not carry yet: gross before the wash, $/h; cost, $/h; failShare, 0 to 1. */
export const PLANNED_INPUTS = {
  "chop-shop": { gross: 1300, failShare: 0.1, cost: 150 },
  run: { gross: 1900, failShare: 0.15, cost: 250 },
  crew: { gross: 3000, failShare: 0.25, cost: 400 },
  gang: { gross: 2800, failShare: 0.3, cost: 300 },
};

const money = (n) => `$${n}`;

/** The expected clean $/h of one line after the wash, the lost runs and the inputs, rounded to the dollar. */
export function cleanPerHour(input, cutPct) {
  return Math.round(input.gross * (1 - input.failShare) * (1 - cutPct / 100) - input.cost);
}

/** The pack's wash cut and moonshine buyer price, read from the configs; null where a file or row is missing. */
export function readCrimeReadings(root) {
  const readText = (rel) => {
    const path = join(root, rel);
    return existsSync(path) ? readFileSync(path, "utf8") : "";
  };
  const cut = readText(LAUNDER_CONF).match(/m_iCutPct\s+(\d+)/);
  const escaped = MOONSHINE_PREFAB.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
  const price = readText(BUYER_CONF).match(new RegExp(`${escaped}[\\s\\S]*?m_iPrice\\s+(\\d+)`));
  return {
    cutPct: cut ? Number(cut[1]) : null,
    moonshinePrice: price ? Number(price[1]) : null,
    ...readCrewTillReadings(root),
    ...readBankReadings(root),
    ...readTobaccoReadings(root),
    ...readStoreTillReadings(root),
    ...readTurfReadings(root),
    ...readReserveReadings(root),
  };
}

/** The inputs of the planned run: the moonshine line from the pack's buyer price, the others from PLANNED_INPUTS. */
export function plannedInputs(readings) {
  const moonshine = readings.moonshinePrice == null
    ? undefined
    : { gross: readings.moonshinePrice * MOONSHINE_UNITS_PER_HOUR, failShare: MOONSHINE_FAIL_SHARE, cost: MOONSHINE_COST };
  const crewTill = crewTillInput(readings);
  const bank = bankInput(readings);
  const tobacco = tobaccoInput(readings);
  const till = readings.tills ? storeTillInput(readings) : null;
  const reserve = reserveInput(readings);
  return { ...PLANNED_INPUTS, ...(till ? { till } : {}), ...(reserve ? { reserve } : {}), ...(moonshine ? { moonshine } : {}), ...(crewTill ? { "crew-till": crewTill } : {}), ...(bank ? { bank } : {}), ...(tobacco ? { tobacco } : {}) };
}

/**
 * Rows, lines and flags for the crime table. `inputs` maps a line id to { gross, failShare, cost }; a line with no input
 * has clean null and no flag. `assumed` names the lines whose input is a planning figure (printed as "(assumed)").
 */
export function crimeSection({ cutPct, inputs = {}, assumed = new Set(Object.keys(PLANNED_INPUTS)) }) {
  const rows = [], flags = [];
  for (const line of CRIME_LINES) {
    const input = inputs[line.id];
    const rung = RUNGS.find((r) => r.id === line.rung);
    if (!input) {
      rows.push({ id: line.id, label: line.label, clean: null, band: line.band, rung: line.rung, inBand: false, underRung: false });
      continue;
    }
    const clean = cleanPerHour(input, cutPct);
    const inBand = clean >= line.band[0] && clean <= line.band[1];
    const underRung = clean < rung.floor;
    rows.push({ id: line.id, label: line.label, clean, band: line.band, rung: line.rung, inBand, underRung, assumed: assumed.has(line.id), note: input.note });
    if (line.bandFlag && !inBand) flags.push({ kind: "crime-band", id: `crime-band:${line.id}`, text: `${line.label} clears ${money(clean)}/h, outside its band ${money(line.band[0])} to ${money(line.band[1])}` });
    if (underRung) flags.push({ kind: "crime-rung", id: `crime-rung:${line.id}`, text: `${line.label} clears ${money(clean)}/h, under the ${line.rung} rung floor ${money(rung.floor)}` });
  }
  // A line that must out-earn another crime line (the bank over the crew till, #5336).
  for (const line of CRIME_LINES) {
    if (!line.above) continue;
    const me = rows.find((r) => r.id === line.id), below = rows.find((r) => r.id === line.above);
    if (me?.clean == null || below?.clean == null || me.clean > below.clean) continue;
    flags.push({ kind: "crime-ladder", id: `crime-ladder:${line.id}`, text: `${line.label} clears ${money(me.clean)}/h, at or under ${below.label} (${money(below.clean)}/h)` });
  }
  const lines = [];
  if (rows.length) {
    lines.push(`crime (expected clean $/h after the ${cutPct}% wash, lost runs and inputs; flags a line under its civilian rung):`);
    for (const r of rows) {
      const tag = r.clean == null ? "  NO INPUT" : `  ${money(r.clean)}/h`;
      const band = `band ${money(r.band[0])} to ${money(r.band[1])}`;
      const where = r.clean == null ? "" : r.inBand ? `, in band` : `, OUT OF BAND`;
      const under = r.underRung ? `  UNDER ITS RUNG (${r.rung})` : "";
      const assumed = r.assumed ? " (assumed)" : "";
      const note = r.note ? ` [${r.note}]` : "";
      lines.push(`  CRIME ${r.label}:${tag}${assumed}, ${band}${where}, above ${r.rung} rung${under}${note}`);
    }
  }
  return { rows, lines, flags };
}

/**
 * The crime table of the command (X-2, #4715; CN-6, #5224): the pack readings fed through the planned inputs.
 * With no wash cut in the pack the table cannot be priced: no rows, one `crime-cut` flag, never a figure without the cut.
 */
export function crimeReport(root) {
  const readings = readCrimeReadings(root);
  if (readings.cutPct == null) {
    return { rows: [], lines: [], flags: [{ kind: "crime-cut", id: "crime:cut", text: `crime: no wash cut found in ${LAUNDER_CONF}` }] };
  }
  const section = crimeSection({ cutPct: readings.cutPct, inputs: plannedInputs(readings) });
  section.flags.push(...bankGateFlags(readings));
  const reserve = reserveSection(readings);
  section.reserve = reserve.row;
  section.lines.push(...reserve.lines);
  section.flags.push(...reserve.flags);
  const turf = turfSection(readings, section.rows);
  section.turf = turf.row;
  section.lines.push(...turf.lines);
  section.flags.push(...turf.flags);
  return section;
}

/** D19: the north outpost's boat row pays this share of the south's for the same cargo. */
export const NORTH_BOAT_SHARE = 0.85;

/**
 * The north boat row (SC-12, #5726; D19, #5724) on the crime rung. `cargo` is the limits section's BOAT CARGO rows
 * ({ id, buyer, price, cleanPerWindowHour }), so the per cargo lines stay in economy-limits.mjs and are not repeated here.
 * Flagged `crime-boat-north:<id>` when a north price is not 85% of its south price (1% slack for whole dollars), and
 * `crime-rung:boat-north:<id>` when a north cargo's clean $/h is under the entry rung's floor, the foot of the crime rung.
 */
export function northBoatSection(cargo = []) {
  const north = cargo.filter((c) => c.buyer === "outpost:north:boat");
  const flags = [], rows = [];
  const floor = RUNGS.find((r) => r.id === "entry").floor;
  for (const n of north) {
    const south = cargo.find((c) => c.id === n.id && c.buyer === "outpost:south:boat");
    const share = south ? n.price / south.price : null;
    const off = share != null && Math.abs(share - NORTH_BOAT_SHARE) > 0.01;
    const under = n.cleanPerWindowHour < floor;
    rows.push({ id: n.id, price: n.price, clean: n.cleanPerWindowHour, share, off, under });
    if (off) flags.push({ kind: "crime-boat-north", id: `crime-boat-north:${n.id}`, text: `north boat row ${n.id}: ${money(n.price)} is ${Math.round(share * 100)}% of the south's ${money(south.price)}, not D19's ${NORTH_BOAT_SHARE * 100}%` });
    if (under) flags.push({ kind: "crime-rung", id: `crime-rung:boat-north:${n.id}`, text: `north boat row ${n.id} clears ${money(n.cleanPerWindowHour)}/h clean, under the crime rung's ${money(floor)} floor` });
  }
  const lines = [];
  if (!rows.length) return { rows, lines, flags };
  const cleans = rows.map((r) => r.clean), prices = rows.map((r) => r.price);
  const bad = rows.some((r) => r.off || r.under);
  lines.push(`  CRIME North boat row (D19, ${NORTH_BOAT_SHARE * 100}% of the south's; each cargo is a BOAT CARGO line in the limits section): ${rows.length} cargos ${money(Math.min(...prices))} to ${money(Math.max(...prices))}, ${money(Math.min(...cleans))}/h to ${money(Math.max(...cleans))}/h clean over the boat window, above entry rung${bad ? "  OFF ITS RUNG" : ""}`);
  return { rows, lines, flags };
}
