// Proves the aged goods, the supply board and the north boat row of `tools\cli economy` (SC-12, #5726; D18, D19 in
// docs/roadmap/next-release-0.5.0.md "Pay ladder"). Fixtures fix the math and plant a row below its rung for each section;
// the real pack must read the cure times, the aged prices and the board's sites, and print every row on its rung.
// inputs: tools/lib/economy-aged.mjs, tools/lib/economy-supply.mjs, tools/lib/economy-crime.mjs, tools/commands/economy.mjs, addons/LF_Everon1989/Configs/Chains/LF_Chain_Moonshine_Everon1989.conf, addons/LF_Everon1989/Configs/Chains/LF_Chain_Juice_Everon1989.conf, addons/LF_Everon1989/Configs/Chains/LF_Chain_Timber_Everon1989.conf, addons/LF_Everon1989/Prefabs/Trader/LF_UniversalTrader_Everon1989.et, addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Everon1989.conf, addons/LF_Everon1989/Configs/Market/LF_Market_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/LF_BuyerPrices_Everon1989.conf, addons/LF_Everon1989/Configs/Jobs/LF_SupplyRun_Everon1989.conf, addons/LF_Everon1989/Configs/Activities/LF_Activities_Everon1989.conf, addons/LF_Everon1989/Configs/Crime/*.conf, addons/LifeFramework/Configs/Crime/*.conf, addons/LF_Everon1989/Configs/Market/*.conf, addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer
// red-proof: written before the lib was run against it; with tools/lib/economy-aged.mjs moved aside the run failed at the
// import ("Cannot find module .../economy-aged.mjs"), and with the module back the planted rows below their rung are the
// red cases: a $21 aged juice bottle on a $400 orchard line, a plank row priced at
// the plain price, a board day of $400 runs, a north boat row at 60% of the south.
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { agedSection, readAgedReadings, readChainStep } from "../lib/economy-aged.mjs";
import { boardSection, readBoardF2Pay, supplySites } from "../lib/economy-supply.mjs";
import { northBoatSection, readCrimeReadings } from "../lib/economy-crime.mjs";
import { main as economyMain } from "../commands/economy.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };

// 1. Aged goods fixtures. The plain orchard line is $480/h at $18 a bottle; $23 aged is 1.28x, $613/h.
const chains = { moonshine: { cureSeconds: 28800, batch: 64 }, juice: { cureSeconds: 7200, batch: 40 }, timber: { cureSeconds: 14400, batch: 200 } };
const readings = (over = {}) => ({
  chains,
  moonshine: { plain: 80, aged: 100 },
  juice: { plain: 18, aged: 23 },
  yard: { plain: 8, aged: 10 },
  wholesale: { plain: 6, aged: 8 },
  ...over,
});
const base = { orchard: { steady: 480 }, plankLoop: { steady: 446, plank: { unitsPerHour: 82.7, premiumSteady: 20 } }, cutPct: 35 };
const row = (s, id) => s.rows.find((r) => r.id === id);
const good = agedSection({ readings: readings(), base });
expect(row(good, "juice")?.aged === 613, `aged juice is $613/h (got ${row(good, "juice")?.aged})`);
expect(row(good, "timber")?.aged === 611, `seasoned timber is $611/h: 20 premium planks +$2, 62.7 wholesale +$2 (got ${row(good, "timber")?.aged})`);
expect(row(good, "moonshine")?.aged === 681 && row(good, "moonshine").plain === 533, `aged moonshine is $681/h clean against $533 plain (got ${row(good, "moonshine")?.aged} / ${row(good, "moonshine")?.plain})`);
expect(good.flags.length === 0, `the plan's prices flag nothing (got ${good.flags.map((f) => f.id).join(",")})`);
expect(row(good, "juice").barrels === 2 && row(good, "juice").oneBarrel === 460 && row(good, "juice").extra === 100, `juice: 2 barrels hide the 2 h cure, one barrel of 40 holds $460/h and adds $100/h (got ${row(good, "juice").barrels}, ${row(good, "juice").oneBarrel}, ${row(good, "juice").extra})`);
expect(row(good, "timber").extra === 100 && row(good, "timber").oneBarrel === 424, `timber: one stack of 200 adds $100/h (got ${row(good, "timber").extra}, ${row(good, "timber").oneBarrel})`);
expect(row(good, "moonshine").barrels === 2 && row(good, "moonshine").oneBarrel === 800 && row(good, "moonshine").extra === 99, `moonshine: 2 barrels hide the 8 h cure, one barrel of 64 holds $800/h and adds $99/h clean (got ${row(good, "moonshine").barrels}, ${row(good, "moonshine").oneBarrel}, ${row(good, "moonshine").extra})`);
expect(good.lines.some((l) => l.includes("AGED Aged juice") && l.includes("$613/h") && l.includes("2 barrels or stacks hide the 2 h cure") && l.includes("adds $100/h over plain")), "the juice line prints the rung figure, the wait and what one station adds");
// Red: the first slice's batches of 6 add $15, $9 and $3 an hour a station, and the flag names each.
// Red (#5726 follow-up): the one-player batches of #5891 (moonshine 24, timber 80) add $37 and $40 an hour, under the
// station floor now that a crate or a backed-up vehicle loads the batch; juice (40, $100) stays clear.
const carried = agedSection({ readings: readings({ chains: { ...chains, moonshine: { cureSeconds: 28800, batch: 24 }, timber: { cureSeconds: 14400, batch: 80 } } }), base });
expect(["timber", "moonshine"].every((id) => carried.flags.some((f) => f.id === `aged-station:${id}`)) && !carried.flags.some((f) => f.id === "aged-station:juice"), `the carried batches of 24 and 80 are under the station floor, juice is not (got ${carried.flags.map((f) => f.id).join(",") || "none"})`);
const tiny = agedSection({ readings: readings({ chains: { moonshine: { cureSeconds: 28800, batch: 6 }, juice: { cureSeconds: 7200, batch: 6 }, timber: { cureSeconds: 14400, batch: 6 } } }), base });
expect(["juice", "timber", "moonshine"].every((id) => tiny.flags.some((f) => f.id === `aged-station:${id}`)), `a batch of 6 is under the station floor for every good (got ${tiny.flags.map((f) => f.id).join(",") || "none"})`);
expect(row(tiny, "juice").extra === 15 && row(tiny, "moonshine").extra === 9 && row(tiny, "timber").extra === 3, `a batch of 6 adds $15, $9 and $3 an hour (got ${row(tiny, "juice").extra}, ${row(tiny, "moonshine").extra}, ${row(tiny, "timber").extra})`);

