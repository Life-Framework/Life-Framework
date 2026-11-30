import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import { extname, join } from "node:path";
import { ROOT } from "../session.mjs";
import { openKit } from "./_island-kit.mjs";
import { LOT, LOT_PAD, driveAndFollow, enterWhenThere, kv, openShutGate, yes } from "./drive-proof.mjs";
import { roadEndOf } from "./drive-night-tour.mjs";
import { planOf } from "./drive-long-proof.mjs";

// The coal run, end to end on the island (#5397): a coal sack filled at the East Rise coal face, shouldered, loaded into the
// trunk of a car, the car driven by road to the power plant, the sack taken out of the trunk and sold, the sale line and the
// cash read. One client on `up --mission island --profile full --hold 25`:
//   node agent-box/session.mjs coal-run-live [--buy] [--mine] [--no-sell] [--selftest]
// Steps (PASS or FAIL each, every verdict reads a server `[LFDebug:...]` line or the client's own state):
//   0 a car is bought at the Saint-Philippe lot and the character sits at its wheel
//   1 the car is driven by road to the East Rise coal face
//   2 ten coal lumps are in the pack (`coalgive 10`, or `--mine`: real pickaxe swings) and "Fill a sack with 10 Coal Lump"
//     (LF_SackFillAction at the rock) puts one coal sack on the shoulder: `[LFDebug:HaulSack] filled ...CoalSack.et`
//   3 "Load into the trunk" (LF_VehicleLoadAction) at the car: `[LFDebug:VehicleLoad] loaded ...CoalSack.et ... (1 of N)`
//   4 the loaded car is driven by road to the power plant coal yard
//   5 "Take a sack from the trunk" (LF_VehicleUnloadAction): the sack is on the shoulder again
//   6 "Sell all" at the buyer (LF_TraderSellAction__1: the harness counts shown rows, "Sell 1 coal" is __0 and sells ONE piece off the sack, the rest stays loose): `[LFDebug:Trader] sold ...CoalLump.et x10 ... to power_plant`
//     and the cash goes up by the lumps' price
// Pictures (copied to tmp/coal-run-pics/): the sack on the shoulder at the rock, the loaded trunk, the loaded car at the yard,
// and the sale (the toast and the cash).
const ROCK = "Fit_eastrise_mine_mine_ore_2";
const ROCK_AT = [6681.3, 148.933, 7929.6];
const EAST_RISE = [6684, 7915];
const BUYER = "Fit_powerplant_buyer_coal_buyer";
const BUYER_AT = [5872, 9801];
const COAL_LUMP = "CoalLump";
const SACK = "CoalSack";
const PICKS = join(ROOT, "tmp", "coal-run-pics");

// `[LFDebug:HaulSack] filled <sack> with <content> x<n> ...`: { sack, content, n } of the last one, or null.
export function filledLine(text) {
  const all = [...String(text).matchAll(/\[LFDebug:HaulSack\] filled (\S+) with (\S+) x(\d+)/g)];
  const m = all[all.length - 1];
  return m ? { sack: m[1], content: m[2], n: Number(m[3]) } : null;
}

// `[LFDebug:VehicleLoad] loaded <sack> into <vehicle> (<used> of <capacity>)`: { sack, vehicle, used, capacity } of the last one.
export function loadedLine(text) {
  const all = [...String(text).matchAll(/\[LFDebug:VehicleLoad\] loaded (\S+) into (\S+) \((\d+) of (\d+)\)/g)];
  const m = all[all.length - 1];
  return m ? { sack: m[1], vehicle: m[2], used: Number(m[3]), capacity: Number(m[4]) } : null;
}

