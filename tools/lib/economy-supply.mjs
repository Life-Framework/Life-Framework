// The supply run section of `tools\cli economy` (#5299, D8): each lighthouse's crate as dollars an hour of steady runs.
// The helicopter's loop must pay a high-tier civilian rung: above the $600/h medic cap and inside the high band
// ($600 to $800, docs/roadmap/next-release-0.3.0.md "The economy table"), so it never undercuts the duty jobs and never
// outruns the master rung. The sites are read from the pack's LF_SupplyRun_*.conf, so the line cannot drift from the game.
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";

/** The band a supply run must sit in (dollars an hour): above the medic cap, inside the high rung. */
export const SUPPLY_BAND = { min: 600, max: 800 };

const money = (n) => `$${Number(n).toLocaleString("en-US")}`;

/** The lighthouse rows of every pack `LF_SupplyRun*.conf` under `addonsDir`: { id, pay, minutes, hourly }. */
export function supplySites(addonsDir) {
  const sites = [];
  if (!existsSync(addonsDir)) return sites;
  for (const pack of readdirSync(addonsDir)) {
    const dir = join(addonsDir, pack, "Configs", "Jobs");
    if (!existsSync(dir)) continue;
    for (const f of readdirSync(dir).filter((n) => /^LF_SupplyRun.*\.conf$/.test(n))) {
      for (const block of readFileSync(join(dir, f), "utf8").split(/LF_SupplyRunSite\b/).slice(1)) {
        const id = /m_sId\s+"([^"]+)"/.exec(block)?.[1];
        const pay = Number(/m_iPay\s+(\d+)/.exec(block)?.[1] ?? 0);
        const minutes = Number(/m_iRunMinutes\s+(\d+)/.exec(block)?.[1] ?? 30);
        if (id && pay > 0 && minutes > 0) sites.push({ id, pay, minutes, hourly: Math.round((pay * 60) / minutes) });
      }
    }
  }
  return sites;
}

/** Rows, lines and flags of the supply run section. `opts.supply` plants rows for a tuning test. */
export function supplyReport({ addonsDir, opts = {} }) {
  const sites = opts.supply ?? supplySites(addonsDir);
  const flags = [];
  const lines = [];
  if (!sites.length) return { sites, lines, flags };
  lines.push(`supply run (a crate a day to each lighthouse; steady $/h must sit above the $${SUPPLY_BAND.min} medic cap and inside the high band to $${SUPPLY_BAND.max}):`);
  for (const s of sites) {
    const bad = s.hourly <= SUPPLY_BAND.min || s.hourly > SUPPLY_BAND.max;
    lines.push(`  SUPPLY ${s.id.padEnd(18)} ${money(s.pay)} per ${s.minutes} min run = ${money(s.hourly)}/h${bad ? "  OUTSIDE THE HIGH BAND" : ""}`);
    if (bad) flags.push({ kind: "supply-band", id: `supply:${s.id}`, text: `supply run ${s.id}: ${money(s.hourly)}/h is outside the high civilian band ($${SUPPLY_BAND.min} to $${SUPPLY_BAND.max})` });
  }
  return { sites, lines, flags };
}
