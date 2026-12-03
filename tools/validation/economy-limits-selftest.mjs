// Proves the limits section of `tools\cli economy` (#5211, the 0.4.0 ladder sweep): the store safe, the weekly boat crate,
// the goods crates, and the daily caps of the supply run, the carton market and the hideout rent. Fixtures fix the math;
// the real pack must read the store_box row, the two Everon stores, the $230 boat crate, the $1,750 supply day, the
// 24-carton market and the $300 rent (D4), and the duty section must label the D3 recapture bonus as police. After the
// lead's decisions of 2026-11-30 (#5211) the real pack reads the $500 store safe bag, the $1,500 boat crate on the south
// boat row, the per-hauler supply day and the 38-carton market, none of them flagged.
// red-proof (#5211): 2026-11-30 against the lib before the decisions it printed 6 FAIL lines, among them "FAIL the boat
// row, not the crate row, prices the boat crate (got 260 from undefined)" and "FAIL a per-hauler supply day is not a
// server cap and is not flagged"; on the old $120 pack row "FAIL the pack store_box row is $500 a bag".
// inputs: tools/lib/economy-limits.mjs, tools/lib/economy-duty.mjs, tools/commands/economy.mjs, tools/validation/economy-limits-selftest.mjs, addons/LifeFramework/Scripts/Game/Feature/Jobs/LF_SupplyRun.c, addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_BoatContact_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Outposts_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Bars_Everon1989.conf, addons/LifeFramework/Scripts/Game/Feature/Organizations/LF_OrgConfig.c, addons/LifeFramework/Scripts/Game/Feature/Crime/LF_Contraband.c, addons/LF_Everon1989/Configs/Crime/*.conf, addons/LifeFramework/Configs/Crime/*.conf, addons/LF_Everon1989/Configs/Market/*.conf, addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer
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

// 1b. The lead's decisions (#5211, 2026-11-30): a boat row on its own purse prices the boat crate, not the convoy crate
//     row beside it; a per-hauler supply day is no server cap and raises no flag.
const CRATE = "{968892A9535FE6A4}Prefabs/Items/Contraband/LF_ContrabandCrate.et";
const boatFixture = { ...fixture, buyers: [...fixture.buyers, { buyer: "outpost:south", good: CRATE, price: 260, cap: 6, periodHours: 24 }, { buyer: "outpost:south:boat", good: CRATE, price: 1500, cap: 1, periodHours: 24 }] };
const boat = limitsSection(boatFixture, ctx);
expect(boat.rows.boatCrate?.price === 1500 && boat.rows.boatCrate?.buyer === "outpost:south:boat", `the boat row, not the crate row, prices the boat crate (got ${boat.rows.boatCrate?.price} from ${boat.rows.boatCrate?.buyer})`);
expect(boat.rows.boatCrate?.cleanPerWindowHour === 488 && !boat.flags.some((f) => f.id === "limit:boat-crate"), `a $1,500 boat crate clears $488/h over its window and is not flagged (got ${boat.rows.boatCrate?.cleanPerWindowHour})`);
const crateOnly = limitsSection({ ...fixture, buyers: [...fixture.buyers, { buyer: "outpost:south", good: CRATE, price: 260, cap: 6, periodHours: 24 }] }, ctx);
expect(crateOnly.rows.boatCrate?.price === 260, `with no boat row the outpost crate row prices it (got ${crateOnly.rows.boatCrate?.price})`);
const hauler = limitsSection({ ...fixture, supplyPerHauler: true }, ctx);
expect(hauler.rows.supplyDay?.perHauler === true && hauler.rows.supplyDay?.heliDays === 14 && !hauler.flags.some((f) => f.id === "limit:supply-day"), `a per-hauler supply day is not a server cap and is not flagged (got ${JSON.stringify(hauler.rows.supplyDay)})`);
expect(hauler.lines.some((l) => l.includes("for each hauler")), "the per-hauler supply day says so");

