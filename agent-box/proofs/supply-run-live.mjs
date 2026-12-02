import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import { extname, join } from "node:path";
import { ROOT } from "../session.mjs";
import { openKit, toastOf } from "./_island-kit.mjs";

// The lighthouse supply run, live on the island (#5301, #5299): a Hauling 15 player takes a crate at the airfield depot and
// hands it in at a lighthouse's drop spot; the first crate of the day pays its site row once, a second one the same day is
// refused in words; then each of the other three lighthouses takes its crate. One client on
// `up --mission island --profile full --hold 25`:
//   node agent-box/session.mjs supply-run-live [--only north] [--selftest]
// The character is placed with `stand` (the harness teleport), so the legs between the depot and the lighthouses are not
// flown or driven here: the heli and drive proofs own those. Every verdict reads a server `[LFDebug:SupplyRun]` line.
// Pictures (copied to tmp/supply-run-pics/): the depot board from both sides, the toast after the take, the pay and the refusal.
const DEPOT = "Fit_lighthouse_depot_depot_pallet";
const DEPOT_BOARD_AT = [4917.4, 28.594, 11728.6];
const DROPS = ["north", "south", "west", "east"];
const DROP_AT = { north: [6733, 4.25, 9616], south: [6095, 4.469, 3381], west: [3920, 7.25, 10771], east: [11392, 69.391, 11167] };
const PAY = { north: 430, east: 390, south: 450, west: 480 };
const PICKS = join(ROOT, "tmp", "supply-run-pics");

// `[LFDebug:SupplyRun] <uid> delivered the crate to lighthouse_<slot>: $<pay>`: { slot, pay } of the last one, or null.
export function deliveredLine(text) {
  const all = [...String(text).matchAll(/\[LFDebug:SupplyRun\] \S+ delivered the crate to lighthouse_(\w+): [^\d\n]*([\d,]+)/g)];
  const m = all[all.length - 1];
  return m ? { slot: m[1], pay: Number(m[2].replace(/,/g, "")) } : null;
}

function selftest() {
  const d = deliveredLine("12:00:01 SCRIPT: [LFDebug:SupplyRun] abc-123 delivered the crate to lighthouse_north: $430\n");
  const bad = !d || d.slot !== "north" || d.pay !== 430 || deliveredLine("nothing") !== null;
  console.log(bad ? "supply-run-live selftest: FAIL" : "supply-run-live selftest: PASS");
  return bad ? 1 : 0;
}

