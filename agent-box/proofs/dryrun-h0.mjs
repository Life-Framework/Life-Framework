import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { allServerLogs } from "./_island-kit.mjs";
import { ensureCuffs } from "./_preconditions.mjs";

// Dry run 2026-11-30 "h0" (#5218): a fresh player's first hours on the real Everon island with two clients, the beats the
// first-two-hours flow does not cover. Client 1 and 2 have both played `playtest-030-first-two-hours` first.
//   node agent-box/session.mjs dryrun-h0 --phase job,jail,give,chest,paper [--name <shot prefix>]
// Client 1 is the officer, the courier and the house owner; client 2 is the suspect, the prisoner and the receiver.
const DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
const BOOKING = "Fit_saint_philippe_police_police_kit_booking_desk";
const PHONE = "Fit_saint_philippe_jail_jail_bail_phone";
const DEPOT = "Fit_saint_philippe_parcel_job_depot";
const DROP = "Fit_saint_philippe_dock_parcel_drops_drop_b05"; // the run's stop is named in the `[LFDebug:Jobs] map mark job:` line
const FURNITURE = "Fit_saint_philippe_furniture_furniture_counter";
const CHEST = "{6032CD1DDDFC74E6}Prefabs/Placeables/Furniture/Furniture_Chest_Item.et";
const HOUSEKEY = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";
const LOCKPICK = "{6B1D3F5A92C47E08}Prefabs/Items/Fence/LF_Lockpick.et";
const MARKED = "{D2C9E5AD15E8C2C9}Prefabs/Items/Money/LF_MarkedCash.et";
const NEWSAGENT = "Fit_saint_philippe_newsagent_newsagent_till";