// `[LFDebug:Trader] sold <prefab> x<units> of <out> to <buyer> for <pay> (refused <r>, ...)`: the last one, or null.
export function soldLine(text) {
  const all = [...String(text).matchAll(/\[LFDebug:Trader\] sold (\S+) x(\d+) of (\d+) to (\S+) for (\d+) \(refused (\d+)/g)];
  const m = all[all.length - 1];
  return m ? { prefab: m[1], units: Number(m[2]), of: Number(m[3]), buyer: m[4], pay: Number(m[5]), refused: Number(m[6]), line: m[0] } : null;
}

function selftest() {
  const f = [];
  const fill = filledLine("01:00:00 SCRIPT: [LFDebug:HaulSack] filled {1}Prefabs/Items/Haul/LF_CoalSack.et with {C2AE9B7E62F0369F}Prefabs/Resources/Mining/CoalLump.et x10 (fills 1)\n");
  if (!fill || fill.n !== 10 || !/CoalSack/.test(fill.sack)) f.push("filledLine");
  const load = loadedLine("[LFDebug:VehicleLoad] loaded {1}Prefabs/Items/Haul/LF_CoalSack.et into {2}Prefabs/Vehicles/S105.et (1 of 4)\n");
  if (!load || load.used !== 1 || load.capacity !== 4) f.push("loadedLine");
  const sold = soldLine("[LFDebug:Trader] sold {C2AE9B7E62F0369F}Prefabs/Resources/Mining/CoalLump.et x10 of 10 to power_plant for 70 (refused 0, untrusted=0)\n");
  if (!sold || sold.units !== 10 || sold.buyer !== "power_plant" || sold.pay !== 70) f.push("soldLine");
  if (soldLine("nothing") !== null || filledLine("") !== null || loadedLine("x") !== null) f.push("no line, no match");
  for (const x of f) console.log(`FAIL  ${x}`);
  console.log(f.length ? "coal-run-live selftest: FAIL" : "coal-run-live selftest: PASS");
  return f.length ? 1 : 0;
}

async function run(args) {
  if (args.includes("--selftest")) return selftest();
  const k = await openKit("coal-run-live");
  const { h, on, wait, step, state, cash, carried, serverLog } = k;
  mkdirSync(PICKS, { recursive: true });
  const legs = [];
  const veh = () => kv(on({ verb: "vehicle", words: ["state"] }).detail);
  const carAt = () => {
    const v = veh();
    const p = String(v.pos ?? "").split(",").map(Number);
    if (v.seat === "pilot" && p.length === 3) return p;
    const q = String(state().parkedat ?? "").split(",").map(Number);
    return q.length === 3 && q.every(Number.isFinite) ? q : null;
  };
  // A picture of the client's screen or of the world from a point, copied under a name that says what it shows.
  const pic = (name, spec) => {
    const r = on(spec ?? { verb: "capture", mode: "ui", name: `cr_${name}` }, 40000);
    wait(1200);
    const src = h.resolveCapture(r.detail);
    if (src && existsSync(src)) {
      const to = join(PICKS, `${name}${extname(src).toLowerCase() || ".bmp"}`);
      copyFileSync(src, to);
      console.log(`PICTURE ${to}`);
      return to;
    }
    console.log(`PICTURE-MISSING ${name} (${r.status} ${String(r.detail).slice(0, 120)})`);
    return "";
  };
  const world = (name, [x, y, z], ox, oy, oz) => on({ verb: "capture", mode: "world", name, x, y, z, ox, oy, oz, hour: 11 }, 40000);

  // Seat at the wheel of the owned car, unlocking it from beside a door when the server puts the driver out.
  const seated = () => {
    if (veh().seat === "pilot") return true;
    const p = carAt();
    if (!p) return false;
    for (let n = 0; n < 9; n++) {
      if (n > 0) {
        const a = ((n - 1) * Math.PI) / 4;
        world("cr_door", p, Number((3 * Math.cos(a)).toFixed(2)), 0.3, Number((3 * Math.sin(a)).toFixed(2)));
        wait(1200);
        on({ verb: "use", className: "LF_VehicleLockAction" }, 10000);
        wait(1300);
      }
      on({ verb: "vehicle", words: ["enter", "driver", `at=${p[0]},${p[2]}`, "r=25"] }, 15000);
      wait(2500);
      if (veh().seat === "pilot") return true;
    }
    return false;
  };
  // One driven leg by road to the road's end near `goal`, a shut gate opened as a player does, then out of the car.
  const driveLeg = (label, goal, near = goal, speed = 55) => {
    const plan = on({ verb: "drive", words: ["plan", goal.join(","), `near=${near.join(",")}`] }, 60000);
    const end = roadEndOf(plan.detail, goal);
    const pl = planOf(plan.detail);
    console.log(`PLAN ${label}: ${pl ? `${pl.route} m by road, ${pl.straight} m straight` : String(plan.detail).slice(0, 120)}; end ${end.join(",")}`);
    let last = { status: "not_started" };
    for (let attempt = 0; attempt < 4; attempt++) {
      const r = driveAndFollow(on, wait, ["road", end.join(","), `speed=${speed}`, "timeout=900", "tol=10", "mode=input"], { label, maxMs: 930000 });
      last = { ...r.end, started: r.started };
      if (r.started.status !== "ok" || !/shut_door/.test(last.why ?? "")) break;
      const at = String(veh().pos ?? "").split(",").map(Number);
      const gate = openShutGate(on, wait, at);
      console.log(`GATE ${label}: ${gate.doors} door(s), opened ${gate.opened || "none"}, back at the wheel ${gate.entered}`);
      if (!gate.opened || !gate.entered) break;
    }
    const leg = { label, status: last.status, driven: parseFloat(last.driven ?? "0"), time: parseFloat(last.time ?? "0"), err: last.err, why: last.why };
    legs.push(leg);
    console.log(`LEG ${label}: ${leg.status} ${leg.driven} m in ${leg.time} s game time, err ${leg.err} m${leg.why ? `, why ${leg.why}` : ""}`);
    on({ verb: "vehicle", words: ["stop"] });
    wait(1500);
    return leg;
  };
  const reached = (leg) => /^(arrived|close)$/.test(String(leg.status));
  const leave = () => {
    on({ verb: "vehicle", words: ["stop"] });
    wait(1000);
    const out = on({ verb: "vehicle", words: ["exit", "force"] }, 10000);
    wait(1800);
    return out;
  };
  // Stand beside the car at a ring point, run `action` (the real user action on the vehicle) and read the server's answer.
  const atCar = (action, okRe, mark0) => {
    const p = carAt();
    if (!p) return false;
    const pts = [];
    for (const r of [2.6, 3.4, 4.2]) for (let d = 0; d < 360; d += 45) pts.push([Number((r * Math.cos((d * Math.PI) / 180)).toFixed(2)), Number((r * Math.sin((d * Math.PI) / 180)).toFixed(2))]);
    for (const [ox, oz] of pts) {
      world("cr_beside", p, ox, 0.4, oz);
      wait(1200);
      // A car set down or left by the driver stands locked: the player unlocks it (the lock row) before the trunk takes a sack.
      if (/lock=1/.test(String(on({ verb: "seen", words: ["14"] }).detail).split("|")[0] ?? "")) {
        on({ verb: "use", className: "LF_VehicleLockAction" }, 10000);
        wait(1300);
      }
      const mark = serverLog().length;
      const r = on({ verb: "use", className: action }, 15000);
      wait(1300);
      if (r.status === "ok" && okRe.test(serverLog().slice(mark))) return { ox, oz };
    }
    return false;
  };

  // ---- 0. a car, and the money to buy it -----------------------------------------------------------------------
  let st = state();
  if (args.includes("--buy") || !st.parked || st.parked === "none") {
    on({ verb: "checkpoint", words: ["10"] }, 20000);
    wait(3000);
    on({ verb: "licence", name: "DRIVING_LICENCE" }, 10000);
    wait(1000);
    on({ verb: "stand", entityName: LOT });
    wait(2000);
    on({ verb: "use", className: "LF_VehicleBuyAction", entityName: LOT }, 10000);
    wait(2000);
    const widget = /Car\d+_Action/.exec(String(on({ verb: "ui" }).detail))?.[0] ?? "Car0_Action";
    on({ verb: "click", widget });
    wait(4000);
    on({ verb: "click", widget: "LotClose" });
    wait(1000);
    st = state();
  }
  const bought = !!st.parked && st.parked !== "none";
  const enter = bought ? enterWhenThere(on, wait, LOT_PAD, 6) : { status: "no_car" };
  wait(1500);
  const sit = bought ? (veh().seat === "pilot" || seated()) : false;
  const v0 = veh();
  step("0 a car is bought at the lot and the character sits at its wheel as its owner", bought && sit && yes(v0.owner), `parked=${st.parked} enter=${enter.status} seat=${v0.seat} owner=${v0.owner} veh=${v0.veh}`);
  if (!bought || !sit) return k.finish();
  const carName = String(v0.veh ?? "");

  // ---- 1. by road to the coal face -----------------------------------------------------------------------------
  on({ verb: "time", hour: 11.0 }, 15000);
  const skipEast = args.includes("--skip-east");
  const there = skipEast ? { status: "skipped", driven: 0, time: 0 } : driveLeg("lot_to_east_rise", ROCK_AT.filter((_, i) => i !== 1), EAST_RISE);
  if (skipEast) console.log("SKIP  1 the drive lot -> East Rise (--skip-east): the car is set down at the rock with parkat; the drive is its own proof (drive-night-tour leg 2)");
  else step("1 the car is driven by road to the East Rise coal face", reached(there) && there.driven > 1500, `${there.status} ${there.driven} m in ${there.time} s, ${there.err} m from the road end`);
  leave();
  if (!reached(there)) {
    // The drive ended short (stuck or out of budget): set the car down beside the rock so the haul itself is proved; step 1 stays FAIL.
    const re = on({ verb: "parkat", words: [ROCK, "8"] }, 15000);
    wait(2500);
    console.log(`RESTAGE the drive to the coal face ended ${there.status} (${there.why ?? "no reason"}) at ${veh().pos ?? "?"}; parkat ${ROCK} -> ${re.status} ${String(re.detail).slice(0, 80)}`);
  }
  const parkedAt = carAt();

  // ---- 2. ten lumps, the sack at the rock ------------------------------------------------------------------------
  const lumpsBase = carried(COAL_LUMP);
  const fillMark = serverLog().length;
  if (args.includes("--mine")) console.log("NOTE  --mine: swing a pickaxe with iron-chain-proof for real pieces; this proof uses the dev verb for the lumps");
  // --resume: a sack from an earlier run of this session is still on the shoulder; its `filled` line is in the session's logs.
  if (args.includes("--resume") && carried(SACK) > 0) {
    const was = filledLine(serverLog());
    step("2 (resumed) a coal sack of 10 from the earlier run is on the shoulder", !!was && was.n === 10 && /CoalSack/.test(was.sack), was ? `${was.sack} x${was.n}` : "no `HaulSack] filled` line in the session");
  } else {
    on({ verb: "coalgive", words: ["10"] }, 10000);
    for (let i = 0; i < 10 && carried(COAL_LUMP) < lumpsBase + 10; i++) wait(1000);
    step("2a ten coal lumps are in the pack", carried(COAL_LUMP) >= lumpsBase + 10, `CoalLump=${carried(COAL_LUMP)}`);
    on({ verb: "stand", entityName: ROCK });
    wait(2000);
    const look = on({ verb: "look" }, 10000);
    console.log(`at the rock: ${String(look.detail).slice(0, 200)}`);
    const fill = on({ verb: "use", className: "LF_SackFillAction", entityName: ROCK }, 15000);
    wait(1500);
    const filled = filledLine(serverLog().slice(fillMark));
    const lumpsAfter = carried(COAL_LUMP);
    const onShoulder = carried(SACK);
    step("2b the rock fills a coal sack of 10 and puts it on the shoulder", fill.status === "ok" && !!filled && filled.n === 10 && /CoalSack/.test(filled.sack) && lumpsAfter === lumpsBase, `${fill.status} ${filled ? `${filled.sack} x${filled.n}` : "no `HaulSack] filled` line"}; loose lumps ${lumpsAfter}, sack carried=${onShoulder}`);
  }
  pic("1_sack_on_the_shoulder_at_the_coal_face");

  // ---- 3. into the trunk ---------------------------------------------------------------------------------------
  const loadMark = serverLog().length;
  const loadedAt = atCar("LF_VehicleLoadAction", /\[LFDebug:VehicleLoad\] loaded/);
  const load = loadedLine(serverLog().slice(loadMark));
  step("3 the sack is loaded into the car's trunk (Load into the trunk)", !!loadedAt && !!load && /CoalSack/.test(load.sack) && load.used === 1, load ? `${load.sack} into ${load.vehicle} (${load.used} of ${load.capacity}) from offset ${loadedAt.ox},${loadedAt.oz}` : "no `VehicleLoad] loaded` line (no standing point round the car loaded it)");
  if (loadedAt && parkedAt) {
    // The loaded trunk, from behind the car.
    pic("2_loaded_trunk_ui");
    world("cr_trunk", parkedAt, loadedAt.ox, 1.2, loadedAt.oz);
    pic("2_loaded_trunk_world", { verb: "capture", mode: "world", name: "cr_trunk_view", x: parkedAt[0], y: parkedAt[1], z: parkedAt[2], ox: loadedAt.ox, oy: 1.4, oz: loadedAt.oz, hour: 11 });
  }
  step("3b the shoulder is free again", carried(SACK) === 0, `CoalSack carried=${carried(SACK)}`);

  // ---- 4. by road to the power plant ------------------------------------------------------------------------------
  const entered = seated();
  const skipDrive = args.includes("--skip-drive");
  const toPlant = skipDrive ? { status: "skipped", driven: 0, time: 0 } : entered ? driveLeg("east_rise_to_power_plant", BUYER_AT, BUYER_AT, 55) : { status: "not_seated", driven: 0, time: 0, err: "?" };
  if (skipDrive) {
    leave();
    const re = on({ verb: "parkat", words: [BUYER, "8"] }, 15000);
    wait(2500);
    console.log(`SKIP  4 the drive to the power plant (--skip-drive): the loaded car is set down at the coal yard with parkat -> ${re.status}`);
  } else step("4 the loaded car is driven by road to the power plant coal yard", entered && reached(toPlant) && toPlant.driven > 1500, `${toPlant.status} ${toPlant.driven} m in ${toPlant.time} s, ${toPlant.err} m from the road end`);
  leave();
  const yardCar = carAt();
  if (yardCar) world("cr_yard", yardCar, 5, 1.6, 5);
  pic("3_loaded_car_at_the_power_plant");

  // ---- 5. out of the trunk, onto the shoulder ----------------------------------------------------------------------
  const takeMark = serverLog().length;
  const tookAt = atCar("LF_VehicleUnloadAction", /\[LFDebug:HaulSack\] took/);
  step("5 the sack is taken out of the trunk onto the shoulder (Take a sack from the trunk)", !!tookAt && carried(SACK) > 0, `${tookAt ? `from offset ${tookAt.ox},${tookAt.oz}` : "no `HaulSack] took` line"}; sack carried=${carried(SACK)}; ${(/\[LFDebug:HaulSack\][^\n]*took[^\n]*/.exec(serverLog().slice(takeMark)) ?? [""])[0]}`);

  // ---- 6. the sale ------------------------------------------------------------------------------------------------
  if (args.includes("--no-sell")) {
    console.log("SKIP  6 the sack is sold (--no-sell)");
    return k.finish();
  }
  on({ verb: "stand", entityName: BUYER });
  wait(2000);
  console.log(`at the buyer: ${String(on({ verb: "look" }, 10000).detail).slice(0, 220)}`);
  const cashBefore = cash();
  const saleMark = serverLog().length;
  const sell = on({ verb: "use", className: "LF_TraderSellAction__1", entityName: BUYER }, 15000);
  wait(2000);
  const sale = soldLine(serverLog().slice(saleMark));
  const cashAfter = cash();
  pic("4_the_sale");
  step("6 the sack is sold to the power plant: the sale line and the cash", sell.status === "ok" && !!sale && sale.units === 10 && sale.buyer === "power_plant" && sale.pay > 0 && cashAfter - cashBefore === sale.pay, `cash ${cashBefore} -> ${cashAfter} (+${cashAfter - cashBefore}); ${sale ? sale.line : "no `Trader] sold` line"}; sack carried=${carried(SACK)}`);
  console.log(`RUN  coal run (${carName}): ${legs.map((l) => `${l.label} ${l.status} ${l.driven.toFixed(0)} m ${l.time.toFixed(0)} s`).join(", ")}; sold ${sale ? `${sale.units} lumps for $${sale.pay} ($${(sale.pay / Math.max(sale.units, 1)).toFixed(1)} a lump)` : "nothing"}`);
  return k.finish();
}

export default {
  name: "coal-run-live",
  usage: "coal-run-live [--buy] [--no-sell] [--selftest]   (on `up --mission island --profile full --hold 25`, one client; buys a car, fills a coal sack at East Rise, drives it to the power plant, sells it)",
  run: (ctx) => run(ctx?.args ?? []),
};