async function run(args) {
  if (args.includes("--selftest")) return selftest();
  const only = args.includes("--only") ? args[args.indexOf("--only") + 1] : "";
  const k = await openKit("supply-run-live");
  const { h, on, wait, step, state, cash, carried, serverLog } = k;
  mkdirSync(PICKS, { recursive: true });
  const pic = (name, spec) => {
    const r = on(spec ?? { verb: "capture", mode: "ui", name: `sr_${name}` }, 40000);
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
  const boardShot = (name, oz) => {
    const [x, y, z] = DEPOT_BOARD_AT;
    return pic(name, { verb: "capture", mode: "world", name: `sr_${name}`, x, y, z, ox: 0, oy: 1.4, oz, hour: 11 });
  };
  const crates = () => carried("GoodsCrate");
  const take = () => {
    on({ verb: "stand", entityName: DEPOT });
    wait(2000);
    const mark = serverLog().length;
    const r = on({ verb: "use", className: "LF_SupplyRunTakeAction", entityName: DEPOT }, 15000);
    wait(1800);
    return { r, took: /\[LFDebug:SupplyRun\][^\n]*took a supply crate/.test(serverLog().slice(mark)), tail: serverLog().slice(mark) };
  };
  const handIn = (slot) => {
    const pallet = `Fit_lighthouse_${slot}_drop_pallet`;
    on({ verb: "stand", entityName: pallet });
    wait(2000);
    // `stand` settles a body on the terrain under a breakwater (north: y -5, 9 m under the pallet, out of reach); a world
    // capture puts it on the rocks beside the pallet, where a player would stand.
    const py = Number(state().pos?.split(",")[1]);
    if (!(py > DROP_AT[slot][1] - 3)) {
      const [x, y, z] = DROP_AT[slot];
      console.log(`NOTE  stand left the body at y ${py}, the pallet is at ${y}: placed beside it with a world capture`);
      on({ verb: "capture", mode: "world", name: `sr_at_${slot}`, x, y, z, ox: 0, oy: 0.5, oz: 1.5, hour: 11 }, 40000);
      wait(2000);
    }
    const before = cash();
    const mark = serverLog().length;
    const r = on({ verb: "use", className: "LF_SupplyRunDeliverAction", entityName: pallet }, 15000);
    wait(1800);
    const log = serverLog().slice(mark);
    return { r, before, after: cash(), done: deliveredLine(log), served: new RegExp(`delivery refused: lighthouse_${slot} already has \\S+'s crate`).test(log), log };
  };

  // ---- 0. Hauling 15 ---------------------------------------------------------------------------------------------
  const lv = on({ verb: "levelset", words: ["DELIVERY", "15"] }, 15000);
  wait(1500);
  step("0 the player is a level 15 hauler (levelset DELIVERY 15)", lv.status === "ok", String(lv.detail).slice(0, 120));

  // ---- 1. the depot ------------------------------------------------------------------------------------------------
  on({ verb: "stand", entityName: DEPOT });
  wait(2000);
  console.log(`at the depot: ${String(on({ verb: "look" }, 10000).detail).slice(0, 220)}`);
  boardShot("1_depot_board_front", 2.5);
  boardShot("1_depot_board_back", -2.5);
  const t1 = take();
  step("1 \"Take a supply crate\" at the depot puts a crate on the shoulder", t1.r.status === "ok" && t1.took && crates() > 0, `${t1.r.status}; crate carried=${crates()}; toast=${toastOf(on({ verb: "seen", words: ["4"] }).detail)}`);
  pic("2_took_the_crate");

  // ---- 2. the first lighthouse: pay once, refuse the second -----------------------------------------------------
  const first = only || "north";
  const a = handIn(first);
  step(`2 the crate handed in at the ${first} lighthouse pays its site row once`, a.r.status === "ok" && !!a.done && a.done.slot === first && a.done.pay === PAY[first] && a.after - a.before === PAY[first] && crates() === 0, `cash ${a.before} -> ${a.after} (+${a.after - a.before}); ${a.done ? `delivered ${a.done.slot} $${a.done.pay}` : "no delivered line"}; crate carried=${crates()}`);
  pic("3_paid");
  const t2 = take();
  const b = handIn(first);
  const toast = toastOf(on({ verb: "seen", words: ["4"] }).detail);
  step(`3 a second crate at the ${first} lighthouse the same day is refused in words and the cash does not move`, t2.took && b.served && b.after === b.before && crates() > 0, `took=${t2.took} served-line=${b.served} cash ${b.before} -> ${b.after}; crate still carried=${crates()}; toast=${toast}`);
  pic("4_refused_second_crate");

  // ---- 3. every other lighthouse takes its crate ----------------------------------------------------------------
  if (!only) {
    let held = crates() > 0;
    for (const slot of DROPS.filter((s) => s !== first)) {
      if (!held) held = take().took;
      const c = handIn(slot);
      step(`4 the ${slot} lighthouse takes its crate and pays $${PAY[slot]}`, !!c.done && c.done.slot === slot && c.done.pay === PAY[slot] && c.after - c.before === PAY[slot], `cash ${c.before} -> ${c.after}; ${c.done ? `delivered ${c.done.slot} $${c.done.pay}` : "no delivered line"}`);
      held = crates() > 0;
      if (slot === DROPS.filter((s) => s !== first)[0]) pic(`5_${slot}_paid`);
    }
  }
  console.log(`state at the end: ${JSON.stringify(state()).slice(0, 200)}`);
  return k.finish();
}

export default {
  name: "supply-run-live",
  usage: "supply-run-live [--only <slot>] [--selftest]   (on `up --mission island --profile full --hold 25`, one client; level 15 hauler takes a crate at the depot, hands it in at each lighthouse, a second crate the same day refused)",
  run: (ctx) => run(ctx?.args ?? []),
};