async function runDryrunH0() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : dflt; };
  const prefix = flag("--name", "h0");
  const phases = String(flag("--phase", "job,jail,give,chest,paper")).split(",");
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => {
    let r;
    for (let i = 0; i < 8; i++) {
      r = on(n, { verb: "state" }, 10000);
      if (r.status === "ok") break;
      wait(2500);
    }
    return parseState(r.detail);
  };
  const serverLog = () => allServerLogs(dir);
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why: String(why ?? "") }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}: ${String(why ?? "").slice(0, 500)}`); return ok; };
  const shot = (n, name) => on(n, { verb: "capture", mode: "ui", name: `${prefix}_${name}` }, 30000);
  const carries = (n, text) => {
    const r = on(n, { verb: "carries", words: [text] }, 10000);
    const m = /count=(\d+)/.exec(String(r.detail));
    return r.status === "ok" && m ? Number(m[1]) : 0;
  };
  const lastLine = (re, log = serverLog()) => (log.match(re) ?? ["none"]).slice(-1)[0];
  const money = (n) => Number(state(n).cash || 0);
  const bank = (n) => Number(state(n).bank || 0);
  // ---------------------------------------------------------------- arrival: quiz and form R-89 for both clients (a fresh world)
  if (phases.includes("arrive")) {
    for (const n of [1, 2]) arrive(on, n, wait);
    wait(8000);
    for (const n of [1, 2]) on(n, { verb: "guide", words: ["close"] }, 10000);
    wait(2000);
    step("arrive both clients are in town with the arrival money", Number(state(1).cash) === 100 && Number(state(2).cash) === 100, `cash ${state(1).cash} / ${state(2).cash}`);
  }
  const id2 = state(2).player;

  // ---------------------------------------------------------------- the first job: a parcel run
  if (phases.includes("job")) {
    const t0 = Date.now();
    const c0 = money(1);
    on(1, { verb: "stand", entityName: DEPOT, side: "e" });
    wait(2000);
    on(1, { verb: "look" });
    shot(1, "job_depot");
    on(1, { verb: "use", className: "LF_JobSignUpAction", entityName: DEPOT }, 10000);
    wait(1500);
    const start = on(1, { verb: "use", className: "LF_JobStartRunAction", entityName: DEPOT }, 10000);
    wait(2000);
    step("job1 the parcel run starts at the depot", start.status === "ok", `${start.status} ${start.detail}; cash ${c0} -> ${money(1)}`);
    shot(1, "job_started");
    on(1, { verb: "stand", entityName: DROP });
    wait(21000); // the server refuses a drop-off under 20 s on the run
    const drop = on(1, { verb: "use", className: "LF_JobDropoffAction", entityName: DROP }, 10000);
    wait(2500);
    const c1 = money(1);
    step("job2 the drop pays", drop.status === "ok" && c1 > c0, `${drop.status} ${drop.detail}; cash ${c0} -> ${c1}; ${((Date.now() - t0) / 1000).toFixed(0)} s wall for the whole run (a real run walks about 324 m)`);
    shot(1, "job_paid");
  }

  // ---------------------------------------------------------------- arrest, booking, coverall, bail
  if (phases.includes("jail")) {
    const flagship = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
    const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
    const c = structuredClone(flagship);
    c.grace = { minutes: 0 };
    mkdirSync(dirname(ownerFile), { recursive: true });
    writeFileSync(ownerFile, JSON.stringify(c, null, 2));
    on(1, { verb: "configreload" }, 10000);
    wait(3500);
    on(1, { verb: "stand", entityName: DESK });
    wait(2500);
    on(1, { verb: "look" });
    if (state(1).duty !== "1") {
      on(1, { verb: "use", className: "LF_PoliceApplyAction", entityName: DESK }, 10000);
      wait(1500);
      on(1, { verb: "type", widget: "PolAppName", text: "Ada_Lovelace" });
      on(1, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
      on(1, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
      on(1, { verb: "click", widget: "PolAppSubmit" });
      wait(3000);
      on(1, { verb: "look" });
      on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
      wait(3000);
    }
    step("jail0 the officer (client 1) is on duty", state(1).duty === "1", `duty=${state(1).duty}`);

    const answer = (n) => {
      let aim;
      const started = Date.now();
      const selected = () => /selected=LF_BookingDeskAnswerAction/.test(String(aim.detail));
      do {
        for (const target of [-45, -30, -20, -55, -10]) {
          on(n, { verb: "input", action: "CharacterPitch", value: target }, 8000);
          wait(800);
          aim = on(n, { verb: "aim", words: [] }, 10000);
          if (selected()) break;
        }
        if (!selected()) wait(4000);
      } while (!selected() && Date.now() - started < 60000);
      for (let i = 0; i < 3 && !/min/.test((/ name=(.*?) menu=/.exec(String(aim.detail)) ?? [0, ""])[1]); i++) {
        on(n, { verb: "interact", step: "next" }, 8000);
        wait(700);
        aim = on(n, { verb: "aim", words: [] }, 10000);
      }
      shot(n, "jail_offer");
      const r = on(n, { verb: "interact", step: "confirm" }, 8000);
      wait(4000);
      on(n, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
      wait(3000);
      return { r, selected: selected(), aim: String(aim.detail) };
    };

    const pants0 = carries(2, "Pants_");
    const bank0 = bank(2);
    on(2, { verb: "bookcharge", words: ["robbery"] }, 10000);
    wait(1000);
    on(1, { verb: "stand", entityName: `Player${id2}` }, 20000);
    wait(3000);
    on(1, { verb: "handsup", words: ["offer", String(id2)] }, 10000);
    wait(1000);
    on(2, { verb: "handsup", words: ["choose", "1"] }, 10000);
    wait(1500);
    const cuffs = ensureCuffs(on, wait, 1);
    wait(2500);
    on(1, { verb: "cuffing", playerId: Number(id2), kind: "cuff", mode: "pin" }, 10000);
    wait(2000);
    on(1, { verb: "cuffing", playerId: Number(id2), kind: "cuff", mode: "finish" }, 10000);
    wait(2500);
    step("jail1 the officer cuffs the new player", cuffs.ok && state(2).cuffed === "1", `cuffs ${cuffs.moves.join(",")}; cuffed=${state(2).cuffed}`);
    shot(1, "jail_cuffed_officer_view");
    on(1, { verb: "stand", entityName: BOOKING, side: "e" });
    wait(2500);
    on(2, { verb: "stand", entityName: BOOKING, side: "w" });
    wait(3000);
    on(1, { verb: "look" });
    on(1, { verb: "use", className: "LF_BookingDeskBookAction", entityName: BOOKING }, 10000);
    h.setBoxes([clientBox(dir, 1)]);
    h.waitForText("Sign", 12000);
    shot(1, "jail_charge_sheet");
    on(1, { verb: "click", widget: "ChargeSheetRow0_Action" }, 10000);
    wait(800);
    on(1, { verb: "click", widget: "ChargeSheetSign" }, 10000);
    wait(3000);
    const ans = answer(2);
    step("jail2 the new player answers the offer 'Take the time' as a player does", ans.selected, ans.aim.slice(0, 200));
    const s = state(2);
    step("jail3 the prisoner is in the cell, sentence running", Number(s.jail) > 0, `jail=${s.jail} pos=${s.pos}`);
    const worn = carries(2, "Coverall");
    step("jail4 the coverall is worn, own clothes in the bag", worn >= 1 && pants0 > 0 && carries(2, "Pants_") === 0, `coverall ${worn}, pants ${pants0} -> ${carries(2, "Pants_")}; ${lastLine(/[^\n]*\[LFDebug:PrisonProperty\][^\n]*booked [^\n]*/g)}`);
    // The prisoner seen from outside: the officer's camera on the prisoner's body (the coverall is the picture's point).
    const [px, py, pz] = String(s.pos ?? "0,0,0").split(",").map(Number);
    on(1, { verb: "capture", mode: "world", name: `${prefix}_jail_coverall_world`, x: px, y: py + 1, z: pz, ox: 1.6, oy: 0.3, oz: 0.9 }, 25000);
    on(1, { verb: "capture", mode: "world", name: `${prefix}_jail_coverall_world_b`, x: px, y: py + 1, z: pz, ox: -1.5, oy: 0.3, oz: -1.0 }, 25000);
    shot(2, "jail_coverall_own_view");
    on(2, { verb: "stand", entityName: PHONE }, 20000);
    wait(2500);
    on(2, { verb: "look" }, 10000);
    shot(2, "jail_bail_phone");
    const pay = on(2, { verb: "use", className: "LF_JailBailAction", entityName: PHONE }, 10000);
    wait(4000);
    const s2 = state(2);
    const bank1 = bank(2);
    const paidLine = lastLine(/[^\n]*paid bail[^\n]*/g);
    step("jail5 bail is paid and the prisoner is released", pay.status === "ok" && (Number(s2.jail) || 0) === 0, `jail=${s2.jail}; ${paidLine}`);
    step("jail6 the first-bail cap: at most $1,500 left the bank", bank0 - bank1 <= 1500 && bank0 - bank1 > 0, `bank ${bank0} -> ${bank1} (paid ${bank0 - bank1}); cash ${s2.cash}`);
    step("jail7 own clothes are back, the coverall is gone", carries(2, "Pants_") >= 1 && carries(2, "Coverall") === 0, `pants ${carries(2, "Pants_")}, coverall ${carries(2, "Coverall")}; ${lastLine(/[^\n]*property bag of [^\n]*handed back[^\n]*/g)}`);
    shot(2, "jail_after_bail");
    on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  }

  // ---------------------------------------------------------------- give an item to the other player
  if (phases.includes("give")) {
    for (const item of [{ name: "HouseKeyItem", prefab: HOUSEKEY }, { name: "LF_Lockpick", prefab: LOCKPICK }]) {
      on(1, { verb: "itemgive", prefab: item.prefab }, 10000);
      wait(1500);
      const held = on(1, { verb: "hold", item: item.name }, 10000);
      on(1, { verb: "stand", entityName: `Player${id2}` });
      wait(2500);
      const give = on(1, { verb: "use", className: "LF_GiveItemAction", entityName: `Player${id2}` }, 10000);
      const t0 = Date.now();
      let got = on(2, { verb: "hold", item: item.name }, 10000);
      while (got.status !== "ok" && Date.now() - t0 < 6000) { wait(400); got = on(2, { verb: "hold", item: item.name }, 10000); }
      wait(1000);
      const left = on(1, { verb: "hold", item: item.name }, 10000);
      step(`give ${item.name}: A holds it, gives it, B's client has it, A's is empty`, held.status === "ok" && give.status === "ok" && got.status === "ok" && left.status !== "ok", `held ${held.status}; give ${give.status}; B hold ${got.status} after ${Date.now() - t0} ms; A after ${left.status}`);
      if (item.name === "LF_Lockpick") shot(2, "give_received");
    }
  }

  // ---------------------------------------------------------------- the furniture chest: buy, place, use the storage
  if (phases.includes("chest")) {
    // A farmhouse is $13,000 and a new player has about $3,000: the money is setup (an empty pack too: a chest is bulky).
    // --house names the home: a clean room matters (sp-b01's marker room holds a piano and leaves no flat floor for the ghost,
    // and every chest dropped there and not placed stays on the floor, since a dropped chest cannot be picked up).
    const HOUSE_ID = flag("--house", "b10");
    const HOUSE_SIGN = `HomeSign_saint_philippe_sp_${HOUSE_ID}`;
    const HOUSE_MARKER = `Home_saint_philippe_sp_${HOUSE_ID}`;
    on(1, { verb: "resetplayer", cash: 20000 }, 15000);
    wait(2000);
    on(1, { verb: "stand", entityName: HOUSE_SIGN });
    wait(2500);
    const useSign = on(1, { verb: "use", className: "LF_HouseSaleBuyAction", entityName: HOUSE_SIGN }, 10000);
    wait(4000);
    const seen = String(on(1, { verb: "seen", radius: 30 }, 10000).detail);
    step("chest0 the player buys a house", /owned=1/.test(seen), `${useSign.status}; ${(/house=\S+/.exec(seen) ?? ["no house token"])[0]}; cash ${money(1)}`);
    on(1, { verb: "stand", entityName: FURNITURE });
    wait(2500);
    console.log(String(on(1, { verb: "look" }).detail));
    const use = on(1, { verb: "use", className: "LF_ShopAction", entityName: FURNITURE }, 10000);
    wait(2500);
    on(1, { verb: "type", widget: "Search", text: "Chest" });
    wait(1000);
    shot(1, "chest_counter_list");
    const cashBefore = money(1);
    on(1, { verb: "click", widget: "Item0Row_Action" }, 10000);
    wait(1200);
    on(1, { verb: "click", widget: "PayButton" }, 10000);
    wait(2500);
    const cashAfter = money(1);
    step("chest1 the chest is bought at the furniture counter", use.status === "ok" && cashAfter < cashBefore, `cash ${cashBefore} -> ${cashAfter}; carries chest ${carries(1, "Furniture_Chest")}`);
    on(1, { verb: "input", action: "MenuBack" });
    wait(1500);
    // The harness stands the player beside the marker on each side in turn; a side that faces a wall or a cabinet gives
    // "too_steep" or "something is in the way" and is skipped, as a player would walk to a clear patch of floor.
    // Drop the chest once, then sweep the standing side and the facing yaw with the view pitched at the floor until the ghost reads
    // valid. A side that faces a wall or a cabinet reads "too_steep" or "blocked"; a player would walk to a clear patch of floor.
    on(1, { verb: "stand", entityName: HOUSE_MARKER, side: "e" }, 20000);
    wait(2500);
    const drop = on(1, { verb: "itemdrop", prefab: CHEST }, 10000);
    wait(1500);
    let aim, place;
    for (const side of ["e", "w", "n", "s"]) {
      if (place) break;
      if (side !== "e") {
        on(1, { verb: "stand", entityName: HOUSE_MARKER, side }, 20000);
        wait(2000);
      }
      aim = on(1, { verb: "invstore", words: ["aim", "Chest"] }, 15000);
      wait(1500);
      for (const yaw of [0, 45, 90, 135, 180, 225, 270, 315]) {
        on(1, { verb: "spikeaim", arg: "face", value: String(yaw) }, 15000);
        wait(600);
        on(1, { verb: "input", action: "CharacterPitch", value: -60 }, 8000);
        wait(1200);
        const ghost = String(on(1, { verb: "spikeaim", arg: "state" }, 15000).detail);
        if (/no ghost/.test(ghost)) break;
        if (/ghost valid/.test(ghost)) {
          shot(1, "chest_ghost_valid");
          const sent = on(1, { verb: "spikeaim", arg: "place" }, 15000);
          wait(2500);
          if (sent.status === "ok") place = sent;
          break;
        }
      }
    }
    on(1, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
    const placedLine = lastLine(/[^\n]*\[LFDebug:PlacedStorage\] placed storage [^\n]*/g);
    step("chest2 the chest is placed in the house", drop.status === "ok" && !!place && /registered/.test(placedLine), `drop=${drop.status}; aim=${aim.status}; place=${place ? place.detail : "no valid ghost in any side"}; ${placedLine}`);
    shot(1, "chest_placed_ok");
    on(1, { verb: "itemgive", prefab: MARKED }, 10000);
    wait(1500);
    const put = on(1, { verb: "invstore", words: ["put", "MarkedCash"] }, 10000);
    wait(2500);
    step("chest3 an item is put into the chest", put.status === "ok" && /sent=1/.test(String(put.detail)), `${put.status} ${put.detail}`);
    // `invstore list` and `take` read 0 items for a placed chest (the harness reads another storage), so the check is the chest's own
    // Open action: its screen is "Vicinity: Chest" with the stack in it (a picture; a drag to take it out has no harness verb).
    on(1, { verb: "use", className: "LF_FurnitureStorageOpenAction", entityName: "" }, 10000);
    wait(2500);
    shot(1, "chest_open");
    on(1, { verb: "input", action: "MenuBack" });
  }

  // ---------------------------------------------------------------- the Courier, first edition
  if (phases.includes("paper")) {
    const c0 = money(2);
    on(2, { verb: "stand", entityName: NEWSAGENT });
    wait(2500);
    console.log(String(on(2, { verb: "look" }).detail));
    const use = on(2, { verb: "use", className: "LF_ShopAction", entityName: NEWSAGENT }, 10000);
    wait(2500);
    console.log(String(on(2, { verb: "ui", mode: "text" }, 10000).detail).slice(0, 600));
    on(2, { verb: "type", widget: "Search", text: "Courier" });
    wait(1000);
    shot(2, "paper_counter");
    on(2, { verb: "click", widget: "Item0Row_Action" }, 10000);
    wait(1200);
    on(2, { verb: "click", widget: "PayButton" }, 10000);
    wait(2500);
    on(2, { verb: "input", action: "MenuBack" });
    wait(1500);
    step("paper1 the Courier is bought for $1", use.status === "ok" && money(2) < c0 && carries(2, "Newspaper") >= 1, `cash ${c0} -> ${money(2)}; carries ${carries(2, "Newspaper")}`);
    const read = on(2, { verb: "invstore", words: ["act", "Newspaper", "LF_NewspaperReadAction"] }, 20000);
    wait(3000);
    shot(2, "paper_front_page");
    const ui = String(on(2, { verb: "ui", mode: "text" }, 10000).detail);
    console.log(`paper text: ${ui.slice(0, 1500)}`);
    step("paper2 the first edition opens and reads in US English", read.status === "ok" && /Courier/i.test(ui), `${read.status} ${read.detail}; ${ui.slice(0, 300)}`);
    on(2, { verb: "input", action: "MenuBack" });
  }

  mkdirSync(join(ROOT, "tmp"), { recursive: true });
  writeFileSync(join(ROOT, "tmp", `dryrun-h0-${phases.join("-")}.json`), JSON.stringify(steps, null, 2));
  const failed = steps.filter((s) => !s.ok);
  console.log(`\ndryrun-h0 [${phases.join(" ")}]: ${failed.length ? `FAIL (${failed.length} of ${steps.length})` : `PASS (${steps.length} steps)`}`);
  return failed.length ? 1 : 0;
}

export default { name: "dryrun-h0", usage: "dryrun-h0 --phase job,jail,give,chest,paper [--name <prefix>]   (up --mission island --clients 2 --profile full; both clients played playtest-030-first-two-hours)", run: () => runDryrunH0() };
