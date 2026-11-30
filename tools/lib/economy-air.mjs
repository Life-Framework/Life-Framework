// The air section of `tools\cli economy` (#5297, epic #4142, decision D7): the pilot license and the civil UH-1H as hours
// of work on each civilian rung. D7 puts the helicopter at about 15 to 18 hours on the master rung, which lands it at
// hour 20 to 25 of play; a price that drifts out of that window is flagged, so a retune of the dealer row or the master
// loops cannot move the helicopter to hour 12 or hour 40 without the check saying so.
//
// The prices are read from the shipped files, so the line cannot drift from the game: the helicopter from the hangar
// row of the pack's vehicle price config (the row whose spawn prefab is LF_UH1H_Civil), the license from the
// LF_FlightCheck.FEE constant. A rung's hourly is the middle of its band in docs/roadmap/next-release-0.3.0.md "The
// economy table" (entry $400 to $480, mid $480 to $600, high $600 to $800, master $800 to $1,000).
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";

/** The civilian rungs and the hourly a worker on each one earns (the middle of the band). */
export const AIR_RUNGS = [
  { id: "entry", hourly: 440 },
  { id: "mid", hourly: 540 },
  { id: "high", hourly: 700 },
  { id: "master", hourly: 900 },
];

/** Decision D7: the helicopter alone costs 15 to 18 hours of master-rung work. */
export const HELI_WINDOW = { rung: "master", min: 15, max: 18 };

const FLIGHT_CHECK = ["LifeFramework", "Scripts", "Game", "Feature", "License", "LF_FlightCheck.c"];
const PRICE_DIR = ["LF_Everon1989", "Configs", "Vehicles", "LF_VehiclePrices_Everon1989"];

const read = (p) => (existsSync(p) ? readFileSync(p, "utf8") : "");
const money = (n) => `$${Number(n).toLocaleString("en-US")}`;
const hoursOf = (price, hourly) => Math.round((price / hourly) * 10) / 10;

/** The pilot check fee in dollars, from LF_FlightCheck.FEE; null when the constant is missing. */
export function licensePrice(addonsDir) {
  const m = /static\s+const\s+int\s+FEE\s*=\s*(\d+)/.exec(read(join(addonsDir, ...FLIGHT_CHECK)));
  return m ? Number(m[1]) : null;
}

/** The civil UH-1H price in dollars, from the dealer row whose spawn prefab is LF_UH1H_Civil; null when absent. */
export function helicopterPrice(addonsDir) {
  const dir = join(addonsDir, ...PRICE_DIR);
  if (!existsSync(dir)) return null;
  for (const f of readdirSync(dir).filter((n) => n.endsWith(".conf"))) {
    for (const block of read(join(dir, f)).split(/LF_VehiclePriceEntry\b/).slice(1)) {
      if (!/LF_UH1H_Civil\.et/.test(block)) continue;
      const buy = /m_iBuyOverride\s+(\d+)/.exec(block) ?? /m_iBasePrice\s+(\d+)/.exec(block);
      if (buy) return Number(buy[1]);
    }
  }
  return null;
}

/**
 * Rows, lines and flags of the air section. `opts.air` plants prices ({ helicopter, license }) for a tuning test; the
 * default is the shipped files. A missing price is a flag, never a silent zero.
 */
export function airReport({ addonsDir, opts = {} }) {
  const flags = [];
  const planted = opts.air ?? {};
  const helicopter = planted.helicopter ?? helicopterPrice(addonsDir);
  const license = planted.license ?? licensePrice(addonsDir);
  if (!(helicopter > 0)) flags.push({ kind: "air-price", id: "air:helicopter", text: "air: no civil UH-1H price found in the pack's vehicle price config" });
  if (!(license > 0)) flags.push({ kind: "air-price", id: "air:license", text: "air: no pilot license fee found (LF_FlightCheck.FEE)" });
  const rows = [];
  if (helicopter > 0 && license > 0) {
    for (const r of AIR_RUNGS) {
      rows.push({ rung: r.id, hourly: r.hourly, licenseHours: hoursOf(license, r.hourly), helicopterHours: hoursOf(helicopter, r.hourly), totalHours: hoursOf(license + helicopter, r.hourly) });
    }
    const m = rows.find((r) => r.rung === HELI_WINDOW.rung);
    if (m.helicopterHours < HELI_WINDOW.min || m.helicopterHours > HELI_WINDOW.max) {
      flags.push({
        kind: "air-window",
        id: "air:helicopter",
        text: `air: the ${money(helicopter)} UH-1H is ${m.helicopterHours} h of ${HELI_WINDOW.rung}-rung work (${money(m.hourly)}/h), outside the ${HELI_WINDOW.min} to ${HELI_WINDOW.max} h window (D7)`,
      });
    }
  }
  const lines = [];
  if (rows.length) {
    lines.push(`air (pilot license ${money(license)}, civil UH-1H ${money(helicopter)}; hours of steady work on each rung at its mid-band $/h; the helicopter alone should cost ${HELI_WINDOW.min} to ${HELI_WINDOW.max} h on the ${HELI_WINDOW.rung} rung, D7):`);
    for (const r of rows) {
      const bad = r.rung === HELI_WINDOW.rung && (r.helicopterHours < HELI_WINDOW.min || r.helicopterHours > HELI_WINDOW.max);
      const tag = bad ? `  OUTSIDE ${HELI_WINDOW.min} TO ${HELI_WINDOW.max} H` : "";
      lines.push(`  AIR ${r.rung.padEnd(6)} ${money(r.hourly)}/h: license ${r.licenseHours} h, helicopter ${r.helicopterHours} h, both ${r.totalHours} h${tag}`);
    }
  }
  return { helicopter, license, rows, lines, flags };
}