// 1c. Cargo rows (#5725): each cargo is its own row, flagged on its own, the summary is the mean.
const CARGO_A = "{4B7E19C2D5A83F60}Prefabs/Items/Contraband/LF_BoatCrate_Cigarettes.et";
const CARGO_B = "{69C2E1B5A4D07F38}Prefabs/Items/Contraband/LF_BoatCrate_Watches.et";
const cargoFixture = { ...fixture, boatCargo: [{ id: "cigarettes", guid: "{4B7E19C2D5A83F60}" }, { id: "watches", guid: "{69C2E1B5A4D07F38}" }], buyers: [...fixture.buyers, { buyer: "outpost:south:boat", good: CARGO_A, price: 900, cap: 1, periodHours: 24 }, { buyer: "outpost:south:boat", good: CARGO_B, price: 2400, cap: 1, periodHours: 24 }] };
const cargo = limitsSection(cargoFixture, ctx);
expect(cargo.rows.boatCargo?.length === 2 && cargo.rows.boatCrate?.price === 1650 && cargo.rows.boatCrate?.min === 900 && cargo.rows.boatCrate?.max === 2400, `two cargos of $900 and $2,400 mean $1,650 (got ${JSON.stringify(cargo.rows.boatCrate)})`);
expect(cargo.flags.some((f) => f.id === "limit:boat-crate:outpost:south:boat:cigarettes") && !cargo.flags.some((f) => f.id.endsWith(":watches")), "a $900 cargo is flagged under the entry rung on its own, the $2,400 one is not");

// 2. The real pack.
const real = readLimitReadings(root);
expect(real.storeBox?.cashPerBag === 500 && real.storeBox?.cooldownSeconds === 2700, `the pack store_box row is $500 a bag (#5211), 45 min (got ${JSON.stringify(real.storeBox)})`);
expect(real.storeCount === 2, `two Everon stores hold a store safe (got ${real.storeCount})`);
expect(real.fencePayout === 200 && real.outpostPremiumPct === 15 && real.boatWindows === 1, "the boat crate reads the $200 fence, 15% and one weekly window");
expect(real.rentPerDay === 300, `the hideout rent is $300 a day, D4 (got ${real.rentPerDay})`);
expect(real.buyers.filter((b) => b.good.startsWith(CARTON)).length === 5, "five carton buyer rows");
expect(real.crates.some((c) => c.id === "IronBarCrate" && c.amount === 10), "the iron bar crate holds 10 bars");
expect(real.supplyPerHauler === true, "LF_SupplyRun keys its day book by hauler (#5211)");
const realSection = limitsSection(real, { ...ctx, supplySites: [] });
expect(realSection.rows.storeSafe?.perJob === 500 && !realSection.flags.some((f) => f.id === "limit:store-safe"), `the real store safe ($500 a bag) clears the entry rung (got ${JSON.stringify(realSection.rows.storeSafe)})`);
expect(real.boatCargo?.length === 5, `the pack boat table names five cargo crates (got ${real.boatCargo?.length})`);
expect(realSection.rows.boatCargo?.length === 10 && realSection.rows.boatCargo.filter((c) => c.buyer === "outpost:south:boat").map((c) => c.price).join() === "1500,1600,1800,2000,2400", `the real boat cargos have their own south price, ${JSON.stringify(realSection.rows.boatCargo?.filter((c) => c.buyer === "outpost:south:boat"))}`);
expect(realSection.rows.boatCrate?.min === 1500 && realSection.rows.boatCrate?.max === 2400 && realSection.rows.boatCrate?.buyer === "outpost:south:boat" && !realSection.flags.some((f) => f.id.startsWith("limit:boat-crate")), `the real boat crate is a cargo of $1,500 to $2,400 at the south and no cargo is under the entry rung (got ${JSON.stringify(realSection.rows.boatCrate)})`);
expect(realSection.rows.cartonMarket?.cartonsPerDay === 38 && !realSection.flags.some((f) => f.id === "limit:cartons"), `the real carton buyers take 38 a day, more than two 16-carton runs (got ${realSection.rows.cartonMarket?.cartonsPerDay})`);

// 3. The D3 recapture bonus is labelled police, and the command wires the section in.
expect(readBonusTable(root).find((b) => b.kind === "PRISON_RECAPTURE")?.role === "police", "the recapture bonus is a police bonus");
const cmd = readFileSync(join(root, "tools", "commands", "economy.mjs"), "utf8");
expect(/limitsReport/.test(cmd) && /report\.limits\b/.test(cmd), "tools/commands/economy.mjs prints the limits section and puts it in --json");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-limits-selftest: OK");
