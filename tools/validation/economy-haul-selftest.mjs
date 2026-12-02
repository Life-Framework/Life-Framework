// Proves the haul section of `tools\cli economy` (#5271): the shipped report prints each chain (coal, iron, copper,
// lumber, stone, fuel) on each rung (pockets, packs, car, pickup, van, truck) with its run size and $/h, and the only
// flag in the whole report is the intended stone-on-foot loop ("You'll want a truck"). The flag rules are checked on
// planted rows: a lower rung beating a higher one, on foot past the $450/h police rung, a truck under the $600/h medic cap.
// inputs: tools/lib/economy-haul.mjs, tools/lib/economy.mjs, tools/lib/economy-mining.mjs, tools/commands/economy.mjs, tools/economy/mining-assumptions.json, addons/LifeFramework/Configs/Vehicles/LF_Capacity.conf, addons/LifeFramework/Configs/Resources/ResourceChains.conf, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_Market_Everon1989.conf, tools/validation/economy-haul-selftest.mjs
// red-proof: before economy-haul.mjs was wired into economy.mjs this printed "FAIL the report has no haul section";
// with the softwood-plank lumber model (3 km, 1.4 planks a minute) it printed "FAIL unexpected flag haul-rung: haul
// lumber: van $378/h beats truck $377/h" and "FAIL unexpected flag haul-band: haul lumber by truck pays $377/h".
import { spawnSync } from "node:child_process";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { HAUL_RUNGS, haulFlags } from "../lib/economy-haul.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const CHAINS = ["coal", "iron", "copper", "lumber", "stone", "fuel"];
const fails = [];

// The flag rules on planted rows.
const row = (rung, perHour) => ({ rung, perHour, sacks: 1 });
const planted = (rows) => haulFlags({ id: "planted", rows }).map((f) => f.kind);
const good = HAUL_RUNGS.map((r, i) => row(r.id, [100, 200, 450, 500, 550, 650][i]));
if (planted(good).length) fails.push(`FAIL a rung-ordered chain inside the band flags: ${planted(good).join(", ")}`);
const swapped = good.map((r) => (r.rung === "van" ? row("van", 700) : r));
if (!planted(swapped).includes("haul-rung")) fails.push("FAIL a van that beats the truck is not flagged");
const richFoot = good.map((r) => (r.rung === "packs" ? row("packs", 460) : r));
if (!planted(richFoot).includes("haul-band")) fails.push("FAIL a $460/h loop on foot is not flagged past the police rung");
const poorTruck = good.map((r) => (r.rung === "truck" ? row("truck", 590) : r.rung === "van" ? row("van", 580) : r));
if (!planted(poorTruck).includes("haul-band")) fails.push("FAIL a $590/h truck is not flagged under the medic cap");

// The shipped report.
const run = spawnSync(process.execPath, [join(root, "tools", "cli.mjs"), "economy", "--json"], { cwd: root, encoding: "utf8", windowsHide: true, maxBuffer: 64 * 1024 * 1024 });
let rep = null;
try {
  rep = JSON.parse(run.stdout);
} catch {
  fails.push(`FAIL tools\\cli economy --json did not print a report (exit ${run.status}): ${String(run.stderr).slice(0, 400)}`);
}
if (rep) {
  const haul = rep.haul;
  if (!haul || !Array.isArray(haul.chains)) fails.push("FAIL the report has no haul section");
  else {
    for (const id of CHAINS) {
      const c = haul.chains.find((x) => x.id === id);
      if (!c) { fails.push(`FAIL haul chain ${id} is missing`); continue; }
      if (c.unpriced) continue;
      const rungs = (c.rows ?? []).map((r) => r.rung).join(",");
      if (rungs !== HAUL_RUNGS.map((r) => r.id).join(",")) fails.push(`FAIL haul ${id} rungs are ${rungs}`);
      for (const r of c.rows ?? []) if (!(r.sacks > 0) || typeof r.perHour !== "number") fails.push(`FAIL haul ${id} ${r.rung} has no run size or $/h`);
    }
    for (const id of ["coal", "iron", "lumber", "stone"]) if (haul.chains.find((x) => x.id === id)?.unpriced) fails.push(`FAIL haul ${id} is not priced`);
  }
  for (const f of rep.flags ?? []) {
    if (f.kind === "mining-duty" && f.id === "mining:stone-foot") continue;
    // #5211: the limits section's flags are open numbers for the maintainer (economy-limits-selftest owns them).
    if (String(f.kind).startsWith("limit-")) continue;
    fails.push(`FAIL unexpected flag ${f.kind}: ${f.text}`);
  }
  if (!(rep.flags ?? []).some((f) => f.id === "mining:stone-foot")) fails.push("FAIL the intended stone-on-foot flag is gone");
}

if (fails.length) {
  for (const f of fails) console.log(f);
  process.exit(1);
}
console.log("OK economy haul: six chains on six rungs, only the stone-on-foot flag");