// Red: a row below its rung is flagged, for each good.
const cheapJuice = agedSection({ readings: readings({ juice: { plain: 18, aged: 21 } }), base: { ...base, orchard: { steady: 400 } } }); // 400 x 21/18 = 467
expect(cheapJuice.flags.some((f) => f.id === "aged-rung:juice"), `aged juice at $467/h is flagged under the medic cap (got ${cheapJuice.flags.map((f) => f.id).join(",") || "none"})`);
const plainPlank = agedSection({ readings: readings({ yard: { plain: 8, aged: 8 }, wholesale: { plain: 6, aged: 6 } }), base });
expect(plainPlank.flags.some((f) => f.id === "aged-rung:timber"), "a seasoned plank priced as a plain one is under the rung");
expect(plainPlank.flags.some((f) => f.id === "aged-uplift:timber"), "and off D18's uplift");
const cheapShine = agedSection({ readings: readings({ moonshine: { plain: 80, aged: 85 } }), base });
expect(row(cheapShine, "moonshine").aged < 600 && cheapShine.flags.some((f) => f.id === "aged-rung:moonshine"), `aged moonshine at $85 is under the rung (got ${row(cheapShine, "moonshine").aged})`);
const rich = agedSection({ readings: readings({ juice: { plain: 18, aged: 30 } }), base });
expect(rich.flags.some((f) => f.id === "aged-uplift:juice") && !rich.flags.some((f) => f.id === "aged-rung:juice"), "an aged price at 1.67x is off D18's uplift, not under the rung");
expect(cheapJuice.lines.some((l) => l.includes("UNDER THE MEDIC CAP")), "the under-rung line says so");

// A missing chain or price prints no figure and raises no rung flag.
const gone = agedSection({ readings: readings({ juice: { plain: null, aged: null }, chains: { ...chains, timber: null } }), base });
expect(row(gone, "juice").aged === null && row(gone, "timber").aged === null, "a missing price or chain gives no figure");
expect(gone.flags.length === 0 && gone.lines.some((l) => l.includes("NO INPUT")), "a missing input is printed, not flagged");
expect(readChainStep("m_sChainId \"x\"\n m_iCureSeconds 100\n LF_ProcessingOutput \"{1}\" {\n m_iOutputAmount 3\n }", "x")?.batch === 3, "the chain reader finds the cure and the batch");

// 2. The real pack.
const real = readAgedReadings(root);
expect(real.chains.juice?.batch === 40 && real.chains.timber?.batch === 200 && real.chains.moonshine?.batch === 64, `the real batches are 40 juice, 200 planks, 64 moonshine (got ${JSON.stringify(real.chains)})`);
expect(real.chains.moonshine?.cureSeconds === 28800 && real.chains.juice?.cureSeconds === 7200 && real.chains.timber?.cureSeconds === 14400, `the real chains cure 8 h, 2 h and 4 h (got ${JSON.stringify(real.chains)})`);
expect(real.moonshine.plain === 80 && real.moonshine.aged === 100, `the real buyer pays $80 and $100 for moonshine (got ${JSON.stringify(real.moonshine)})`);
expect(real.juice.plain === 18 && real.juice.aged === 23, `the stall trader pays $18 and $23 for juice (got ${JSON.stringify(real.juice)})`);
expect(real.yard.plain === 8 && real.yard.aged === 10, `the timber yard pays $8 and $10 for a plank (got ${JSON.stringify(real.yard)})`);
expect(real.wholesale.plain === 6 && real.wholesale.aged === 8, `the warehouse curve starts at $6 and $8 (got ${JSON.stringify(real.wholesale)})`);

