import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { LOT } from "./drive-proof.mjs";
import { homeDoorOf, nightShiftHomeId } from "./dirty-money-island.mjs";
import { openKit } from "./_island-kit.mjs";

// The supply week (#5727, SC-13 of #5647), one client on `up --mission island --profile full --hold 40`:
//   node agent-box/session.mjs supply-week [--only board,truck,barrel,boat] [--no-restart] [--selftest]
// Each beat reads its own server log line, never a client guess:
//   board   `supplyday <n>` pins the real day three times in a row; the board's runs (`harness supplyday: day=N posted=a,b,c`)
//           differ on every day, three runs each, and a site the day does not post refuses a hand-in in words.
//   truck   a car bought at the lot is set down at a posted drop, a crate goes into its trunk (`supplyday crate`), and the
//           hand-in takes it from the trunk and pays the site's row once.
//   barrel  a 64-bottle batch (#5904) goes from a van backed up to the still-barn aging barrel (`trunkgive`), the clock moves on, the server restarts
//           (`session restart`: shutdown save, load), the batch is still in the barrel and `chain_aging` counted the downtime
//           (`station <key> aged N s while the server was down`), it is ready, the aged bottles come out, and the buyer pays
//           the aged row for them in marked notes (the informant's tip, the buyer at the marked spot).
//   boat    a boat crate is landed at the south cove (`boat clock`, `boat tick`), lifted and sold at the NORTH outpost buyer
//           without a run, for its own row.
// Every beat that needs an earlier one says so and fails with its reason; `--only` runs just the named beats.
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const PACK = join(ROOT, "addons", "LF_Everon1989");
const DAY_SECONDS = 86400;
const MOONSHINE = "{5280F09CEB005042}Prefabs/Items/Drinks/Moonshine.et";
const AGED_NAME = "LF_MoonshineAged";
const DEPOT = "Fit_lighthouse_depot_depot_pallet";
const BARREL = "Fit_stillbarn_1_source_still_barn_aging";
const BARREL_KEY = "StillBarn_Aging";
const STATION = "LF_ChainStationAction";
const SALE = "LF_BuyerSaleAction";
const TALK = "LF_DialogueTalkAction";
const INFORMANT = "Resident_night_shift";
const COVE = "Fit_boat_contact_south_cove_spot";
const NORTH_BUYER = "Fit_outpost_north_camp_outpost_npc_buyer";
const OUTPOST_SELL = "LF_OutpostBuyerSellAction";
const DELIVER = "LF_SupplyRunDeliverAction";
const SATURDAY_1930 = Date.UTC(2026, 10, 28, 19, 30, 0) / 1000; // a Saturday 19:30 UK (GMT in winter): the weekly boat window
const HIS_GREETING = /open node=greet(_(regular|friendly|wary|refuses))?(?![a-z_])/;

// Pure: the sites of a `harness supplyday: day=N posted=a,b,c` reply (or log line), in board order; null when it is none.
export function postedFrom(text) {
  const m = /day=(\d+) posted=(\S*)/.exec(String(text ?? ""));
  return m ? { day: Number(m[1]), posted: m[2] ? m[2].split(",") : [] } : null;
}

// Pure: the drop pallet's layer entity name of a supply site id (`lighthouse_north`, `highstone_supply-drop`).
export function palletOf(siteId) {
  const m = /^lighthouse_(\w+)$/.exec(siteId);
  if (m) return `Fit_lighthouse_${m[1]}_drop_pallet`;
  const place = siteId.replace(/_supply-drop$/, "").replace(/-/g, "_");
  return `Fit_${place}_supply_drop_drop_pallet`;
}

// Pure: { id: pay } of the supply run config text.
export function paysOf(confText) {
  const out = {};
  for (const m of String(confText).matchAll(/m_sId "([^"]+)"[\s\S]*?m_iPay (\d+)/g)) out[m[1]] = Number(m[2]);
  return out;
}

