// Proves the limits section of `tools\cli economy` (#5211, the 0.4.0 ladder sweep): the store safe, the weekly boat crate,
// the goods crates, and the daily caps of the supply run, the carton market and the hideout rent. Fixtures fix the math;
// the real pack must read the store_box row, the two Everon stores, the $230 boat crate, the $1,750 supply day, the
// 24-carton market and the $300 rent (D4), and the duty section must label the D3 recapture bonus as police.
// inputs: tools/lib/economy-limits.mjs, tools/lib/economy-duty.mjs, tools/commands/economy.mjs, tools/validation/economy-limits-selftest.mjs, addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_BoatContact_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Outposts_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Bars_Everon1989.conf, addons/LifeFramework/Scripts/Game/Feature/Organizations/LF_OrgConfig.c, addons/LifeFramework/Scripts/Game/Feature/Crime/LF_Contraband.c
// red-proof: 2026-11-30 run against a stub limitsSection that returned no rows, lines or flags: it printed 12 FAIL lines,
// among them "FAIL a $120 store safe at 2 stores is $320/h gross (got undefined)", "FAIL the boat crate is the fence price
// plus 15% ($230, got undefined)" and "FAIL the supply day pool is $1,000 and the UH-1H 14 days of it"; with the lib it
// prints "economy-limits-selftest: OK".
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { limitsSection, priceAboveFence, readLimitReadings } from "../lib/economy-limits.mjs";
import { readBonusTable } from "../lib/economy-duty.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };
const CARTON = "{37C18698D9B51EAE}";

// 1. Fixture math.
const fixture = {
  storeBox: { cashPerBag: 120, bagCount: 1, cooldownSeconds: 2700, minPolice: 1 },
  storeCount: 2,
  boatWindows: 1,
  boatWindowMinutes: 120,
  fencePayout: 200,
  outpostPremiumPct: 15,
  crates: [{ id: "IronBarCrate", content: "{BCD1E8CD7F975074}Prefabs/Resources/Mining/IronBar.et", amount: 10 }],
  rentPerDay: 300,
  buyers: [
    { buyer: "hardware", good: "{BCD1E8CD7F975074}Prefabs/Resources/Mining/IronBar.et", price: 22, cap: 30, periodHours: 24 },
    { buyer: "outpost:south", good: `${CARTON}Prefabs/Items/Contraband/LF_CigaretteCarton.et`, price: 190, cap: 6, periodHours: 24 },
    { buyer: "bar_a", good: `${CARTON}Prefabs/Items/Contraband/LF_CigaretteCarton.et`, price: 150, cap: 4, periodHours: 24 },
  ],
};
const ctx = { cutPct: 35, supplySites: [{ id: "a", pay: 400, minutes: 30 }, { id: "b", pay: 600, minutes: 40 }], helicopter: 14000, tobaccoClean: 650, tobaccoRunCartons: 16, cartonGuid: CARTON };
const s = limitsSection(fixture, ctx);
expect(s.rows.storeSafe?.grossAll === 320, `a $120 store safe at 2 stores is $320/h gross (got ${s.rows.storeSafe?.grossAll})`);
expect(s.rows.storeSafe?.clean === 166, `the store safe clears $166/h after the alarm share and the wash (got ${s.rows.storeSafe?.clean})`);
expect(s.flags.some((f) => f.id === "limit:store-safe"), "a store safe under the entry rung is flagged");
expect(priceAboveFence(200, 15) === 230 && priceAboveFence(5, 10) === 6, "the outpost crate price is the fence price plus the premium, at least a dollar over");
expect(s.rows.boatCrate?.price === 230, `the boat crate is the fence price plus 15% ($230, got ${s.rows.boatCrate?.price})`);
expect(s.flags.some((f) => f.id === "limit:boat-crate"), "a $230 weekly crate is flagged under the entry rung");
expect(s.rows.goodsCrates?.[0]?.value === 220, `an iron bar crate is 10 bars at $22 (got ${s.rows.goodsCrates?.[0]?.value})`);
expect(s.rows.supplyDay?.pool === 1000 && s.rows.supplyDay?.heliDays === 14, `the supply day pool is $1,000 and the UH-1H 14 days of it (got ${s.rows.supplyDay?.pool}, ${s.rows.supplyDay?.heliDays})`);
expect(s.flags.some((f) => f.id === "limit:supply-day"), "a helicopter more than a week of every crate is flagged");
expect(s.rows.cartonMarket?.cartonsPerDay === 10 && s.rows.cartonMarket?.dollarsPerDay === 1740, `the carton market is 10 cartons and $1,740 a day (got ${s.rows.cartonMarket?.cartonsPerDay}, ${s.rows.cartonMarket?.dollarsPerDay})`);
expect(s.flags.some((f) => f.id === "limit:cartons"), "a market under two tobacco runs a day is flagged");
expect(s.rows.hideoutRent?.share === 23 && !s.flags.some((f) => f.id === "limit:hideout-rent"), `rent $300 is 23% of a $1,300 tobacco run and not flagged (got ${s.rows.hideoutRent?.share})`);
const rich = limitsSection({ ...fixture, storeBox: { ...fixture.storeBox, cashPerBag: 2000 }, rentPerDay: 5000 }, ctx);
expect(!rich.flags.some((f) => f.id === "limit:store-safe") && rich.flags.some((f) => f.id === "limit:hideout-rent"), "a rich store safe is not flagged and a rent above a run is");

// 2. The real pack.
const real = readLimitReadings(root);
expect(real.storeBox?.cashPerBag === 120 && real.storeBox?.cooldownSeconds === 2700, `the pack store_box row is $120 a bag, 45 min (got ${JSON.stringify(real.storeBox)})`);
expect(real.storeCount === 2, `two Everon stores hold a store safe (got ${real.storeCount})`);
expect(real.fencePayout === 200 && real.outpostPremiumPct === 15 && real.boatWindows === 1, "the boat crate reads the $200 fence, 15% and one weekly window");
expect(real.rentPerDay === 300, `the hideout rent is $300 a day, D4 (got ${real.rentPerDay})`);
expect(real.buyers.filter((b) => b.good.startsWith(CARTON)).length === 5, "five carton buyer rows");
expect(real.crates.some((c) => c.id === "IronBarCrate" && c.amount === 10), "the iron bar crate holds 10 bars");

// 3. The D3 recapture bonus is labelled police, and the command wires the section in.
expect(readBonusTable(root).find((b) => b.kind === "PRISON_RECAPTURE")?.role === "police", "the recapture bonus is a police bonus");
const cmd = readFileSync(join(root, "tools", "commands", "economy.mjs"), "utf8");
expect(/limitsReport/.test(cmd) && /report\.limits\b/.test(cmd), "tools/commands/economy.mjs prints the limits section and puts it in --json");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-limits-selftest: OK");
