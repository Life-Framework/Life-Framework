// tools\cli economy (#3122): the newcomer's money ladder from the merged configs, no game needed.
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { buildReport, renderReport } from "../lib/economy.mjs";
import { dutyLadder, renderDutyLadder } from "../lib/economy-lumber.mjs";
import { dutyReport } from "../lib/economy-duty.mjs";
import { perksReport } from "../lib/economy-perks.mjs";
import { buildExport, renderExport } from "../lib/economy-export.mjs";
import { airReport } from "../lib/economy-air.mjs";
import { supplyReport } from "../lib/economy-supply.mjs";
import { crimeReport, northBoatSection, readCrimeReadings } from "../lib/economy-crime.mjs";
import { agedReport } from "../lib/economy-aged.mjs";
import { CARTON_PREFAB, TOBACCO_CARTONS_PER_HOUR, TOBACCO_SESSION_HOURS } from "../lib/economy-crime-tobacco.mjs";
import { limitsReport } from "../lib/economy-limits.mjs";

export const help = "economy [--mission LF_Everon1989] [--run-minutes parcel=6,fuel=8,taxi=10] [--taxi-metres 2000] [--wholesale-carry] [--hours 1,2,4,6] [--root <dir>] [--json]   what a newcomer earns and can buy by hour 1, 2, 4 and 6 (core + pack overlays + server/flagship/config.json): rank duty pay with each rank's shift, bonus cap and rung (the 0.3.0 pay ladder, #4178), taxi fares, contracts, licence fees, and flags for loops, empty fish and zero pay; the lumber loops (#3270) and the mining chains (#3240) with steady and first-hour $/h and a flag for a loop under the Cadet shift, then each chain with full perks (WK-W11_2: double yield and good word) beside the novice line, flagged under its rung or past crime (--wholesale-carry keeps the wholesale curve between hours); the smelting ladder (#4861, #4869): iron by pickup at each smelter step level, flagged past its rung";

/** The duty rungs of a built report (#4178): { duty: { rows, flags }, lines } for every police and medic rank. */
export function ladderReport(report) {
  const duty = dutyLadder(report.duty);
  return { duty, lines: renderDutyLadder(duty) };
}

/** The full-perks section of a built report (WK-W11_2, #4409): { rows, lines, flags } for every lumber, wheat and mining chain. */
export function perksSection(report) {
  return perksReport(report);
}

const REPO = join(dirname(fileURLToPath(import.meta.url)), "..", "..");