// Pure: the amount a pack chain step takes in (m_iInputAmount) of the named chain, or 0.
export function batchOf(confText, chainId) {
  const at = String(confText).indexOf(`m_sChainId "${chainId}"`);
  return at < 0 ? 0 : Number(/m_iInputAmount (\d+)/.exec(String(confText).slice(at))?.[1] ?? 0);
}

// Pure: the price a pack buyer-price row gives a prefab file name (`LF_MoonshineAged.et`), or 0.
export function priceOf(confText, fileName) {
  return Number(new RegExp(`m_Prefab "[^"]*${fileName.replace(/\./g, "\\.")}"\\s*m_iPrice (\\d+)`).exec(String(confText))?.[1] ?? 0);
}

// Pure: whether every list differs from every other (as a set of sites).
export function allDifferent(lists) {
  const keys = lists.map((l) => [...l].sort().join("|"));
  return new Set(keys).size === keys.length;
}

function selftest() {
  const f = [];
  const p = postedFrom("harness supplyday: day=20800 posted=lighthouse_north,highstone_supply-drop,lighthouse_south");
  if (!p || p.day !== 20800 || p.posted.length !== 3 || p.posted[1] !== "highstone_supply-drop") f.push("postedFrom");
  if (postedFrom("nothing") !== null || postedFrom("day=5 posted=")?.posted.length !== 0) f.push("postedFrom empty");
  if (palletOf("lighthouse_east") !== "Fit_lighthouse_east_drop_pallet") f.push("palletOf lighthouse");
  if (palletOf("outpost-north_supply-drop") !== "Fit_outpost_north_supply_drop_drop_pallet") f.push("palletOf outpost");
  if (palletOf("fishermansbay_supply-drop") !== "Fit_fishermansbay_supply_drop_drop_pallet") f.push("palletOf camp");
  const pays = paysOf('m_sId "lighthouse_north"\n m_sName "n"\n m_iPay 430\n m_sId "x_supply-drop"\n m_iPay 410');
  if (pays.lighthouse_north !== 430 || pays["x_supply-drop"] !== 410) f.push("paysOf");
  if (batchOf('m_sChainId "a"\n m_iInputAmount 3\n m_sChainId "b"\n m_iInputAmount 24', "b") !== 24 || batchOf("", "b") !== 0) f.push("batchOf");
  if (priceOf('m_Prefab "{AB}Prefabs/Items/Contraband/LF_MoonshineAged.et"\n   m_iPrice 100', "LF_MoonshineAged.et") !== 100) f.push("priceOf");
  if (!allDifferent([["a", "b"], ["b", "c"]]) || allDifferent([["a", "b"], ["b", "a"]])) f.push("allDifferent");
  console.log(f.length ? `supply-week selftest: FAIL (${f.join(", ")})` : "supply-week selftest: PASS");
  return f.length ? 1 : 0;
}

