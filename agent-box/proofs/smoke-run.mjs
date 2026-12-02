import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";

// SO-13 (#5281): the 0.4.0 tobacco chain played as a player does, on the island, with a real server restart in the middle.
// Run in a `session up --mission island --clients 2` session (the default lowspec profile is enough: every beat reads the
// server log, no picture is taken). Each beat prints `ok` or `FAIL`; the exit code is 0 only when every beat passed.
//
//   smoke-run [--no-restart]     (--no-restart is the red: the restart beat must then fail)
//   smoke-run --selftest         the pure judges on made-up log text, no game
//
//   1. seeds     client 1 buys tobacco seeds at Marcel's table, the south outpost's quartermaster (tier 0, $15).
//   2. plant     in the first leaf clearing: the server plants a leaf plant (`plantsync plant`, which gives its own seed: the
//                harness has no way to use the bought packet), waters it between stages while it ripens (`plantsync ripen`) and
//                the harvest is performed on its mesh. Twice, so eight leaves; a third plant is left growing.
//   3. rack      the eight leaves go into the clearing's drying rack (the rack's load).
//   4. gang      `checkpoint 15` hands client 1 a gang that leases the still barn (underworld tier 2); it moves an apple
//                into the hideout stash (the stash's content).
//   5. restart   `session restart` (SHUTDOWN save, a fresh boot, the clients rejoin). After it: the third plant is still on the
//                client's mirror, the rack logs `restored`, the stash still holds the apple.
//   6. dry       the rack dries on its own (#5519, 30 min): the harness skips the chain clock, then a collect: eight dried leaves.
//   7. press     client 2 is not in the gang: the press refuses it. Client 1 invites it, it joins, and rolls a carton at the
//                press (dried leaf from `itemgive`). Client 1 rolls one from the rack's dried leaf.
//   8. sell      client 1 sells the carton to Marguerite (the south outpost, standing tier 2): the server logs the sale, cash rises.
// No coordinate is typed: every place is a layer entity name.
const OUTPOST_NPC = "Fit_outpost_south_camp_outpost_npc_marcel";
const CLEARING = "Fit_leaf_clearing_1_plot_leaf_water_barrel";
const RACK = "Fit_leaf_clearing_1_plot_leaf_drying_rack";
const PRESS = "Fit_stillbarn_1_source_still_barn_hideout_press";
const STASH = "Fit_stillbarn_1_source_still_barn_hideout_stash";
const BUY_SEEDS = "LF_OutpostStockBuyAction__4"; // leaf_seeds is the fifth row of the south table (LF_OutpostStock_Everon1989.conf)
const SELL = "LF_OutpostBuyerSellAction";
const STATION = "LF_ChainStationAction";
const ROLE = "LF_PlayerRoleAction";
const DRIED = "{9A2D7F4E1B65C380}Prefabs/Items/Contraband/LF_TobaccoLeafDried.et";
const CROP = "tobacco_leaf";
const DRY_SECONDS = 900; // LF_Chain_Tobacco_Everon1989.conf step dry m_iCureSeconds (#5519; 900 since #5611)
const PRESS_WORK = 8; // step press m_iWork
const RACK_SAVED = true; // #5529: racks and the press save under name: + their entity name (PR #5537)
const STASH_BOUND = true; // #5528: the still barn stash binds to still_barn (PR #5537, #5534)
const SPOTS = ["s4", "e4", "n4", "w4", "s7", "e7"]; // sides of the water barrel the planter tries until one is open soil

// Pure: the ids a server log shows bought at the outpost.
export function boughtIds(log) {
  return [...String(log).matchAll(/bought (\S+) at the outpost for (\d+)/g)].map((m) => m[1]);
}

// Pure: the plant id of a `plantsync plant` reply (`planted=p123-1 | ...`), or null.
export function plantedId(detail) {
  const m = /planted=(\S+)/.exec(String(detail));
  return m ? m[1] : null;
}