export async function main(args = []) {
  const opt = { json: false, lumber: {}, mission: undefined, root: REPO, runMinutes: {} };
  for (let i = 0; i < args.length; i++) {
    const a = args[i];
    if (a === "--json") opt.json = true;
    else if (a === "--wholesale-carry") opt.lumber.carryCurve = true;
    else if (a === "--mission") opt.mission = args[++i];
    else if (a === "--root") opt.root = args[++i];
    else if (a === "--taxi-metres") {
      opt.taxiMetres = Number(args[++i]);
      if (!(opt.taxiMetres > 0)) {
        console.error(`economy: --taxi-metres needs a positive number\n${help}`);
        return 2;
      }
    } else if (a === "--hours") {
      opt.hours = String(args[++i] ?? "").split(",").map(Number);
      if (opt.hours.some((h) => !(h > 0))) {
        console.error(`economy: --hours needs positive numbers like 1,2,4,6\n${help}`);
        return 2;
      }
    } else if (a === "--run-minutes") {
      for (const pair of String(args[++i] ?? "").split(",")) {
        const [k, v] = pair.split("=");
        if (k && Number(v) > 0) opt.runMinutes[k.trim()] = Number(v);
      }
    } else {
      console.error(`economy: unknown argument '${a}'\n${help}`);
      return 2;
    }
  }
  const report = buildReport(opt.root, opt);
  if (report.error) {
    console.error(`economy: ${report.error}`);
    return 2;
  }
  const ladder = ladderReport(report);
  report.dutyLadder = ladder.duty.rows;
  report.flags.push(...ladder.duty.flags);
  const perks = perksSection(report);
  report.perks = perks;
  report.flags.push(...perks.flags);
  report.exportOrders = buildExport(report, join(opt.root, "addons"));
  report.flags.push(...(report.exportOrders?.flags ?? []));
  // The air section (#5297, D7): the pilot license and the UH-1H as hours of work on each rung.
  report.air = airReport({ addonsDir: join(opt.root, "addons") });
  report.flags.push(...report.air.flags);
  // The supply run (#5299, D8): the lighthouse crate as dollars an hour, flagged outside the high civilian band.
  report.supply = supplyReport({ addonsDir: join(opt.root, "addons") });
  report.flags.push(...report.supply.flags);
  // The crime table (#4715, CN-6 #5224): its band and rung flags join the flags.
  report.crime = crimeReport(opt.root);
  report.flags.push(...report.crime.flags);
  // The limits section (#5211): the store safe, boat crate, goods crates, and the daily caps of the supply run, the
  // carton market and the hideout rent that bound the $/h lines above.
  report.limits = limitsReport(opt.root, report, {
    cutPct: readCrimeReadings(opt.root).cutPct,
    cartonGuid: CARTON_PREFAB,
    tobaccoRunCartons: TOBACCO_CARTONS_PER_HOUR * TOBACCO_SESSION_HOURS,
  });
  report.flags.push(...report.limits.flags);
  // The aged goods (SC-12, #5726; D18): juice, timber and moonshine with the wait counted, on the line above the medics.
  report.aged = agedReport(opt.root, report, readCrimeReadings(opt.root).cutPct);
  report.flags.push(...report.aged.flags);
  // The north boat row (SC-12; D19) on the crime rung, from the limits section's BOAT CARGO rows (not repeated here).
  report.boatNorth = northBoatSection(report.limits.rows?.boatCargo);
  report.flags.push(...report.boatNorth.flags);
  if (opt.json) console.log(JSON.stringify(report, null, 2));
  else {
    // The duty rungs print right after the duty pay lines, before the purchases; the full-perks lines follow the chains.
    const lines = renderReport(report);
    const at = lines.findIndex((l) => l.startsWith("cheapest purchase:"));
    // The duty rungs block below already prints every rank's shift, cap and most; drop the section's copy (#5211).
    const dutyLines = dutyReport(report, opt.root).lines.filter((l) => !/^ {2}(police|medic) \S+ .*\/h shift, bonus cap/.test(l));
    lines.splice(at < 0 ? lines.length : at, 0, ...dutyLines);
    lines.splice(at < 0 ? lines.length : at, 0, ...ladder.lines);
    const flagsAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(flagsAt < 0 ? lines.length : flagsAt, 0, ...perks.lines);
    // The export orders (#4826) follow the full-perks lines, before the flags.
    const exportAt = lines.findIndex((l) => l.startsWith("flag"));
    lines.splice(exportAt < 0 ? lines.length : exportAt, 0, ...renderExport(report.exportOrders));
    // The air section follows the export orders, before the flags.
    const airAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(airAt < 0 ? lines.length : airAt, 0, ...report.air.lines);
    // The supply run follows the air section, before the flags.
    const supplyAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(supplyAt < 0 ? lines.length : supplyAt, 0, ...report.supply.lines);
    // The crime table follows the supply run, before the flags.
    const crimeAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(crimeAt < 0 ? lines.length : crimeAt, 0, ...report.crime.lines);
    // The limits section follows the crime table, before the flags.
    const limitsAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(limitsAt < 0 ? lines.length : limitsAt, 0, ...report.limits.lines);
    // The aged goods and the north boat row follow the limits section, before the flags.
    const agedAt = lines.findIndex((l) => /^flags?\b/i.test(l));
    lines.splice(agedAt < 0 ? lines.length : agedAt, 0, ...report.aged.lines, ...report.boatNorth.lines);
    for (const line of lines) console.log(line);
  }
  return 0;
}
