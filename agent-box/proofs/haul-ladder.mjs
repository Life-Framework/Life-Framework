import { existsSync, readdirSync, readFileSync, statSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// The haul ladder in a real session (0.4.0 WW-8, #5274): each rung's trunk takes exactly its sacks, refuses the next
// one in words, and a load sells. One lowspec client on the GridWorld cell `slice-5274` (`tools\cli grid place`: three
// sold vehicles in a row, named HaulLadder_1 car S105, HaulLadder_2 van S1203, HaulLadder_3 truck M923A1):
//   node agent-box/session.mjs up --profile lowspec --wait
//   node agent-box/session.mjs haul-ladder [--no-sell] [--buyer <EntityName>] [--selftest]
//   node agent-box/session.mjs down
// For each rung the player gets one chain sack on the shoulder (`shouldergive <ore|crate>`), stands at the vehicle and
// presses "Load into the trunk" (LF_VehicleLoadAction) until the rung's sacks are in (car 4, van 8, truck 16, the counts
// the capacity ladder promises, LF_Capacity.conf); one more is refused with `#LF-VehicleLoad_Full` and
// `[LFDebug:VehicleLoad] offer refused on the client: the trunk is full: N of N`. The truck then takes its bed units: twelve ore
// sacks (1 unit each) through the cargo bed action reach `12/12 units`. Last, one sack goes to a buyer and the cash and the
// market sale line are read. Each step prints PASS or FAIL with the server line it read.
//
// Needs from the build:
//   - `shouldergive <kind>`: the harness verb (Feature/Carry/LF_ShoulderGiveHarness.c) that hoists one chain good through
//     the real carry rule; `itemgive` is refused by LF_CargoHaulingGate and no mine hands a sack out yet.
//   - step 4 has no end point to sell to: no recipe, market row, trader or station in the game names an ore sack, coal
//     sack or goods crate (only the trunk, the bed and feed-from-the-truck by recipe, which takes loose pieces). Run with
//     `--no-sell`; `--buyer <EntityName>` is for the day a chain sack has an end point.
const RUNGS = [
  { id: "car", entity: "HaulLadder_1", sacks: 4, kind: "ore" },
  { id: "van", entity: "HaulLadder_2", sacks: 8, kind: "ore" },
  { id: "truck", entity: "HaulLadder_3", sacks: 16, kind: "ore" },
];
const BED_UNITS = 12;
const LOAD = "LF_VehicleLoadAction";
const BED = "LF_CargoBedAction";
const SELL = "LF_TraderSellAction";

// Every server console log of the session, oldest first.
function logsOf(side) {
  const dir = join(sessionDir(), side, "logs");
  if (!existsSync(dir)) return "";
  const runs = readdirSync(dir).filter((d) => existsSync(join(dir, d, "console.log")));
  runs.sort((a, b) => statSync(join(dir, a, "console.log")).mtimeMs - statSync(join(dir, b, "console.log")).mtimeMs);
  return runs.map((d) => readFileSync(join(dir, d, "console.log"), "utf8")).join("\n");
}

// `[LFDebug:VehicleLoad] loaded <sack> into <vehicle> (<used> of <capacity>)` lines of a log slice: [{ used, capacity }].
export function loadLines(text) {
  return [...String(text).matchAll(/\[LFDebug:VehicleLoad\] loaded \S+ into \S+ \((\d+) of (\d+)\)/g)].map((m) => ({ used: Number(m[1]), capacity: Number(m[2]) }));
}

// The refusal line for a full trunk: { used, capacity } or null. A player's press is refused on their own machine first
// (`offer refused on the client`; the action greys out with `#LF-VehicleLoad_Full`), and the server's `load refused` line
// is what a request that skipped the client check logs, so both count.
export function fullRefusal(text) {
  const all = [...String(text).matchAll(/\[LFDebug:VehicleLoad\] (?:load|offer) refused(?: on the client)?: the trunk is full: (\d+) of (\d+)/g)];
  return all.length ? { used: Number(all[all.length - 1][1]), capacity: Number(all[all.length - 1][2]) } : null;
}

// The units on the bed from the last `[LFDebug:Cargo] loaded <kind> (u/12 units)` line.
export function bedUnits(text) {
  const all = [...String(text).matchAll(/\[LFDebug:Cargo\] loaded \w+ \((\d+)\/(\d+) units\)/g)];
  return all.length ? { units: Number(all[all.length - 1][1]), capacity: Number(all[all.length - 1][2]) } : null;
}

// The reason a refused action gave the player (`cannot_perform reason=<key>` in the harness reply log), or "".
export function lastReason(text) {
  const all = [...String(text).matchAll(/cannot_perform reason=(\S+)/g)];
  return all.length ? all[all.length - 1][1] : "";
}

// `[LFDebug:Market]` sale lines of a slice: how many there are.
export function saleLines(text) {
  return [...String(text).matchAll(/\[LFDebug:(?:Market|Trade|Trader)\][^\n]*\bsold\b[^\n]*/g)].map((m) => m[0]);
}

function selftest() {
  const fails = [];
  const ok = (cond, what) => {
    if (!cond) fails.push(what);
  };
  const loaded = "01:00:01 SCRIPT: [LFDebug:VehicleLoad] loaded {AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et into {E1A105BE1A000001}Prefabs/Vehicles/Wheeled/S105/EL_S105_beige.et (3 of 4)\n";
  ok(loadLines(loaded).length === 1 && loadLines(loaded)[0].used === 3 && loadLines(loaded)[0].capacity === 4, "a load line is read");
  ok(loadLines("[LFDebug:Cargo] loaded crate (2/12 units)").length === 0, "a cargo-bed line is not a trunk load");
  ok(fullRefusal("a\n[LFDebug:VehicleLoad] load refused: the trunk is full: 4 of 4\n")?.capacity === 4, "the full refusal is read");
  ok(fullRefusal("[LFDebug:VehicleLoad] load refused: the vehicle is locked") === null, "a locked refusal is not a full one");
  ok(fullRefusal("[LFDebug:VehicleLoad] offer refused on the client: the trunk is full: 8 of 8")?.used === 8, "the client-side full refusal is read");
  ok(bedUnits("[LFDebug:Cargo] loaded crate (10/12 units)\n[LFDebug:Cargo] loaded crate (12/12 units)\n")?.units === 12, "the last bed units are read");
  ok(bedUnits("nothing") === null, "no bed line, no units");
  ok(lastReason("x cannot_perform reason=#LF-VehicleLoad_Full y") === "#LF-VehicleLoad_Full", "the reason key is read");
  ok(saleLines("[LFDebug:Market] sold OreSack x1 for 60\nother").length === 1, "a sale line is read");
  ok(RUNGS.map((r) => r.sacks).join(",") === "4,8,16" && BED_UNITS === 12, "the ladder counts are the card's: 4, 8, 16 sacks and a 12-unit bed");
  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(fails.length ? "haul-ladder selftest: FAIL" : "haul-ladder selftest: PASS");
  return fails.length ? 1 : 0;
}

async function run(args) {
  if (args.includes("--selftest")) return selftest();
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const on = (spec, timeout) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout ?? 10000);
    console.log(`client 1: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 200)}`);
    return r;
  };
  const results = [];
  const step = (name, ok, detail) => {
    results.push({ name, ok });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${detail ? `: ${detail}` : ""}`);
    return ok;
  };
  const serverLog = () => logsOf("server");
  const cash = () => Number(parseState(on({ verb: "state" }).detail).cash || 0);
  const buyer = args.includes("--buyer") ? args[args.indexOf("--buyer") + 1] : "";

  arrive((n, spec, t) => on(spec, t), 1, wait);
  on({ verb: "guide", words: ["close"] });
  wait(1500);

  // 0. A sack on the shoulder, the way a player hoists one: the harness verb, then the carry reads back.
  const give = on({ verb: "shouldergive", words: ["ore"] }, 15000);
  const supply = step("0 a chain sack can be put on the shoulder (harness verb `shouldergive`)", give.status === "ok", `${give.status} ${String(give.detail).slice(0, 120)}`);
  if (!supply) return finish(results, "no sack supply: the `shouldergive` harness verb answered an error (is this build older than the verb?)");

  for (const rung of RUNGS) {
    const mark = serverLog().length;
    on({ verb: "stand", entityName: rung.entity });
    wait(2000);
    let loadedTo = 0;
    for (let n = 0; n < rung.sacks; n++) {
      on({ verb: "shouldergive", words: [rung.kind] }, 15000); // refused while a sack is already on the shoulder: harmless
      wait(600);
      const r = on({ verb: "use", className: LOAD, entityName: rung.entity }, 15000);
      wait(900);
      const lines = loadLines(serverLog().slice(mark));
      loadedTo = lines.length ? lines[lines.length - 1].used : 0;
      if (r.status !== "ok") break;
    }
    const lines = loadLines(serverLog().slice(mark));
    step(`1 the ${rung.id} takes ${rung.sacks} sacks`, loadedTo === rung.sacks && lines.every((l) => l.capacity === rung.sacks), `${loadedTo} loaded, capacity ${lines.at(-1)?.capacity ?? "?"}`);

    // The next sack is refused, in words, with the count.
    on({ verb: "shouldergive", words: [rung.kind] }, 15000);
    wait(600);
    const before = serverLog().length;
    on({ verb: "use", className: LOAD, entityName: rung.entity }, 15000);
    wait(1500);
    const said = serverLog().slice(before);
    const refusal = fullRefusal(said);
    step(`2 the ${rung.id}'s next sack is refused in words`, refusal !== null && refusal.used === rung.sacks && refusal.capacity === rung.sacks && lastReason(said) !== "", `${refusal ? `${refusal.used} of ${refusal.capacity}` : "no refusal line"}; reason=${lastReason(said) || "none"}`);
    // The refused sack stays on the shoulder; the next rung (or crate) starts with it.
  }

  // 3. The truck's bed: an ore sack is one bed unit (a crate two), so twelve sacks fill the 12-unit bed; the refused 17th sack
  // still on the shoulder is the first.
  const truck = RUNGS[2];
  const bedMark = serverLog().length;
  on({ verb: "stand", entityName: truck.entity, side: "e6" }); // the truck faces west: its tailgate (4.7 m behind the origin) is on the east, the 6 m spot is beside it
  wait(1800);
  for (let n = 0; n < BED_UNITS; n++) {
    on({ verb: "shouldergive", words: ["ore"] }, 15000);
    wait(600);
    on({ verb: "use", className: BED, entityName: truck.entity }, 15000);
    wait(1000);
  }
  const bed = bedUnits(serverLog().slice(bedMark));
  step("3 the truck's bed takes 12 units", bed !== null && bed.units === BED_UNITS && bed.capacity === BED_UNITS, bed ? `${bed.units}/${bed.capacity} units` : "no `Cargo] loaded` line");

  // 4. One load sold at a buyer: cash moves and the market says so.
  if (args.includes("--no-sell")) console.log("SKIP  4 a load is sold (--no-sell)");
  else if (!buyer) step("4 a load is sold at a buyer", false, "no buyer named (`--buyer <EntityName>`): no end point in the game takes a chain sack yet; run with --no-sell");
  else {
    on({ verb: "shouldergive", words: ["ore"] }, 15000);
    wait(600);
    on({ verb: "stand", entityName: buyer });
    wait(1500);
    const cashBefore = cash();
    const saleMark = serverLog().length;
    const sell = on({ verb: "use", className: SELL, entityName: buyer }, 15000);
    wait(1500);
    const sales = saleLines(serverLog().slice(saleMark));
    step("4 a load is sold at a buyer", sell.status === "ok" && cash() > cashBefore && sales.length > 0, `cash ${cashBefore} -> ${cash()}; ${sales[0] ?? "no sale line"}`);
  }
  return finish(results);
}

function finish(results, note) {
  const failed = results.filter((r) => !r.ok);
  if (note) console.log(`NOTE  ${note}`);
  console.log(failed.length ? `haul-ladder: FAIL (${failed.length} of ${results.length}: ${failed.map((r) => r.name).join("; ")})` : `haul-ladder: PASS (${results.length} of ${results.length})`);
  return failed.length ? 1 : 0;
}

export default {
  name: "haul-ladder",
  usage: "haul-ladder [--no-sell] [--buyer <EntityName>] [--selftest]   (GridWorld cell slice-5274, `up --profile lowspec`)",
  run: (ctx) => run(ctx?.args ?? []),
};