// Pure: the `side=client rows=N meshes=M` head of a `plantsync state` reply, or null.
export function plantRows(detail) {
  const m = /side=(\w+) rows=(\d+) meshes=(\d+)/.exec(String(detail));
  return m ? { side: m[1], rows: Number(m[2]), meshes: Number(m[3]) } : null;
}

// Pure: the station keys the log shows loaded (`station <key> loaded by <uid>: tobacco/<step> ...`) for one step, in order.
export function loadedKeys(log, step) {
  return [...String(log).matchAll(new RegExp(`station\\s+(\\S*)\\s*loaded by \\S+: tobacco/${step} `, "g"))].map((m) => m[1]);
}

// Pure: how many `station <key> worked by` lines the log holds for the key.
export function workedCount(log, key) {
  return (String(log).match(new RegExp(`station +${key}${key ? " " : ""}worked by `, "g")) ?? []).length;
}

// Pure: whether the log shows the key restored (a saved batch read back) after the restart.
export function restoredAt(log, key) {
  const m = new RegExp(`station +${key}${key ? " " : ""}restored at (\\d+)/(\\d+)`).exec(String(log));
  return m ? { work: Number(m[1]), needed: Number(m[2]) } : null;
}

// Pure: the stash count a `state` or keeps token carries, or null.
export function stashOf(detail) {
  const m = /stash=(-?\d+)/.exec(String(detail));
  return m ? Number(m[1]) : null;
}

// Pure: the goods sale line (`outpost south bought 1 x <good> for 190 (purse 5/6)`), or null.
export function goodsSale(log) {
  const m = /outpost (\w+) bought (\d+) x (\S+) for (\d+)/.exec(String(log));
  return m ? { outpost: m[1], count: Number(m[2]), good: m[3], paid: Number(m[4]) } : null;
}

function selftest() {
  const log = [
    "x bought leaf_seeds at the outpost for 15",
    "[LFDebug:Chains] station StillBarn_Rack loaded by u1: tobacco/dry 8/8 needs 6 work",
    "[LFDebug:Chains] station StillBarn_Press loaded by u2: tobacco/press 4/4 needs 8 work",
    "[LFDebug:Chains] station StillBarn_Rack worked by u1: 1/6, site heat 1",
    "[LFDebug:Chains] station StillBarn_Rack worked by u1: 2/6, site heat 2",
    "[LFDebug:Chains] station StillBarn_Rack restored at 0/6",
    "outpost south bought 1 x {37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et for 190 (purse 5/6)",
  ].join("\n");
  const bad = [];
  if (boughtIds(log).join() !== "leaf_seeds") bad.push("boughtIds");
  if (plantedId("planted=p1800-3 | side=server rows=1") !== "p1800-3" || plantedId("refused") !== null) bad.push("plantedId");
  const rows = plantRows("side=client rows=1 meshes=1 p1-0:0");
  if (!rows || rows.side !== "client" || rows.rows !== 1 || plantRows("x") !== null) bad.push("plantRows");
  if (loadedKeys(log, "dry").join() !== "StillBarn_Rack" || loadedKeys(log, "press").join() !== "StillBarn_Press") bad.push("loadedKeys");
  if (workedCount(log, "StillBarn_Rack") !== 2 || workedCount(log, "Nope") !== 0) bad.push("workedCount");
  if (restoredAt(log, "StillBarn_Rack")?.needed !== 6 || restoredAt(log, "Nope") !== null) bad.push("restoredAt");
  if (stashOf("jail=0 garage=0 parked=none stash=3 parkedat=none") !== 3 || stashOf("x") !== null) bad.push("stashOf");
  if (goodsSale(log)?.paid !== 190 || goodsSale("") !== null) bad.push("goodsSale");
  console.log(bad.length ? `smoke-run selftest: FAIL (${bad.join(", ")})` : "smoke-run selftest: OK");
  return bad.length ? 1 : 0;
}