async function run(args) {
  if (args.includes("--selftest")) return selftest();
  const onlyArg = args.includes("--only") ? args[args.indexOf("--only") + 1] : "";
  // The four beats in order. The boat beat sells to the north outpost buyer, whose purse holds one boat crate a day: a second run on the
  // same session reads BUYER_FULL, so each run of `boat` needs a fresh `session up`; likewise the stale cars of an earlier run stand
  // beside the drop spot and `truck` would read the wrong trunk.
  const only = onlyArg ? onlyArg.split(",") : ["board", "truck", "barrel", "boat"];
  const noRestart = args.includes("--no-restart");
  const k = await openKit("supply-week");
  const { on, wait, step, state, cash, carried, serverLog } = k;
  const conf = (...p) => readFileSync(join(PACK, ...p), "utf8");
  const pays = paysOf(conf("Configs", "Jobs", "LF_SupplyRun_Everon1989.conf"));
  const batch = batchOf(conf("Configs", "Chains", "LF_Chain_Moonshine_Everon1989.conf"), "moonshine_aged");
  const agedPrice = priceOf(conf("Configs", "Crime", "LF_BuyerPrices_Everon1989.conf"), "LF_MoonshineAged.et");
  const since = (mark) => serverLog().slice(mark);
  const lines = (text, tag) => String(text).split("\n").filter((l) => l.includes(tag)).map((l) => l.replace(/^.*?(\[LFDebug)/, "$1").trim());
  const today = Math.floor(Date.now() / 1000 / DAY_SECONDS);
  const days = [today + 1, today + 2, today + 3]; // days ahead of the real one: the day book of an earlier run never answers for these
  const board = {};
  let carBought = false; // the truck leg buys a car; the barrel leg reuses it, or buys its own

  on({ verb: "levelset", words: ["DELIVERY", "15"] }, 15000);
  wait(1500);
  on({ verb: "resetplayer", cash: 3000 }, 10000);
  wait(1500);

  // ---- board: three days, three different boards ------------------------------------------------------------------
  if (only.includes("board")) {
    const sets = [];
    for (const d of days) {
      const r = on({ verb: "supplyday", words: [String(d)] }, 15000);
      const p = postedFrom(r.detail);
      board[d] = p ? p.posted : [];
      sets.push(board[d]);
      step(`board day ${d} posts three runs`, r.status === "ok" && !!p && p.day === d && p.posted.length === 3, String(r.detail).slice(0, 200));
    }
    step("the board shows different runs on the three days", allDifferent(sets), sets.map((s) => s.join("+")).join("  |  "));
    // A site the day does not post refuses a hand-in in words (the check comes before the crate, so no crate is carried).
    const d = days[0];
    on({ verb: "supplyday", words: [String(d)] }, 15000);
    const off = Object.keys(pays).find((id) => !board[d].includes(id) && id !== "lighthouse_north");
    if (off) {
      on({ verb: "stand", entityName: palletOf(off) });
      wait(2500);
      const mark = serverLog().length;
      const before = cash();
      on({ verb: "use", className: DELIVER, entityName: palletOf(off) }, 15000);
      wait(1800);
      const refusal = lines(since(mark), `delivery refused: ${off} is not on the supply board for day ${d}`)[0];
      step(`day ${d}: ${off} is not on the board, so a hand-in there is refused and pays nothing`, !!refusal && cash() === before, refusal ?? "no 'is not on the supply board' line");
    }
  }

  // ---- truck: a posted run delivered from the trunk ------------------------------------------------------------------
  if (only.includes("truck")) {
    // A day that posts a site on solid ground: `stand` leaves a body under the north lighthouse's breakwater out of reach.
    const d = days[0];
    const r = on({ verb: "supplyday", words: [String(d)] }, 15000);
    const posted = postedFrom(r.detail)?.posted ?? [];
    const site = posted.find((id) => id !== "lighthouse_north");
    if (!site) {
      step("truck: a posted site to deliver to", false, `supplyday answered ${r.status} ${String(r.detail).slice(0, 120)}`);
    } else {
      const pallet = palletOf(site);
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
      const st = state();
      carBought = !!st.parked && st.parked !== "none";
      step("truck: a car is bought at the lot", carBought, `parked=${st.parked}`);
      on({ verb: "levelset", words: ["DELIVERY", "15"] }, 15000);
      const park = on({ verb: "parkat", words: [pallet, "8"] }, 15000);
      wait(2500);
      step(`truck: the car is set down beside the depot`, park.status === "ok", String(park.detail).slice(0, 120));
      on({ verb: "stand", entityName: DEPOT });
      wait(2500);
      // The bought car has no layer name (`vehicle state` gives only its prefab), and a `use` with no entity name searches 5 m round
      // the character: the car is set 3 m ahead of the depot so the one standing at the depot has it in reach.
      const beside = on({ verb: "parkat", words: [DEPOT, "3"] }, 15000);
      wait(2500);
      const takeMark = serverLog().length;
      on({ verb: "use", className: "LF_SupplyRunTakeAction", entityName: DEPOT }, 15000);
      wait(1800);
      const took = lines(since(takeMark), "took a supply crate")[0];
      // A car set down stands locked: the player unlocks it (the lock row) before the trunk takes a crate.
      if (/lock=1/.test(String(on({ verb: "seen", words: ["14"] }).detail).split("|")[0] ?? "")) {
        on({ verb: "use", className: "LF_VehicleLockAction" }, 10000);
        wait(1300);
      }
      const loadMark = serverLog().length;
      const load = on({ verb: "use", className: "LF_VehicleLoadAction" }, 15000);
      wait(2000);
      const loadedLine = lines(since(loadMark), "loaded ")[0];
      if (!loadedLine) console.log(`NOTE  truck: parkat ${beside.status} ${String(beside.detail).slice(0, 80)}; load ${load.status} ${String(load.detail).slice(0, 100)}`);
      step("truck: the crate taken at the depot goes into the car's trunk (Load into the trunk), the shoulder is empty", !!took && !!loadedLine && carried("GoodsCrate") === 0, `${took ?? "no 'took a supply crate' line"}; ${loadedLine ?? "no 'loaded ... into' line"}; shoulder crates=${carried("GoodsCrate")}`);
      // "Backed up to the spot" is 3 m from the car's box to the drop spot (LF_FeedFromVehicle.REACH). `parkat` counts its metres in
      // the spot's own axis, which the drop pallet scales by about 1.7 (3 m put the car 5.2 m off): 1.5 puts it beside the pallet.
      // The car was unlocked for the load and stays so; `seen` reads a lock state the client has not replicated after a `parkat`,
      // so no second look at it here (it toggled an unlocked car back to locked).
      const move = on({ verb: "parkat", words: [pallet, "1.5"] }, 15000);
      wait(2500);
      step(`truck: the loaded car is set down beside ${site}'s drop spot`, move.status === "ok", String(move.detail).slice(0, 120));
      on({ verb: "stand", entityName: pallet });
      wait(2500);
      const before = cash();
      const mark = serverLog().length;
      const hand = on({ verb: "use", className: DELIVER, entityName: pallet }, 15000);
      wait(1800);
      const log = since(mark);
      const done = lines(log, `delivered the crate to ${site}`)[0];
      step(`truck: the hand-in from the trunk pays ${site}'s row once`, hand.status === "ok" && !!done && cash() - before === pays[site], `${done ?? "no delivered line"}; cash ${before} -> ${cash()} (want +${pays[site]})`);
    }
  }

  // ---- barrel: set, restart, aged, collected, sold -------------------------------------------------------------------
  let agedBottles = 0;
  if (only.includes("barrel")) {
    // A batch is 64 bottles (#5904): more than a character carries (`itemgive` stops at `no_room` near 54), so the barrel loads from a
    // vehicle backed up to it. A car boot takes no loose bottle (a Sputnik T601 refused beer, water and moonshine, 1 of each, while an apple
    // went in), so the proof buys the lot's van (its last row, $4,000), sets it 2 m ahead of the barrel, unlocks it, and `trunkgive` fills
    // its trunk with the whole batch; the barrel then reports the load came `from the vehicle`.
    on({ verb: "checkpoint", words: ["10"] }, 20000);
    wait(3000);
    on({ verb: "licence", name: "DRIVING_LICENCE" }, 10000);
    wait(1000);
    const topUp = 4500 - cash();
    if (topUp > 0) on({ verb: "cash", player: String(state().player), amount: String(topUp) }, 10000);
    on({ verb: "stand", entityName: LOT });
    wait(2000);
    on({ verb: "use", className: "LF_VehicleBuyAction", entityName: LOT }, 10000);
    wait(2000);
    const rows = [...String(on({ verb: "ui" }).detail).matchAll(/Car(\d+)_Action/g)].map((m) => Number(m[1]));
    on({ verb: "click", widget: `Car${rows.length ? Math.max(...rows) : 5}_Action` });
    wait(4000);
    on({ verb: "click", widget: "LotClose" });
    wait(2500);
    const vanBought = !!state().parked && state().parked !== "none";
    step("barrel: the van is bought for the batch", vanBought, `parked=${state().parked}`);
    const park = on({ verb: "parkat", words: [BARREL, "2"] }, 15000);
    wait(2500);
    step("barrel: the car is set down at the barrel", park.status === "ok", `${park.status} ${String(park.detail).slice(0, 120)}`);
    on({ verb: "stand", entityName: BARREL, side: "e" }, 20000);
    wait(2500);
    // A car set down stands locked and a locked trunk takes nothing: `trunkgive` answers `vehicle_locked` (the server's word, where the
    // client's `seen` reads a lock state it has not replicated yet), the player unlocks it with the lock row, and the call is made again.
    let give = on({ verb: "trunkgive", words: [MOONSHINE, String(batch)] }, 30000);
    for (let tries = 0; tries < 3 && /vehicle_locked/.test(String(give.detail)); tries++) {
      on({ verb: "use", className: "LF_VehicleLockAction" }, 10000);
      wait(1500);
      give = on({ verb: "trunkgive", words: [MOONSHINE, String(batch)] }, 30000);
    }
    step(`barrel: the car's trunk holds a batch of ${batch} moonshine`, batch > 0 && give.status === "ok", `${give.status} ${String(give.detail).slice(0, 120)}`);
    const mark = serverLog().length;
    const load = on({ verb: "use", className: STATION, entityName: BARREL }, 15000);
    wait(2000);
    const loaded = lines(since(mark), `station ${BARREL_KEY} loaded by`)[0];
    step("barrel: the batch goes into the still-barn aging barrel from the car and starts a timed step", load.status === "ok" && /from the vehicle: moonshine_aged\/age cures for \d+ s/.test(loaded ?? ""), loaded ?? "no 'station ... loaded by' line");
    on({ verb: "chainclock", words: ["skip", "20000"] }, 15000);
    wait(1500);

    if (noRestart) {
      console.log("SKIP  barrel: --no-restart, the restart beat is left out");
    } else {
      const before = serverLog().length;
      const res = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });
      process.stdout.write(res.stdout ?? "");
      step("barrel: the server restarts (shutdown save, load)", res.status === 0, `session restart exited ${res.status}`);
      wait(8000);
      let s = state();
      for (let i = 0; i < 6 && s.cash === undefined; i++) {
        wait(5000);
        s = state();
      }
      const after = since(before);
      const aged = lines(after, `station ${BARREL_KEY} aged `)[0];
      step("barrel: the aging clock counted the downtime and the batch survived the restart", /station StillBarn_Aging aged \d+ s while the server was down/.test(aged ?? ""), aged ?? "no 'aged N s while the server was down' line after the restart");
    }

    const mark2 = serverLog().length;
    on({ verb: "chainclock", words: ["skip", "28800"] }, 15000);
    wait(1500);
    const ready = lines(since(mark2), `station ${BARREL_KEY} ready`)[0];
    step("barrel: the batch is ready after the eight hours", !!ready, ready ?? "no 'station ... ready' line");
    // The aged batch goes into a car backed up to the barrel first (#5904), and the buyer sells only what the character carries. So the
    // car is driven off (set 30 m away; after a restart it may not exist, which is fine) and the batch comes out to the worker: what fits
    // in the pockets is carried, the rest is set down as bundles at the barrel (`collected by ... (into a vehicle: false)`).
    on({ verb: "parkat", words: [BARREL, "30"] }, 15000);
    wait(2500);
    on({ verb: "stand", entityName: BARREL, side: "e" }, 20000);
    wait(2500);
    const mark3 = serverLog().length;
    on({ verb: "use", className: STATION, entityName: BARREL }, 15000);
    wait(2000);
    const collected = lines(since(mark3), `station ${BARREL_KEY} collected by`)[0];
    agedBottles = carried(AGED_NAME);
    step("barrel: the aged bottles come out of the barrel to the worker", !!collected && /into a vehicle: (false|0)/.test(collected) && agedBottles > 0, `${collected ?? "no 'collected by' line"}; carries ${AGED_NAME} x${agedBottles} (a batch is ${batch}; what does not fit is set down at the barrel)`);

    // The sale: the informant's tip marks a buyer spot, the buyer stands there, the aged row pays in marked notes.
    on({ verb: "repgrant", words: ["UNDERWORLD", "100"] }, 10000);
    wait(1500);
    const grantMark = serverLog().length;
    on({ verb: "repshow", words: ["UNDERWORLD"] }, 10000);
    wait(1500);
    const uid = /harness standing (\S+) UNDERWORLD/.exec(since(grantMark))?.[1] ?? "";
    on({ verb: "time", hour: 6 }, 15000);
    let home = "Fit_saint_philippe_residents_anchor_door";
    try {
      home = homeDoorOf(conf("Worlds", "MainWorld", "MainWorld_Layers", "Homes_saint-philippe_resident.layer"), nightShiftHomeId(conf("Configs", "Residents", "LF_Residents_Everon1989.conf"))) || home;
    } catch {}
    on({ verb: "stand", entityName: home, side: "e" }, 20000);
    let opened = "";
    for (let tries = 0; tries < 12 && !HIS_GREETING.test(opened); tries++) {
      wait(5000);
      if (on({ verb: "stand", entityName: INFORMANT }, 20000).status !== "ok") continue;
      wait(1500);
      on({ verb: "use", className: TALK, entityName: INFORMANT }, 10000);
      wait(900);
      opened = String(on({ verb: "dialogue" }, 10000).detail);
      if (!HIS_GREETING.test(opened)) {
        on({ verb: "input", action: "MenuBack" });
        wait(1500);
      }
    }
    const untilChoosing = () => {
      let st = "";
      for (let i = 0; i < 40; i++) {
        st = String(on({ verb: "dialogue" }, 10000).detail);
        if (/phase=choosing/.test(st) || st.startsWith("closed")) return st;
        if (/phase=line/.test(st) && i >= 2) on({ verb: "dialogue", arg: "skip" }, 10000);
        wait(700);
      }
      return st;
    };
    let spot = "";
    if (HIS_GREETING.test(opened)) {
      untilChoosing();
      on({ verb: "dialogue", arg: "pick", value: "2" }, 10000);
      wait(1200);
      untilChoosing();
      const tipMark = serverLog().length;
      on({ verb: "dialogue", arg: "pick", value: "2" }, 10000);
      wait(3500);
      const tipLog = since(tipMark);
      spot = new RegExp(`informant tip for ${uid}: spot (\\S+) marked`).exec(tipLog)?.[1] ?? new RegExp(`informant tip for ${uid}: already paid for period (\\d+)`).exec(tipLog)?.[1] ?? "";
      if (/^\d+$/.test(spot)) for (const m of serverLog().matchAll(/buyer spot for period (\d+): (\S+)/g)) if (m[1] === spot) spot = m[2];
      on({ verb: "input", action: "MenuBack" });
    }
    step("barrel: the night-shift worker's tip marks a buyer spot", !!spot && !/^\d+$/.test(spot), spot || `greeting ${opened.slice(0, 80)}`);
    if (spot && !/^\d+$/.test(spot)) {
      const appearMark = serverLog().length;
      on({ verb: "stand", entityName: spot, side: "e" }, 20000);
      let appeared = false;
      for (let i = 0; i < 8 && !appeared; i++) {
        wait(3000);
        appeared = new RegExp(`illicit buyer appeared at spot '${spot}'`).test(since(appearMark)) || new RegExp(`illicit buyer appeared at spot '${spot}'[^]*$`).test(serverLog()) && !new RegExp(`illicit buyer left spot '${spot}'`).test(since(appearMark));
      }
      const saleMark = serverLog().length;
      const cashPre = cash();
      on({ verb: "use", className: SALE, entityName: "" }, 10000);
      wait(3000);
      const sale = /buyer sale by \S+: (\d+) line\(s\) for (\d+) \((marked notes|cash)\)/.exec(since(saleMark));
      // The batch is 64 and a character holds about 54 of them (the rest is set down at the barrel), so the buyer takes what the pockets
      // hold, not the batch. `carries` over-counts it (runs on 2026-12-02 read 65 and 66 carried against sales of 54 and 55 bottles with
      // none left), so the aged row is checked on the payout itself: a whole number of bottles at the aged price, between 1 and the
      // batch, none left unsold in the pockets, and marked notes (no cash) paid.
      const paidBottles = sale ? Number(sale[2]) / agedPrice : 0;
      const left = carried(AGED_NAME);
      const whole = Number.isInteger(paidBottles) && paidBottles > 0 && paidBottles <= batch;
      step(`barrel: the buyer pays the aged row ($${agedPrice} a bottle) for the aged moonshine`, appeared && !!sale && whole && left === 0 && cash() === cashPre, sale ? `${sale[2]} in ${sale[3]} = ${paidBottles} bottles; ${left} still carried; carries read ${agedBottles} before; cash ${cashPre} -> ${cash()}` : `appeared=${appeared}; no 'buyer sale by' line`);
    }
  }

  // ---- boat: the weekly crate, sold at the NORTH outpost -------------------------------------------------------------
  if (only.includes("boat")) {
    on({ verb: "stand", entityName: COVE, side: "s2" }, 25000);
    wait(1500);
    on({ verb: "boat", words: ["clock", String(SATURDAY_1930)] }, 15000);
    const tick = on({ verb: "boat", words: ["tick"] }, 15000);
    wait(8000); // the crate settles after it lands; a press inside 3 s said none_in_reach
    step("boat: the Saturday window lands a crate at the south cove", /landed=1|drop=(1|true)/.test(String(tick.detail)), String(tick.detail));
    // Since #5858 the landed crate is a cargo prefab, one of the `LF_BoatCrate_*` set (the conf's m_sCratePrefab rows).
    // The crate lands 2 m from where the character stands (inside the 3 m pickup reach), but on a fresh session the client has just been
    // moved to the cove and has not streamed the crate in yet: the first press reads `none_in_reach` (#5925, the same session lifts it on
    // the next press, and by hand `invstore pickup` found it at 2.0 m). A real player waits a moment too, so the proof asks again.
    let pick = on({ verb: "pickup", item: "LF_BoatCrate" }, 20000);
    let presses = 1;
    for (; presses < 6 && pick.status !== "ok" && /none_in_reach/.test(String(pick.detail)); presses++) {
      wait(5000);
      pick = on({ verb: "pickup", item: "LF_BoatCrate" }, 20000);
    }
    step("boat: the crate lifts into the inventory", pick.status === "ok", `${pick.status} ${String(pick.detail).slice(0, 100)} (press ${presses})`);
    // The north outpost is a long way off: `stand` answers `target_not_streamed` while the client loads the area ("wait and ask again").
    for (let tries = 0; tries < 6; tries++) {
      const st = on({ verb: "stand", entityName: NORTH_BUYER, side: "s2" }, 25000);
      if (st.status === "ok") break;
      wait(5000);
    }
    wait(1500);
    const before = cash();
    const mark = serverLog().length;
    on({ verb: "use", className: OUTPOST_SELL, entityName: NORTH_BUYER }, 15000);
    wait(2500);
    const sold = lines(since(mark), "bought a boat crate from")[0];
    const paid = Number(/for \$?([\d,]+) without a run/.exec(sold ?? "")?.[1]?.replace(/,/g, "") ?? 0);
    step("boat: the north outpost buys the boat crate without a convoy run, on its own row", !!sold && paid > 0 && cash() - before === paid, `${sold ?? "no 'bought a boat crate' line"}; cash ${before} -> ${cash()}`);
    on({ verb: "boat", words: ["clock", "off"] }, 15000);
  }

  on({ verb: "supplyday", words: ["off"] }, 15000);
  return k.finish();
}

export default {
  name: "supply-week",
  usage: "supply-week [--only board,truck,barrel,boat] [--no-restart] [--selftest]   (on `up --mission island --profile full --hold 40`, one client: three days of boards, a truck delivery, a barrel across a restart sold aged, the boat crate sold north)",
  run: (ctx) => run(ctx?.args ?? []),
};
