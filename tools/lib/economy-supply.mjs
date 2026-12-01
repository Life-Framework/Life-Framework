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
  const board = boardSection({ sites, f2Pay: opts.f2Pay === undefined ? readBoardF2Pay(addonsDir) : opts.f2Pay });
  lines.push(...board.lines);
  flags.push(...board.flags);
  return { sites, board, lines, flags };
}

/** The runs a board posts per day (LF_SupplyBoard.RUNS_PER_DAY, D19). */
export const BOARD_RUNS_PER_DAY = 3;

/** The F2 "Read the supply board" row's `m_iPayPerHour`, read from the pack activity table; null where the row is missing. */
export function readBoardF2Pay(addonsDir) {
  const dir = join(addonsDir, "LF_Everon1989", "Configs", "Activities");
  if (!existsSync(dir)) return null;
  for (const f of readdirSync(dir).filter((n) => /^LF_Activities.*\.conf$/.test(n))) {
    const at = readFileSync(join(dir, f), "utf8").split(/m_sId\s+"supplyboard"/)[1];
    const pay = /m_iPayPerHour\s+(\d+)/.exec(at ?? "")?.[1];
    if (pay) return Number(pay);
  }
  return null;
}

/**
 * The supply board (SC-5, #5719; SC-12, #5726): each day posts three consecutive sites of the pool ring starting at
 * `day * 3` (LF_SupplyBoard.PickIds), so a hauler's board is one of `sites.length` windows and every window is a day of
 * work. Each window's pay over its run minutes is $/h; the lowest and highest days must stay inside the high band (above
 * the medic cap, under the master rung), and an F2 row that promises more than the lowest day pays is flagged.
 */
export function boardSection({ sites, f2Pay = null, band = SUPPLY_BAND }) {
  const days = [], flags = [], lines = [];
  if (!sites.length) return { days, lines, flags };
  const count = sites.length;
  for (let day = 0; day < count; day++) {
    const picked = count <= BOARD_RUNS_PER_DAY ? sites : Array.from({ length: BOARD_RUNS_PER_DAY }, (_, i) => sites[(day * BOARD_RUNS_PER_DAY + i) % count]);
    const pay = picked.reduce((s, x) => s + x.pay, 0), minutes = picked.reduce((s, x) => s + x.minutes, 0);
    const hourly = Math.round((pay * 60) / minutes);
    const bad = hourly <= band.min || hourly > band.max;
    days.push({ day, ids: picked.map((x) => x.id), pay, minutes, hourly, bad });
    if (bad) flags.push({ kind: "supply-board", id: `supply-board:day${day}`, text: `supply board day ${day} (${picked.map((x) => x.id).join(", ")}): ${money(hourly)}/h is outside the high civilian band (${money(band.min)} to ${money(band.max)})` });
    if (count <= BOARD_RUNS_PER_DAY) break;
  }
  const lo = Math.min(...days.map((d) => d.hourly)), hi = Math.max(...days.map((d) => d.hourly));
  lines.push(`supply board (three runs a day from ${count} sites, one board a day; every day's $/h must sit above the ${money(band.min)} medic cap and inside the high band to ${money(band.max)}):`);
  for (const d of days) lines.push(`  BOARD day ${d.day}: ${d.ids.join(", ")} = ${money(d.pay)} in ${d.minutes} min = ${money(d.hourly)}/h${d.bad ? "  OUTSIDE THE HIGH BAND" : ""}`);
  const dayPay = days.map((d) => d.pay);
  const f2Over = f2Pay != null && f2Pay > lo;
  lines.push(`  BOARD a day pays ${money(Math.min(...dayPay))} to ${money(Math.max(...dayPay))}, ${money(lo)}/h to ${money(hi)}/h of runs${f2Pay == null ? "" : `; the F2 row says ${money(f2Pay)}/h${f2Over ? "  OVER THE LOWEST DAY" : f2Pay < band.min ? " (under the board's real line)" : ""}`}`);
  if (f2Over) flags.push({ kind: "supply-board-f2", id: "supply-board:f2", text: `the F2 supply board row promises ${money(f2Pay)}/h, over the board's lowest day (${money(lo)}/h)` });
  return { days, lo, hi, f2Pay, lines, flags };
}
