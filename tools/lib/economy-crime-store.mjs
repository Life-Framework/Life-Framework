// The "Till and store safe" crime line of `tools\cli economy`, read from the pack (#5211, the lead's store-safe decision of
// 2026-11-30). It used to print a planning figure ($1,900 gross, "(assumed)") that no config backed; the sweep found the real
// store safe paid $120 a bag. A solo robber's hour is STORE_STOPS_PER_HOUR stops; each stop robs a shop till, and a stop at a
// store with a safe beside its till also cracks the safe while the safe's cooldown allows:
//   tillRobs  = min(stops, every placed till's robberies an hour)
//   safeRobs  = min(stops, every placed store safe's robberies an hour)
//   gross     = tillRobs x the mean till take + safeRobs x the safe bag
// economy-crime.mjs takes the wash, the lost runs and the inputs off it like every other crime line.
//
// Pack-read: each shop till prefab's LF_RobAction (payout, cooldown) and how often the main world places it, the store_box
// row and the store safes on Everon (economy-limits.mjs). Assumed: the stops an hour, the lost-run share and the inputs.
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { MAIN_WORLD_LAYERS, readStoreSafes } from "./economy-limits.mjs";

/** Shop till prefabs: every prefab carrying LF_RobAction in these folders. The fuel crew till and the clinic till are their own lines. */
export const TILL_PREFAB_DIRS = [
  "addons/LF_Everon1989/Prefabs/Props/Commercial",
  "addons/LF_Everon1989/Prefabs/Buildings/Supermarket",
  "addons/LifeFramework/Prefabs/Props/Commercial",
];
export const TILL_EXCLUDE = /CrewTill|HospitalTill/;
/** Planning figures: stops a solo robber makes an hour (drive, hold the clerk, get away), lost runs and gear a head an hour. */
export const STORE_STOPS_PER_HOUR = 4;
export const STORE_FAIL_SHARE = 0.2;
export const STORE_COST = 200;

const num = (text, re) => {
  const m = re.exec(text);
  return m ? Number(m[1]) : null;
};

/** One till prefab's take and cooldown from its LF_RobAction block, or null when it has none. */
export function parseTill(text) {
  const block = text.split(/LF_RobAction\b/)[1];
  if (!block) return null;
  const amount = num(block, /m_iMoneyAmount\s+(\d+)/) ?? 0;
  const min = num(block, /m_iMinPayout\s+(\d+)/) ?? 0;
  const max = num(block, /m_iMaxPayout\s+(\d+)/) ?? 0;
  const take = min > 0 || max > 0 ? (min + Math.max(max, min)) / 2 : amount;
  const cooldownSeconds = num(block, /m_fCooldown\s+(\d+(?:\.\d+)?)/);
  return take > 0 && cooldownSeconds > 0 ? { take, cooldownSeconds } : null;
}

/** The placed shop tills ({ name, take, cooldownSeconds, count }) and the store safes, read from the pack and the main world. */
export function readStoreTillReadings(root) {
  const layersDir = join(root, MAIN_WORLD_LAYERS);
  const layers = existsSync(layersDir)
    ? readdirSync(layersDir).filter((n) => n.endsWith(".layer")).map((n) => readFileSync(join(layersDir, n), "utf8"))
    : [];
  const tills = [];
  for (const rel of TILL_PREFAB_DIRS) {
    const dir = join(root, rel);
    if (!existsSync(dir)) continue;
    for (const f of readdirSync(dir).filter((n) => n.endsWith(".et") && !TILL_EXCLUDE.test(n))) {
      const till = parseTill(readFileSync(join(dir, f), "utf8"));
      if (!till) continue;
      const ref = `/${f}"`;
      const count = layers.reduce((s, text) => s + text.split(ref).length - 1, 0);
      if (count > 0) tills.push({ name: f.replace(/\.et$/, ""), ...till, count });
    }
  }
  return { tills, ...readStoreSafes(root) };
}

/** Gross $/h of one solo robber, with the parts that make it; null when the pack places no till. */
export function storeLine({ tills, storeBox, storeCount }) {
  const count = tills.reduce((s, t) => s + t.count, 0);
  if (!(count > 0)) return null;
  const meanTake = tills.reduce((s, t) => s + t.take * t.count, 0) / count;
  const tillCeiling = tills.reduce((s, t) => s + (t.count * 3600) / t.cooldownSeconds, 0);
  const tillRobs = Math.min(STORE_STOPS_PER_HOUR, tillCeiling);
  const safeTake = storeBox?.cashPerBag > 0 ? (storeBox.bagCount ?? 1) * storeBox.cashPerBag : 0;
  const safeCeiling = safeTake > 0 && storeBox.cooldownSeconds > 0 ? (storeCount * 3600) / storeBox.cooldownSeconds : 0;
  const safeRobs = Math.min(STORE_STOPS_PER_HOUR, safeCeiling);
  const gross = Math.round(tillRobs * meanTake + safeRobs * safeTake);
  return { gross, tills: count, meanTake: Math.round(meanTake), tillRobs, safeTake, safes: storeCount, safeRobs: Math.round(safeRobs * 100) / 100 };
}

/** The { gross, failShare, cost, note } input of the till and store safe line, or null when the pack places no till. */
export function storeTillInput(readings) {
  const line = storeLine(readings);
  if (!line) return null;
  const note = `${line.tills} tills at $${line.meanTake} mean, ${line.safes} store safes at $${line.safeTake} a bag; ${STORE_STOPS_PER_HOUR} stops an hour, ${line.safeRobs} of them with the safe`;
  return { gross: line.gross, failShare: STORE_FAIL_SHARE, cost: STORE_COST, note };
}
