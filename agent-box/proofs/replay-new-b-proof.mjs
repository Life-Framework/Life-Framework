import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { rosterHas } from "./scanner-proof.mjs";
import { allServerLogs } from "./_island-kit.mjs";

// Replay round 2026-11-30 "new b" (#5211): the features that merged that day and were never played, on the real
// Everon island, in ONE session: `session up --mission island --clients 2 --roster 2 --profile full --hold 25 --wait`.
//   1 hideout ambience   stand at the bunker, the still barn (kettle, radio) and the farm compound (dog) at noon: the
//                        client's [LFDebug:Atmosphere] lines `start` and `voice up` for each emitter; at 03:00 the
//                        bunker generator (05 to 23) stops with `hours`
//   2 pirate radio       a radio carried to the north outpost, `pirate tune` to 43000: [LFDebug:Comms] `pirate radio
//                        plays` and the "Shortwave radio" toast; `pirate away` and the line stops
//   3 boat contact       `boat clock` to a Saturday 19:30 UK: one crate lands at the south cove, the second tick lands
//                        none; the crate is lifted, refused with no convoy run and sold after `boat run`
//   4 watchdog farmer    a leaf plant out of every farmer's sight files nothing; one in view of the clearing 1 farmer
//                        files one police lead (the on-duty client 2 reads it)
//   5 courier            the newspaper item read: the lease column (the newcomer sections need a fresh world read first)
// Prints PASS/FAIL per beat, writes tmp/replay-new-b.json; pull the pictures with `session.mjs pull` before `down`.
const FIT = "Fit_";
const POLICE_DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
const BUNKER = "Fit_bunker_1_bunker_bed_generator";
const KETTLE = "Fit_stillbarn_1_still_bed_kettle";
const STILL_RADIO = "Fit_stillbarn_1_still_bed_radio";
const DOG = "Fit_farmcompound_compound_farm_bed_dog";
const NORTH_BUYER = "Fit_outpost_north_camp_outpost_npc_buyer";
const COVE = "Fit_boat_contact_south_cove_spot";
const SOUTH_NPC = "Fit_outpost_south_camp_outpost_npc_marcel";
const CLEARING1 = "Fit_leaf_clearing_1_plot_leaf_water_barrel"; // its farmer stands 10 m east of the barrel: w30 is 40 m from him
const NEWSPAPER = "{4D7E2B91A6C35F08}Prefabs/Items/Paper/LF_Newspaper.et"; // an item: the read action sits on it, not on the newsagent stand
const GANG_RADIO = "{42646EECFBC540D9}Prefabs/Items/Comms/LF_GangRadio.et";
const SATURDAY_1930 = Date.UTC(2026, 10, 28, 19, 30, 0) / 1000; // Saturday 2026-11-28 19:30 UK (GMT in November)
const SATURDAY_2130 = Date.UTC(2026, 10, 28, 21, 30, 0) / 1000;

export function atmosphereLines(text) {
  return String(text).split("\n").filter((l) => l.includes("[LFDebug:Atmosphere]")).map((l) => l.replace(/^.*\[LFDebug:Atmosphere\]\s*/, "").trim());
}

