// The street tax line of the crime table in `tools\cli economy` (TU-17, #5694; D17 in docs/roadmap/next-release-0.5.0.md).
// A held turf pole takes STREET_TAX_PCT of every illicit sale in its village into the holder's fund, at most DAILY_CAP a
// pole a real day (LF_StreetTax.c, #5680). The line prints that cap per held pole per day and flags it when it passes:
//   - the chains: one evening (CHAIN_EVENING_HOURS) of the lowest production chain on the crime table (moonshine,
//     tobacco). Sitting on a pole must never pay more than working a chain for an evening.
//   - the reserve: one run (RESERVE_RUN_HOURS) of the `reserve` row of CRIME_LINES (RV-11, economy-crime-reserve.mjs); with
//     no reserve figure it prints "no reserve line yet" and raises nothing.
// Script-read: STREET_TAX_PCT and DAILY_CAP are lf-fixed constants of LF_StreetTax.c, not pack rows; a missing file or
// constant prints no figure and raises `crime-turf:missing`.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";

export const STREET_TAX_SCRIPT = "addons/LifeFramework/Scripts/Game/Feature/Sites/LF_StreetTax.c";
/** The production chains on the crime table a pole's day is held under. */
export const CHAIN_IDS = ["moonshine", "tobacco"];
/** Hours of one evening working a chain (the plan's crew evening). */
export const CHAIN_EVENING_HOURS = 3;
/** The reserve line's id (RV-11) and the hours of one run of it. */
export const RESERVE_ID = "reserve";
export const RESERVE_RUN_HOURS = 1;

const money = (n) => `$${n.toLocaleString("en-US")}`;

/** The street tax percent and the daily cap per pole, read from the script; null where the file or constant is missing. */
export function readTurfReadings(root) {
  const path = join(root, STREET_TAX_SCRIPT);
  const text = existsSync(path) ? readFileSync(path, "utf8") : "";
  const pct = text.match(/STREET_TAX_PCT\s*=\s*(\d+)/);
  const cap = text.match(/DAILY_CAP\s*=\s*(\d+)/);
  return { streetTaxPct: pct ? Number(pct[1]) : null, streetTaxCap: cap ? Number(cap[1]) : null };
}

/**
 * The street tax row, its printed line and flags, against the crime rows already priced (crimeSection rows).
 * `readings` carries streetTaxPct and streetTaxCap.
 */
export function turfSection(readings, rows) {
  const { streetTaxPct: pct, streetTaxCap: cap } = readings;
  if (pct == null || cap == null) {
    return {
      row: null,
      lines: [`  CRIME Street tax (per held pole per day):  NO INPUT (no STREET_TAX_PCT or DAILY_CAP in ${STREET_TAX_SCRIPT})`],
      flags: [{ kind: "crime-turf", id: "crime-turf:missing", text: `street tax: no STREET_TAX_PCT or DAILY_CAP in ${STREET_TAX_SCRIPT}` }],
    };
  }
  const flags = [];
  const chains = rows.filter((r) => CHAIN_IDS.includes(r.id) && r.clean != null);
  const lowest = chains.reduce((a, b) => (b.clean < a.clean ? b : a), chains[0]);
  const chainCeiling = lowest ? lowest.clean * CHAIN_EVENING_HOURS : null;
  const reserve = rows.find((r) => r.id === RESERVE_ID && r.clean != null);
  const reserveCeiling = reserve ? reserve.clean * RESERVE_RUN_HOURS : null;
  const overChains = chainCeiling != null && cap > chainCeiling;
  const overReserve = reserveCeiling != null && cap > reserveCeiling;
  if (overChains) flags.push({ kind: "crime-turf", id: "crime-turf:chains", text: `street tax: a held pole takes up to ${money(cap)} a day, over an evening of ${lowest.label} (${money(chainCeiling)})` });
  if (overReserve) flags.push({ kind: "crime-turf", id: "crime-turf:reserve", text: `street tax: a held pole takes up to ${money(cap)} a day, over one reserve run (${money(reserveCeiling)})` });
  const fill = Math.ceil((cap * 100) / pct);
  const chainText = lowest
    ? `${overChains ? "OVER" : "under"} the chains (${money(chainCeiling)}: ${lowest.label} ${money(lowest.clean)}/h x ${CHAIN_EVENING_HOURS} h)`
    : "no chain line priced";
  const reserveText = reserve
    ? `${overReserve ? "OVER" : "under"} the reserve (${money(reserveCeiling)}: one ${RESERVE_RUN_HOURS} h run)`
    : "no reserve line yet";
  const row = { id: "street-tax", pct, cap, fill, chainCeiling, reserveCeiling, overChains, overReserve };
  const line = `  CRIME Street tax (per held pole per day):  ${money(cap)}/day cap at ${pct}% of illicit sales (a village selling ${money(fill)} a day fills it), ${chainText}, ${reserveText}`;
  return { row, lines: [line], flags };
}