// 3. The supply board. Seven sites, three a day: seven different boards, every one above the medic cap.
const sites = supplySites(join(root, "addons"));
const board = boardSection({ sites, f2Pay: 500 });
expect(sites.length === 7 && board.days.length === 7, `the pack has 7 sites and 7 boards (got ${sites.length}, ${board.days.length})`);
expect(board.days.every((d) => d.hourly > 600 && d.hourly <= 800) && board.flags.length === 0, `every real board sits in the high band (got ${board.days.map((d) => d.hourly).join(",")}; flags ${board.flags.map((f) => f.id).join(",")})`);
expect(board.days[0].ids.join() === "lighthouse_north,lighthouse_east,lighthouse_south", "day 0 posts the first three sites of the ring");
expect(board.days[2].ids.join().startsWith("outpost-north_supply-drop,lighthouse_north"), "day 2 wraps the ring");
// Red: a board day of $400 runs in 45 minutes is $533/h, under the medic cap; an F2 row over the lowest day is flagged.
const slow = boardSection({ sites: [{ id: "a", pay: 400, minutes: 45 }, { id: "b", pay: 400, minutes: 45 }, { id: "c", pay: 400, minutes: 45 }, { id: "d", pay: 520, minutes: 45 }] });
expect(slow.flags.some((f) => f.id === "supply-board:day0"), `a day of three $400 runs is flagged (got ${slow.days.map((d) => d.hourly).join(",")})`);
const promise = boardSection({ sites, f2Pay: 900 });
expect(promise.flags.some((f) => f.id === "supply-board:f2"), "an F2 row promising $900/h over the board's lowest day is flagged");
expect(boardSection({ sites: [] }).lines.length === 0, "no sites, no board");
// The F2 row promises the lowest day, not less and not more (the follow-up of #5726: it said $500 while the boards pay $705 to $740).
const f2 = readBoardF2Pay(join(root, "addons"));
expect(f2 === board.lo, `the F2 supply board row promises the lowest day, ${board.lo}/h (got ${f2})`);
expect(boardSection({ sites: sites.slice(0, 3) }).days.length === 1, "three sites post one board");

// 4. The north boat row on the crime rung: 85% of the south, each cargo over the entry floor.
const cargo = (northPrice, northClean) => [
  { id: "watches", buyer: "outpost:south:boat", price: 2400, cleanPerWindowHour: 780 },
  { id: "watches", buyer: "outpost:north:boat", price: northPrice, cleanPerWindowHour: northClean },
];
const okNorth = northBoatSection(cargo(2040, 663));
expect(okNorth.flags.length === 0 && okNorth.rows[0].share === 0.85, `north at 85% flags nothing (got ${okNorth.flags.map((f) => f.id).join(",")})`);
const lowNorth = northBoatSection(cargo(1440, 390)); // 60% and under $400/h
expect(lowNorth.flags.some((f) => f.id === "crime-boat-north:watches") && lowNorth.flags.some((f) => f.id === "crime-rung:boat-north:watches"), `a north row at 60% is off its share and under the rung (got ${lowNorth.flags.map((f) => f.id).join(",")})`);
expect(northBoatSection([]).lines.length === 0, "no cargo rows, no line");

// 5. The command prints all three sections and carries them in --json; the real pack raises no flag from them.
const runEconomy = async (args) => {
  const out = [], log = console.log;
  console.log = (...a) => out.push(a.join(" "));
  try { await economyMain(args); } finally { console.log = log; }
  return out.join("\n");
};
const text = await runEconomy([]);
expect(/^aged goods \(D18/m.test(text) && /AGED Aged juice .*\$613\/h/.test(text), "tools\\cli economy prints the aged goods");
expect(/^supply board \(three runs a day/m.test(text) && /BOARD a day pays \$1,270 to \$1,340/.test(text), "tools\\cli economy prints the supply board");
expect(/CRIME North boat row \(D19, 85%/.test(text), "tools\\cli economy prints the north boat row");
const json = JSON.parse(await runEconomy(["--json"]));
expect(json.aged?.rows?.length === 3 && json.supply?.board?.days?.length === 7 && json.boatNorth?.rows?.length === 5, "--json carries the aged rows, the board and the north boat rows");
const mine = (f) => /^(aged-|supply-board|crime-boat-north|crime-rung:boat-north)/.test(f.id);
expect(!json.flags.some(mine), `the real pack raises none of these flags (got ${json.flags.filter(mine).map((f) => f.id).join(",")})`);
expect(readCrimeReadings(root).cutPct === 35, "the wash cut the aged moonshine line uses is 35%");

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-aged-selftest: OK");