async function main(args) {
  if (args.includes("--selftest")) return selftest();
  const noRestart = args.includes("--no-restart");
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 240)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const fails = [];
  const beat = (cond, label) => {
    console.log(`  ${cond ? "ok  " : "FAIL"} ${label}`);
    if (!cond) fails.push(label);
    return cond;
  };
  // The newest server log; a restart starts a new file, so a count over it is of the current boot only.
  const serverLog = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8").replace(/\r/g, "") : "";
  };
  const state = (n) => parseState(on(n, { verb: "state" }, 10000).detail);
  const rawState = (n) => String(on(n, { verb: "state" }, 10000).detail);
  const stand = (n, entityName, side) => {
    on(n, { verb: "stand", entityName, side }, 25000);
    wait(2500);
  };
  const use = (n, className, entityName, pause = 1700) => {
    const r = on(n, { verb: "use", className, entityName }, 12000);
    wait(pause);
    return r;
  };
  const plantState = (n) => plantRows(on(n, { verb: "plantsync", words: ["state"] }, 12000).detail);
  const give = (n, prefab, times) => {
    for (let i = 0; i < times; i++) on(n, { verb: "itemgive", prefab }, 10000);
  };

  // ----- arrive
  for (const n of [1, 2]) arrive(on, n, wait);
  wait(8000);
  on(1, { verb: "resetplayer", cash: 3000 }, 15000);
  on(2, { verb: "resetplayer", cash: 0 }, 15000);
  wait(2000);

  // ----- 1. seeds at the south outpost
  console.log("1. seeds: client 1 buys tobacco seeds at Marcel's table");
  stand(1, OUTPOST_NPC, "s2");
  const cash0 = Number(state(1).cash);
  use(1, BUY_SEEDS, OUTPOST_NPC, 2500);
  const seedLog = serverLog();
  beat(boughtIds(seedLog).includes("leaf_seeds"), "the south outpost sold a tobacco seed packet");
  beat(Number(state(1).cash) < cash0, `cash fell after the buy (${cash0} -> ${state(1).cash})`);

  // ----- 2. plant, water, harvest in the first clearing; a third plant is left growing
  console.log("2. plant: the first leaf clearing, two crops harvested, a third left growing");
  const grow = (label, harvest) => {
    for (const side of SPOTS) {
      stand(1, CLEARING, side);
      const planted = on(1, { verb: "plantsync", words: ["plant", CROP] }, 15000);
      const id = planted.status === "ok" ? plantedId(planted.detail) : null;
      if (!id) continue;
      beat(true, `${label}: planted ${id} (${side} of the water barrel)`);
      if (!harvest) return id;
      const ripe = on(1, { verb: "plantsync", words: ["ripen", CROP] }, 25000);
      beat(ripe.status === "ok", `${label}: watered and grown to ripe on the farming clock`);
      // The plant is 2 m ahead (towards the barrel): stand on it, as the late-joiner proof does for a remote harvest.
      const m = /^([ewns])(\d+)$/.exec(side);
      stand(1, CLEARING, m && Number(m[2]) > 2 ? `${m[1]}${Number(m[2]) - 2}` : side);
      const cut = on(1, { verb: "plantsync", words: ["harvest"] }, 15000);
      beat(cut.status === "ok" && String(cut.detail).includes(`performed=${id}`), `${label}: harvest performed on the ripe plant`);
      wait(1500);
      return id;
    }
    beat(false, `${label}: no open soil near the water barrel took a plant`);
    return null;
  };
  grow("plant 1", true);
  grow("plant 2", true);
  const third = grow("plant 3", false);
  const harvested = (serverLog().match(/harvested \S+ \(tobacco_leaf/g) ?? []).length;
  beat(harvested === 2, `the server logs two tobacco harvests (${harvested}), eight leaves`);

  // ----- 3. load the rack
  console.log("3. rack: the eight leaves go into the clearing's drying rack");
  stand(1, RACK, "s2");
  use(1, STATION, RACK, 2500);
  const rackKeys = loadedKeys(serverLog(), "dry");
  const rackKey = rackKeys[rackKeys.length - 1] ?? ""; // empty while the rack has no station key (#5529)
  beat(rackKeys.length > 0, `the drying rack loaded (key '${rackKey}')`);

  // ----- 4. the gang that leases the still barn, and an item in its stash
  console.log("4. gang: checkpoint 15 founds the gang and leases the still barn; one apple goes into the stash");
  const cp = on(1, { verb: "checkpoint", words: ["15"] }, 60000);
  beat(cp.status === "ok", "checkpoint 15 applied");
  wait(2000);
  on(1, { verb: "apples" }, 10000);
  stand(1, STASH, "s1");
  const moved = on(1, { verb: "stash" }, 10000);
  // KNOWN GAP #5528: the still barn's stash has no hideout id in its layer, so the harness reaches the bunker's. Printed as GAP, not a
  // failed beat, until that issue is fixed; flip `STASH_BOUND` then and the beat counts.
  const stashMoved = moved.status === "ok" && String(moved.detail).includes("moved=1");
  if (STASH_BOUND) beat(stashMoved, `an apple went into the gang's stash (${moved.detail})`);
  else console.log(`  GAP  #5528: the apple ${stashMoved ? "went in" : "did not go into the still barn stash"} (${moved.detail}); the stash beats do not count yet`);
  const stashBefore = stashOf(rawState(1));
  console.log(`  stash before the restart: ${stashBefore}`);

  // ----- 5. the restart
  console.log("5. restart: SHUTDOWN save, a fresh boot, the clients rejoin");
  let restarted = false;
  if (noRestart) console.log("  --no-restart: skipped; the persistence beats below must fail");
  else {
    const boot = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });
    process.stdout.write(boot.stdout ?? "");
    restarted = boot.status === 0;
    beat(restarted, `session restart exited ${boot.status}`);
    wait(10000);
  }
  const afterLog = serverLog();
  const restoredRack = restoredAt(afterLog, rackKey);
  const rackBack = restarted && !!restoredRack;
  if (RACK_SAVED) beat(rackBack, `after the restart the rack's load is back (${restoredRack ? `${restoredRack.work}/${restoredRack.needed}` : "no 'restored' line"})`);
  else console.log(`  GAP  #5529: the rack's load is ${rackBack ? "back" : "gone"} after the restart (the rack has no station key); not counted`);
  let mirror = null;
  for (let i = 0; i < 6 && !mirror; i++) {
    const detail = String(on(1, { verb: "plantsync", words: ["state"] }, 12000).detail);
    const p = plantRows(detail);
    if (p && p.rows > 0) mirror = { rows: p.rows, has: !!third && detail.includes(third) };
    else wait(4000);
  }
  // A session that ran the proof before may still hold its third plant, so the plant this run left is looked up by id.
  beat(restarted && !!mirror && mirror.has, `after the restart the planted crop is still there (${third}; client 1 shows ${mirror ? mirror.rows : 0} plant(s))`);
  const stashAfter = stashOf(rawState(1));
  const stashHeld = restarted && stashBefore !== null && stashAfter !== null && stashAfter >= stashBefore && stashAfter > 0;
  if (STASH_BOUND) beat(stashHeld, `after the restart the hideout stash still holds its item (${stashBefore} -> ${stashAfter})`);
  else console.log(`  GAP  #5528: stash ${stashBefore} -> ${stashAfter} across the restart (${stashHeld ? "held" : "not held or never filled"}); not counted`);

  // ----- 6. dry the leaf at the rack
  console.log("6. dry: the chain clock skips the 30 minute cure, then collect the dried leaf");
  if (rackBack) {
    stand(1, RACK, "s2");
    const dryFrom = serverLog().length;
    const skipped = on(1, { verb: "chainclock", words: ["skip", String(DRY_SECONDS)] }, 10000);
    beat(skipped.status === "ok", `the chain clock skipped the cure (${skipped.detail})`);
    wait(1500);
    const dried = use(1, STATION, RACK, 2500);
    const dryLog = serverLog().slice(dryFrom);
    beat(/station +\S* ?ready/.test(dryLog) && /collected by/.test(dryLog) && dried.status === "ok", "the cure made the rack ready with no work and the dried leaf was collected");
  } else {
    console.log("  the rack's load was lost in the restart (#5529): eight dried leaves are handed over with itemgive so the press and sale beats still run");
    give(1, DRIED, 8);
  }

  // ----- 7. the press: a non-member is refused, a member rolls
  console.log("7. press: client 2 is refused as a non-member, joins the gang, then rolls a carton");
  give(2, DRIED, 4);
  stand(2, PRESS, "s1");
  const before = serverLog().length;
  use(2, STATION, PRESS, 2500);
  const refusedLog = serverLog().slice(before);
  beat(loadedKeys(refusedLog, "press").length === 0, `the press refuses a non-member: no load (${/perk station refused[^\n]*/.exec(refusedLog)?.[0]?.replace(/^.*perk/, "perk") ?? "no refusal line"})`);
  const one = `Player${state(1).player}`;
  const two = `Player${state(2).player}`;
  stand(1, two);
  on(1, { verb: "look" });
  use(1, ROLE, two, 2000);
  on(2, { verb: "look" });
  use(2, ROLE, one, 2500);
  stand(2, PRESS, "s1");
  const rollFrom = serverLog().length;
  use(2, STATION, PRESS, 2500);
  const pressKey = loadedKeys(serverLog().slice(rollFrom), "press").pop() ?? "";
  beat(loadedKeys(serverLog().slice(rollFrom), "press").length > 0, `client 2, now a member, loads the press (key '${pressKey}')`);
  for (let i = 0; i < PRESS_WORK; i++) use(2, STATION, PRESS, 1700);
  use(2, STATION, PRESS, 2500);
  const memberLog = serverLog().slice(rollFrom);
  beat(workedCount(memberLog, pressKey) >= PRESS_WORK && /collected by/.test(memberLog), "the member's carton is rolled and collected");

  stand(1, PRESS, "s1");
  const leaderFrom = serverLog().length;
  use(1, STATION, PRESS, 2500);
  for (let i = 0; i < PRESS_WORK; i++) use(1, STATION, PRESS, 1700);
  use(1, STATION, PRESS, 2500);
  const leaderLog = serverLog().slice(leaderFrom);
  beat(loadedKeys(leaderLog, "press").length === 1 && /collected by/.test(leaderLog), "the leader rolls a carton from the rack's dried leaf");

  // ----- 8. sell to Marguerite at tier 2
  console.log("8. sell: the carton goes to Marguerite at the south outpost");
  const cashBefore = Number(state(1).cash);
  stand(1, OUTPOST_NPC, "s2");
  use(1, SELL, OUTPOST_NPC, 3000);
  const sale = goodsSale(serverLog());
  beat(!!sale && sale.paid > 0, `the south outpost bought the carton (${sale ? `${sale.count} x for $${sale.paid}` : "no sale line: tier below 2, or the buyer is full"})`);
  const cashAfter = Number(state(1).cash);
  console.log(`  cash ${cashBefore} -> ${cashAfter}`);

  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(fails.length ? `smoke-run: FAIL (${fails.length} beat(s))` : "smoke-run: PASS (seeds, plant, water, harvest, rack, restart, dry, press (member and non-member), sale)");
  return fails.length ? 1 : 0;
}

export default {
  name: "smoke-run",
  noReset: true,
  usage: "smoke-run [--no-restart] | --selftest   (up --mission island --clients 2)",
  run: (ctx) => main(ctx?.args ?? process.argv.slice(2)),
};
