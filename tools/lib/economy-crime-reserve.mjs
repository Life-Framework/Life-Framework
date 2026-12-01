// The reserve depot as the top line of the crime table in `tools\cli economy` (RV-11, #5707; D14 in
// docs/roadmap/next-release-0.5.0.md). A crew of 4 from one gang, police weight 3 on duty, the rota bought at the north
// outpost, 4 armored boxes of $10,000 marked notes, one run per real day server-wide, the notes washed at the pack's
// launder cut.
//
// Two figures:
//   - per head after laundering: boxes x box cash / crew x (1 - cut). It must sit above the bank bag's per head after the
//     same wash (the bank_room bag split by the bank's smallest crew, BANK_CREW_MIN: $15,000 for three). A reserve share
//     at or under it is flagged `crime-reserve:bank`: the hardest job on the island would pay a head less than the bank.
//   - the $/h row (CRIME_LINES id `reserve`): one run per head over RESERVE_RUN_HOURS, less the lost runs and the inputs
//     (the rota split by the crew, gear). The street tax line (economy-crime-turf.mjs) holds a pole's daily cap under one
//     run of it.
//
// Read: LF_ReserveJob_Everon1989.conf (crew, police weight, boxes, box cash) and LF_ReserveRota_Everon1989.conf (rota
// price, days). A missing file or row prints no figure and raises `crime-reserve:missing`.
// Assumed: the run's hours (RESERVE_RUN_HOURS, the street tax line's), the lost-run share and the gear.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { BANK_CREW_MIN } from "./economy-crime-bank.mjs";
import { RESERVE_RUN_HOURS } from "./economy-crime-turf.mjs";

export const RESERVE_JOB_CONF = "addons/LF_Everon1989/Configs/Crime/LF_ReserveJob_Everon1989.conf";
export const RESERVE_ROTA_CONF = "addons/LF_Everon1989/Configs/Crime/LF_ReserveRota_Everon1989.conf";
/** Runs lost to the armed police response (weight 3 or more answer the alarm), an arrest or a lost vehicle. */
export const RESERVE_FAIL_BASE = 0.3;
/** Each point of police weight the run needs adds this to the lost-run share. */
export const RESERVE_FAIL_PER_WEIGHT = 0.05;
/** Charges, masks, the getaway vehicle and radios, a head a run. */
export const RESERVE_GEAR = 250;

const money = (n) => `$${Math.round(n).toLocaleString("en-US")}`;

/** The reserve's pack numbers; a field is null where its file or row is missing. */
export function readReserveReadings(root) {
  const readText = (rel) => {
    const path = join(root, rel);
    return existsSync(path) ? readFileSync(path, "utf8") : "";
  };
  const job = readText(RESERVE_JOB_CONF);
  const rota = readText(RESERVE_ROTA_CONF);
  const num = (text, field) => {
    const m = text.match(new RegExp(`${field}\\s+(\\d+)`));
    return m ? Number(m[1]) : null;
  };
  return {
    reserveCrew: num(job, "m_iMinCrew"),
    reservePoliceWeight: num(job, "m_iMinPoliceWeight"),
    reserveBoxes: num(job, "m_iBoxCount"),
    reserveBoxCash: num(job, "m_iBoxCash"),
    reserveRotaPrice: num(rota, "m_iPrice"),
    reserveRotaDays: num(rota, "m_iValidDays"),
  };
}

const complete = (r) => r.reserveCrew > 0 && r.reserveBoxes > 0 && r.reserveBoxCash > 0 && r.reservePoliceWeight != null && r.reserveRotaPrice != null;

/** The lost-run share for a run that needs `weight` police weight on duty. */
export function reserveFailShare(weight) {
  return Math.round((RESERVE_FAIL_BASE + RESERVE_FAIL_PER_WEIGHT * (weight ?? 0)) * 100) / 100;
}

/** The { gross, failShare, cost } input of the reserve line (one run per head over RESERVE_RUN_HOURS), or null. */
export function reserveInput(r) {
  if (!complete(r)) return null;
  const haulPerHead = (r.reserveBoxes * r.reserveBoxCash) / r.reserveCrew;
  // One rota per run: the papers last a week, but the run is once a real day server-wide and rarely meets its police.
  const cost = r.reserveRotaPrice / r.reserveCrew + RESERVE_GEAR;
  return {
    gross: Math.round(haulPerHead / RESERVE_RUN_HOURS),
    failShare: reserveFailShare(r.reservePoliceWeight),
    cost: Math.round(cost / RESERVE_RUN_HOURS),
    note: `${r.reserveBoxes} boxes of ${money(r.reserveBoxCash)} for a crew of ${r.reserveCrew}, police weight ${r.reservePoliceWeight}, rota ${money(r.reserveRotaPrice)} for ${r.reserveRotaDays} days, one run a real day`,
  };
}

/**
 * The per-head line under the crime table and its flags: the reserve's share after the wash against the bank bag's.
 * `readings` carries the reserve fields, bankCashPerBag and the wash cut `cutPct`.
 */
export function reserveSection(readings) {
  const r = readings;
  if (!complete(r)) {
    return {
      row: null,
      lines: [`  CRIME Reserve depot (per head after laundering):  NO INPUT (no crew, boxes or rota in ${RESERVE_JOB_CONF} / ${RESERVE_ROTA_CONF})`],
      flags: [{ kind: "crime-reserve", id: "crime-reserve:missing", text: `reserve: no crew, boxes or rota in ${RESERVE_JOB_CONF} / ${RESERVE_ROTA_CONF}` }],
    };
  }
  const keep = 1 - r.cutPct / 100;
  const perHead = Math.round(((r.reserveBoxes * r.reserveBoxCash) / r.reserveCrew) * keep);
  const bankPerHead = r.bankCashPerBag > 0 ? Math.round((r.bankCashPerBag / BANK_CREW_MIN) * keep) : null;
  const belowBank = bankPerHead != null && perHead <= bankPerHead;
  const flags = [];
  if (belowBank) flags.push({ kind: "crime-reserve", id: "crime-reserve:bank", text: `reserve: a head takes ${money(perHead)} after the wash, at or under the bank bag's ${money(bankPerHead)} (${money(r.bankCashPerBag)} for ${BANK_CREW_MIN})` });
  const bankText = bankPerHead == null
    ? "no bank bag priced"
    : `${belowBank ? "AT OR UNDER" : "above"} the bank bag (${money(r.bankCashPerBag)} for ${BANK_CREW_MIN}: ${money(bankPerHead)} a head)`;
  const row = { id: "reserve-head", perHead, bankPerHead, belowBank };
  const line = `  CRIME Reserve depot (per head after laundering):  ${money(perHead)} a head a run (${r.reserveBoxes} x ${money(r.reserveBoxCash)} / ${r.reserveCrew}, ${r.cutPct}% wash), ${bankText}`;
  return { row, lines: [line], flags };
}
