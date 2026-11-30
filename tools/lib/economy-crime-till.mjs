// The fuel crew till as its own crime line of `tools\cli economy` (CN-6, #5224; docs/roadmap/next-release-0.4.0.md, CN-1, D5).
// A crew of the pack's minimum size holds one fuel-station till; the take is capped (m_iTakeCap) and split by the crew. A
// station's till can be robbed once per cooldown (m_fCooldown on the pack's crew till prefab), and the crew has two
// stations (Saint-Philippe and the road station), so the jobs an hour are STATIONS x 3600 / cooldown. Gross per head is
//   takeCap / minCrew x jobsPerHour
// and economy-crime.mjs takes the wash, the lost runs and the inputs off it like every other crime line.
//
// Pack-read: the take cap and minimum crew (LF_CrewRob_Everon1989.conf) and the cooldown (LF_CrewTill_Everon1989.et).
// Assumed: the two stations, the lost-run share and the per-head inputs below.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";

export const CREW_ROB_CONF = "addons/LF_Everon1989/Configs/Crime/LF_CrewRob_Everon1989.conf";
export const CREW_TILL_PREFAB = "addons/LF_Everon1989/Prefabs/Props/Commercial/LF_CrewTill_Everon1989.et";
/** The crew tills in the world: the Saint-Philippe fuel station and the road fuel station (CN-4). */
export const CREW_TILL_STATIONS = 2;
/** Planning figures for what the pack cannot say: jobs lost to a failed hold or an early getaway, and fuel, mask and lookout gear a head an hour. */
export const CREW_TILL_FAIL_SHARE = 0.3;
export const CREW_TILL_COST = 150;

/** The take cap, minimum crew and till cooldown (seconds) read from the pack; each null where the file or row is missing. */
export function readCrewTillReadings(root) {
  const readText = (rel) => {
    const path = join(root, rel);
    return existsSync(path) ? readFileSync(path, "utf8") : "";
  };
  const conf = readText(CREW_ROB_CONF);
  const cap = conf.match(/m_iTakeCap\s+(\d+)/);
  const crew = conf.match(/m_iMinCrew\s+(\d+)/);
  const cooldown = readText(CREW_TILL_PREFAB).match(/m_fCooldown\s+(\d+(?:\.\d+)?)/);
  return {
    takeCap: cap ? Number(cap[1]) : null,
    minCrew: crew ? Number(crew[1]) : null,
    cooldownSeconds: cooldown ? Number(cooldown[1]) : null,
  };
}

/** Gross $/h of one crew member before the wash: the cap split by the crew, at most one job per station per cooldown. */
export function crewTillGross({ takeCap, minCrew, cooldownSeconds }) {
  const jobsPerHour = (CREW_TILL_STATIONS * 3600) / cooldownSeconds;
  return Math.round((takeCap / minCrew) * jobsPerHour);
}

/** The { gross, failShare, cost } input of the crew till line, or null when the pack gave no cap, crew or cooldown. */
export function crewTillInput(readings) {
  const { takeCap, minCrew, cooldownSeconds } = readings;
  if (!(takeCap > 0) || !(minCrew > 0) || !(cooldownSeconds > 0)) return null;
  return { gross: crewTillGross({ takeCap, minCrew, cooldownSeconds }), failShare: CREW_TILL_FAIL_SHARE, cost: CREW_TILL_COST };
}