export function linesWith(text, tag) {
  return String(text).split("\n").filter((l) => l.includes(tag)).map((l) => l.replace(/^.*?(\[LFDebug)/, "$1").trim());
}

export function selftest() {
  const f = [];
  const log = "x [LFDebug:Atmosphere] start Fit_a (r 20)\nnoise\n [LFDebug:Atmosphere] voice up Fit_a";
  if (atmosphereLines(log).length !== 2 || atmosphereLines(log)[0] !== "start Fit_a (r 20)") f.push("atmosphere lines are cut at the tag");
  if (linesWith("12:00 [LFDebug:Comms] pirate radio plays k on 43000 kHz", "pirate radio plays")[0] !== "[LFDebug:Comms] pirate radio plays k on 43000 kHz") f.push("linesWith keeps the tag onward");
  if (SATURDAY_1930 !== 1795894200) f.push(`Saturday 19:30 unix is ${SATURDAY_1930}`);
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY replay-new-b selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const paths = sessionPaths(dir);
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout ?? 12000);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 260)}`);
    return r;
  };
  const clientLog = (n) => {
    const f = newestLog(paths.clients[n - 1].logs);
    return f ? readFileSync(f, "utf8") : "";
  };
  const serverLog = () => allServerLogs(dir);
  const shot = (n, name) => on(n, { verb: "capture", mode: "ui", name }, 30000);
  const beats = [];
  const record = (id, name, ok, command, line, picture) => {
    beats.push({ id, name, ok, command, line, picture });
    console.log(`${ok ? "PASS" : "FAIL"}  ${id} ${name}\n      line: ${line}`);
  };
  const stand = (n, entityName, side) => on(n, side ? { verb: "stand", entityName, side } : { verb: "stand", entityName }, 25000);

  if (!rosterHas(dir, 2)) {
    console.log("replay-new-b: FAIL  client 2 is not on the police roster; session.mjs down, then `session up ... --roster 2`");
    return 1;
  }
  for (const n of [1, 2]) arrive(on, n, wait);
  wait(8000);
  on(1, { verb: "resetplayer", cash: 500 }, 20000);
  on(1, { verb: "resetcrime" }, 10000);
  on(1, { verb: "guide", words: ["close"] });
  on(2, { verb: "guide", words: ["close"] });

  // Client 2 is the officer who reads the farmer's tip.
  stand(2, POLICE_DESK);
  wait(2500);
  on(2, { verb: "look" });
  const duty = on(2, { verb: "use", className: "LF_DutyAction", entityName: POLICE_DESK }, 12000);
  wait(2000);
  console.log(`client 2 duty=${parseState(on(2, { verb: "state" }, 10000).detail).duty} (use ${duty.status})`);

  // ---- 1. hideout ambience (clock at noon: every emitter is inside its hours)
  on(1, { verb: "time", hour: 12 }, 15000);
  const spots = [
    { id: "bunker", at: BUNKER, who: "bed_generator", pic: "ambience_bunker" },
    { id: "still barn kettle", at: KETTLE, who: "bed_kettle", pic: "ambience_stillbarn" },
    { id: "still barn radio", at: STILL_RADIO, who: "bed_radio", pic: "" },
    { id: "farm compound dog", at: DOG, who: "bed_dog", pic: "ambience_farm" },
  ];
  for (const s of spots) {
    const mark = atmosphereLines(clientLog(1)).length;
    stand(1, s.at, "s2");
    wait(7000);
    const fresh = atmosphereLines(clientLog(1)).slice(mark);
    const start = fresh.find((l) => l.startsWith("start") && l.includes(s.who)) ?? "";
    const voice = fresh.find((l) => l.startsWith("voice up") && l.includes(s.who)) ?? "";
    if (s.pic) shot(1, `newb_${s.pic}`);
    record("1", `hideout ambience: ${s.id} bed starts at noon`, !!start && !!voice, `stand ${s.at} s2; time 12`, `[LFDebug:Atmosphere] ${start || "(no start line)"}; ${voice || "(no voice up)"}`, s.pic);
  }
  {
    stand(1, BUNKER, "s2");
    wait(3000);
    const mark = atmosphereLines(clientLog(1)).length;
    on(1, { verb: "time", hour: 3 }, 15000);
    wait(6000);
    const fresh = atmosphereLines(clientLog(1)).slice(mark);
    const stop = fresh.find((l) => l.startsWith("stop") && l.includes("bed_generator")) ?? "";
    record("1", "hideout ambience: the bunker generator stops at 03:00 (hours 05 to 23)", /hours/.test(stop), "time 3 at the bunker", `[LFDebug:Atmosphere] ${stop || "(no stop line)"}`, "");
    on(1, { verb: "time", hour: 12 }, 15000);
  }

  // ---- 2. pirate radio
  on(1, { verb: "itemgive", prefab: GANG_RADIO }, 12000);
  stand(1, NORTH_BUYER, "s2");
  wait(1500);
  const comm0 = linesWith(clientLog(1), "[LFDebug:Comms]").length;
  const tune = on(1, { verb: "pirate", words: ["tune"] }, 15000);
  wait(6000);
  const radioNow = on(1, { verb: "radio" }, 10000);
  const plays = linesWith(clientLog(1), "[LFDebug:Comms]").slice(comm0);
  const playLine = plays.find((l) => /pirate radio plays/.test(l)) ?? "";
  const toastSeen = String(on(1, { verb: "seen", words: ["4"] }, 10000).detail);
  const picPirate = shot(1, "newb_pirate_toast");
  record("2", "pirate radio: tuned to 43000 kHz at the north outpost, the line plays", tune.status === "ok" && !!playLine, "itemgive LF_GangRadio; stand north outpost buyer; pirate tune", `${playLine || "(no 'pirate radio plays' line)"}; radio ${radioNow.detail}; toast ${/toast=(\S*)/.exec(toastSeen)?.[1] ?? "none"}`, "newb_pirate_toast");
  const away = on(1, { verb: "pirate", words: ["away"] }, 15000);
  wait(5000);
  const stopLine = linesWith(clientLog(1), "[LFDebug:Comms]").slice(comm0).find((l) => /pirate radio stops/.test(l)) ?? "";
  record("2", "pirate radio: tuned away, the line stops", away.status === "ok" && !!stopLine, "pirate away", stopLine || "(no 'pirate radio stops' line)", "");

  // ---- 3. boat contact
  const cp = on(1, { verb: "checkpoint", words: ["15"] }, 60000);
  wait(2000);
  stand(1, COVE, "s2");
  wait(1500);
  const before = on(1, { verb: "boat", words: ["tick"] }, 15000);
  record("3", "boat contact: on a weekday the real clock lands no crate", /landed=0/.test(String(before.detail)), "boat tick (real clock, Monday)", String(before.detail), "");
  on(1, { verb: "boat", words: ["clock", String(SATURDAY_1930)] }, 15000);
  const open = on(1, { verb: "boat", words: ["tick"] }, 15000);
  const second = on(1, { verb: "boat", words: ["tick"] }, 15000);
  wait(3000);
  const landedLine = linesWith(serverLog(), "boat contact: a crate landed")[0] ?? "";
  shot(1, "newb_boat_cove");
  record("3", "boat contact: Saturday 19:30 lands one crate at the south cove", /landed=1/.test(String(open.detail)) && !!landedLine, "boat clock <Sat 19:30 UK>; boat tick", `${open.detail}; ${landedLine || "(no landing line)"}`, "newb_boat_cove");
  record("3", "boat contact: a second tick in the same window lands none", /landed=0/.test(String(second.detail)) && /drop=(1|true)/.test(String(second.detail)), "boat tick (again)", String(second.detail), "");
  wait(8000); // the crate settles after it lands; a press inside 3 s said none_in_reach
  const pick = on(1, { verb: "pickup", item: "ContrabandCrate" }, 20000);
  const crateCarried = Number(/count=(\d+)/.exec(String(on(1, { verb: "carries", words: ["ContrabandCrate"] }).detail))?.[1] ?? 0);
  record("3", "boat contact: the crate lifts into the inventory", pick.status === "ok" && crateCarried >= 1, "pickup ContrabandCrate", `${pick.detail}; carries=${crateCarried}`, "");
  stand(1, SOUTH_NPC, "s2");
  wait(1500);
  const cash0 = Number(parseState(on(1, { verb: "state" }, 10000).detail).cash);
  const mark = serverLog().length;
  on(1, { verb: "use", className: "LF_OutpostBuyerSellAction", entityName: SOUTH_NPC }, 15000);
  wait(2500);
  const refusal = linesWith(serverLog().slice(mark), "crate sale refused")[0] ?? "";
  shot(1, "newb_boat_norun");
  const run0 = on(1, { verb: "boat", words: ["run"] }, 15000);
  stand(1, SOUTH_NPC, "s2");
  wait(1000);
  const mark2 = serverLog().length;
  on(1, { verb: "use", className: "LF_OutpostBuyerSellAction", entityName: SOUTH_NPC }, 15000);
  wait(2500);
  const cash1 = Number(parseState(on(1, { verb: "state" }, 10000).detail).cash);
  const afterSale = serverLog().slice(mark2);
  const sold = linesWith(afterSale, "sold")[0] ?? linesWith(afterSale, "crate")[0] ?? "";
  shot(1, "newb_boat_sold");
  record("3", "boat contact: the crate sells at the south buyer once a convoy run is driven", cash1 > cash0 && run0.status === "ok", `use LF_OutpostBuyerSellAction (no run: ${refusal ? "refused" : "no refusal line"}); boat run; sell again`, `cash ${cash0} -> ${cash1}; no-run answer: ${refusal || "(none)"}; ${sold}; checkpoint15 ${cp.status}; boat run ${run0.status} ${run0.detail}`, "newb_boat_sold");
  on(1, { verb: "boat", words: ["clock", "off"] }, 15000);

  // ---- 4. watchdog farmers
  const dispatches = (n) => Number(/dispatches=(\d+)/.exec(String(on(n, { verb: "seen", words: ["4"] }, 10000).detail))?.[1] ?? 0);
  const posted = linesWith(serverLog(), "watcher").filter((l) => /posted/.test(l)).length;
  const d0 = dispatches(2);
  stand(1, CLEARING1, "w30");
  wait(1500);
  const far = on(1, { verb: "plantsync", words: ["plant", "tobacco_leaf"] }, 20000);
  wait(3000);
  const farTips = linesWith(serverLog(), "called in").length;
  shot(1, "newb_watcher_unseen");
  record("4", "watchdog farmer: a leaf plant out of every farmer's sight files nothing", far.status === "ok" && farTips === 0 && dispatches(2) === d0, `stand ${CLEARING1} w30; plantsync plant tobacco_leaf`, `plant ${far.detail}; 'called in' lines=${farTips}; officer dispatches ${d0} -> ${dispatches(2)}; watchers posted=${posted}`, "newb_watcher_unseen");
  stand(1, CLEARING1, "s2");
  wait(1500);
  const near = on(1, { verb: "plantsync", words: ["plant", "tobacco_leaf"] }, 20000);
  wait(4000);
  const tipLine = linesWith(serverLog(), "called in")[0] ?? "";
  const seenOfficer = String(on(2, { verb: "seen", words: ["4"] }, 10000).detail);
  const lastTip = /lastdispatch=(\S*)/.exec(seenOfficer)?.[1] ?? "";
  shot(1, "newb_watcher_seen");
  shot(2, "newb_watcher_officer");
  record("4", "watchdog farmer: a leaf plant in view of the clearing 1 farmer files one police tip", near.status === "ok" && !!tipLine, `stand ${CLEARING1} s2; plantsync plant tobacco_leaf`, `${tipLine || "(no 'called in' line)"}; officer dispatches ${dispatches(2)}, lastdispatch=${lastTip || "none"}`, "newb_watcher_seen");

  // ---- 5. courier
  on(1, { verb: "itemgive", prefab: NEWSPAPER }, 12000);
  wait(1500);
  const read = on(1, { verb: "invstore", words: ["act", "Newspaper", "LF_NewspaperReadAction"] }, 20000);
  wait(2000);
  const ui = String(on(1, { verb: "ui" }, 10000).detail);
  shot(1, "newb_courier");
  record("5", "courier: the first edition at the newsagent opens", read.status === "ok", "itemgive LF_Newspaper; invstore act Newspaper LF_NewspaperReadAction", `${read.status} ${read.detail}; ui: ${ui.slice(0, 160)}`, "newb_courier");

  const out = join(ROOT, "tmp");
  mkdirSync(out, { recursive: true });
  writeFileSync(join(out, "replay-new-b.json"), JSON.stringify(beats, null, 2));
  const failed = beats.filter((b) => !b.ok);
  console.log(`SUMMARY replay-new-b ${failed.length ? "fail" : "ok"} ${beats.length - failed.length}/${beats.length} -> tmp/replay-new-b.json`);
  return failed.length ? 1 : 0;
}

export default {
  name: "replay-new-b-proof",
  usage: "replay-new-b-proof | --selftest   (`up --mission island --clients 2 --roster 2 --profile full`: hideout ambience, pirate radio, boat contact, watchdog farmer, courier)",
  run: (ctx) => run(ctx?.args ?? []),
};
