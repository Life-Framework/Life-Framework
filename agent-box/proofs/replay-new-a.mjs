import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { allServerLogs } from "./_island-kit.mjs";
import { ensureCuffs, requireBodies } from "./_preconditions.mjs";
import { armAndDraw } from "./fuel-robbery-proof.mjs";

// Replay round 2026-11-30 "new-a" (#5211): four features merged that day and never played live, in ONE island session
// with three clients (the crew safe needs two crew and one on-duty officer, which are three real players):
//   node agent-box/session.mjs up --mission island --clients 3 --profile full --wait
//   node agent-box/session.mjs replay-new-a [--beat mask,safe,marks,jail] [--name <shot prefix>]
// Client 1 is the officer, client 2 the masked crew member and gang founder, client 3 the second crew member, the gang
// member who goes down and is cuffed, and the prisoner. Beats run in this order because state carries over:
//   mask  (#5543)  C2 buys the heist mask from Marcel at the south outpost and wears it.
//   safe  (#5567)  C2 and C3 armed at the supermarket crew safe, C1 on duty: start, hold, take, the split, a second start
//                  refused by the 45 min cooldown. C2's crime report must say the face was hidden.
//   marks (#5474)  C2 founds a gang, C3 joins; C3 goes down (`shoot`), then is cuffed; C2's map copy shows the mark grey.
//   jail  (#5560)  C3 (cuffed, wanted) is booked at the desk: coverall on, pocket item kept, clothes in the bag; bail:
//                  clothes back; booked again, `session restart` while jailed, the bag survives; bail again.
// The restart is the last thing a run does, so `--beat jail` after the others in one run is the whole story.
async function runReplayNewA() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : dflt; };
  const prefix = flag("--name", "replay_new_a");
  const beats = String(flag("--beat", "mask,safe,marks,jail")).split(",");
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
  const clientLog = (n) => {
    const f = newestLog(sessionPaths(dir).clients[n - 1].logs);
    return f && existsSync(f) ? readFileSync(f, "utf8") : "";
  };
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why: String(why ?? "") }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}: ${String(why ?? "").slice(0, 400)}`); return ok; };
  const shot = (n, name) => on(n, { verb: "capture", mode: "ui", name: `${prefix}_${name}` }, 30000);
  const carries = (n, text) => {
    const r = on(n, { verb: "carries", words: [text] }, 10000);
    const m = /count=(\d+)/.exec(String(r.detail));
    return r.status === "ok" && m ? Number(m[1]) : 0;
  };
  const toastOf = (n) => /(?:^|\s)toast=(\S*)/.exec(String(on(n, { verb: "seen", words: ["4"] }, 10000).detail))?.[1] ?? "none";
  const press = (n, className, entityName) => { const r = on(n, { verb: "use", className, entityName }, 10000); wait(6000); return r; };
  const lastLine = (re, log = serverLog()) => (log.match(re) ?? ["none"]).slice(-1)[0];

  const DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
  const BOOKING = "Fit_saint_philippe_police_police_kit_booking_desk";
  const PHONE = "Fit_saint_philippe_jail_jail_bail_phone";
  const MARCEL = "Fit_outpost_south_camp_outpost_npc_marcel";
  const SAFE = "Fit_saint_philippe_supermarket_supermarket_crew_safe";
  const REGISTRY = "Fit_saint_philippe_org_registry_desk";
  const LOCKPICK = "{6B1D3F5A92C47E08}Prefabs/Items/Fence/LF_Lockpick.et";
  const COVERALL = "Suit_Tanker";

  const flagship = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
  const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
  const c = structuredClone(flagship);
  c.grace = { minutes: 0 };
  mkdirSync(dirname(ownerFile), { recursive: true });
  writeFileSync(ownerFile, JSON.stringify(c, null, 2));
  on(1, { verb: "configreload" }, 10000);
  wait(3500);

  for (const n of [1, 2, 3]) arrive(on, n, wait);
  for (const n of [1, 2, 3]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(8000);
  if (!requireBodies(on, wait, [1, 2, 3])) return 1;
  const id = { 2: state(2).player, 3: state(3).player };

  // The officer joins the police (approved on submit) and clocks in.
  on(1, { verb: "stand", entityName: DESK });
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_PoliceApplyAction", entityName: DESK }, 10000);
  wait(1500);
  on(1, { verb: "type", widget: "PolAppName", text: "Ada_Newcomer" });
  on(1, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
  on(1, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
  on(1, { verb: "click", widget: "PolAppSubmit" });
  wait(3000);
  on(1, { verb: "look" });
  if (state(1).duty !== "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(3000);
  step("0 the officer (client 1) is on duty", state(1).duty === "1", `duty=${state(1).duty}`);

  // ---------------- 2. The heist mask ----------------
  if (beats.includes("mask")) {
    on(2, { verb: "checkpoint", words: ["10"] }, 20000);
    wait(3000);
    const cash0 = Number(state(2).cash) || 0;
    on(2, { verb: "stand", entityName: MARCEL }, 20000);
    wait(3000);
    const look = on(2, { verb: "look" }, 10000);
    shot(2, "mask_marcel_rows");
    step("2a Marcel's crate offers the Buy rows with no standing", /LF_OutpostStockBuyAction/.test(String(look.detail)), String(look.detail).slice(0, 300));
    // The south table: gang_radio, pistol_m9, carton, jeans, leaf_seeds, heist_mask (index 5), no tier on the mask.
    press(2, "LF_OutpostStockBuyAction__5", MARCEL);
    wait(2000);
    const cash1 = Number(state(2).cash) || 0;
    step("2b buy the rubber face mask for $90", /bought heist_mask at the outpost for 90/.test(serverLog()) && cash0 - cash1 === 90, `cash ${cash0} -> ${cash1}; ${lastLine(/[^\n]*bought heist_mask[^\n]*/g)}`);
    step("2c the mask is in the inventory", carries(2, "HeistMask") >= 1, `count=${carries(2, "HeistMask")}`);
    shot(2, "mask_bought");
    // Equip: a clothing item that finds its slot free is worn on pickup; else drag it with the inventory manager.
    const worn = on(2, { verb: "invstore", words: ["put", "HeistMask"] }, 10000);
    console.log(`  invstore put HeistMask (probe, only a world storage takes it): ${worn.status}`);
    on(1, { verb: "stand", entityName: `Player${id[2]}` }, 20000);
    wait(3000);
    shot(1, "mask_worn_seen_by_officer");
  }

  // ---------------- 3. The crew safe ----------------
  const safeStart = serverLog().length;
  if (beats.includes("safe")) {
    for (const n of [2, 3]) on(n, { verb: "resetcrime" }, 10000);
    on(2, { verb: "stand", entityName: SAFE, side: "w" }, 15000);
    on(3, { verb: "stand", entityName: SAFE, side: "s" }, 15000);
    wait(3000);
    for (const n of [2, 3]) {
      for (let i = 0; i < 10; i++) {
        const give = armAndDraw(on, n, wait);
        if (give.status === "ok" && /pistol added=\d|added=(1|true)/.test(String(give.detail))) break;
        wait(6000);
      }
    }
    const look = on(2, { verb: "look" }, 10000);
    step("3a the crew safe offers Start the job (and the olive safe its own robbery)", /LF_CrewRobSafeStartAction/.test(String(look.detail)), String(look.detail).slice(0, 300));
    shot(2, "safe_start_row");
    press(2, "LF_CrewRobSafeStartAction", SAFE);
    const wanted = { 2: Number(state(2).wanted) || 0, 3: Number(state(3).wanted) || 0 };
    const log1 = serverLog().slice(safeStart);
    step("3b start with one officer on duty: both crew wanted, job begins with 2", /crew job begins at [^\n]*: 2 in the crew/.test(log1) && wanted[2] > 0 && wanted[3] > 0, `wanted ${wanted[2]}/${wanted[3]}; ${lastLine(/[^\n]*crew safe job begins[^\n]*/g, log1)}`);
    const report = lastLine(/[^\n]*crime report #\d+ [^\n]*by [^\n]*clothing='[^\n]*/g, log1);
    step("3c C2's crime report says the face was hidden (mask)", /FaceHidden|face hidden/i.test(report), report);
    const dispatched = lastLine(/[^\n]*dispatch received #\d+[^\n]*/g, clientLog(1));
    step("3d the officer's dispatch line carries the same clothing note", /FaceHidden|face hidden/i.test(dispatched), dispatched);
    press(3, "LF_CrewRobSafeHoldAction", SAFE);
    press(2, "LF_CrewRobSafeHoldAction", SAFE);
    wait(25000);
    shot(3, "safe_hold");
    const cash = { 2: Number(state(2).cash) || 0, 3: Number(state(3).cash) || 0 };
    press(2, "LF_CrewRobSafeTakeAction", SAFE);
    const after = { 2: Number(state(2).cash) || 0, 3: Number(state(3).cash) || 0 };
    const log2 = serverLog().slice(safeStart);
    const ends = /crew job ends: take (\d+), paid (\d+) among (\d+) present of (\d+)/.exec(log2);
    const shares = [...log2.matchAll(/robbery \+(\d+) (marked notes|cash) to player/g)].map((m) => `${m[1]} ${m[2]}`);
    step("3e take: the crew present is paid, split in two", Boolean(ends) && Number(ends[3]) === 2 && shares.length === 2 && shares[0] === shares[1], `${ends ? ends[0] : "no payout line"}; shares ${shares.join(", ")}; cash 2: ${cash[2]} -> ${after[2]}, 3: ${cash[3]} -> ${after[3]}`);
    shot(2, "safe_paid");
    press(2, "LF_CrewRobSafeStartAction", SAFE);
    press(3, "LF_CrewRobSafeStartAction", SAFE);
    const log3 = serverLog().slice(safeStart);
    step("3f a second start is refused by the 45 minute cooldown", /robbery refused: cooldown/.test(log3), lastLine(/[^\n]*refused: cooldown[^\n]*/g, log3));
    shot(2, "safe_cooldown");
  }

  // ---------------- 4. Gang mark states ----------------
  if (beats.includes("marks")) {
    on(2, { verb: "stand", entityName: REGISTRY }, 20000);
    wait(2500);
    on(2, { verb: "use", className: "LF_OrganizationDeskAction", entityName: REGISTRY }, 10000);
    wait(1500);
    on(2, { verb: "type", widget: "OrgName", text: "AlleyKings" });
    on(2, { verb: "click", widget: "FoundButton" });
    wait(3000);
    on(2, { verb: "click", widget: "CloseButton" });
    on(2, { verb: "stand", entityName: `Player${id[3]}` }, 20000);
    wait(2500);
    on(2, { verb: "look" });
    on(2, { verb: "use", className: "LF_PlayerRoleAction", entityName: `Player${id[3]}` }, 10000);
    wait(2000);
    on(3, { verb: "look" });
    on(3, { verb: "use", className: "LF_PlayerRoleAction", entityName: `Player${id[2]}` }, 10000);
    wait(8000);
    const markOf3 = () => lastLine(new RegExp(`[^\\n]*share orglive:[^ ]* on the map at [^\\n]*colour \\d+`, "g"), clientLog(2));
    const live = markOf3();
    step("4a gang of two formed; C2's map holds C3's live mark, green (colour 5)", /orglive:/.test(live) && /colour 5$/.test(live.trim()), live);
    // Downed: the officer shoots C3 (`shoot` is one lethal hit; downed, not dead, with the medic system on).
    const before = clientLog(2).length;
    on(1, { verb: "hurt", player: id[3], kind: "fall" }, 10000);
    wait(12000);
    const downed = state(3).downed;
    const lines = clientLog(2).slice(before).split("\n").filter((l) => /share orglive:[^ ]* on the map at/.test(l));
    step("4b C3 downed: C2's copy of C3's mark turns grey (colour 13)", downed === "1" && lines.some((l) => /colour 13/.test(l)), `downed=${downed}; client 2 lines: ${lines.slice(-2).join(" | ") || "none"}; server: ${lastLine(/[^\n]*OrgLiveMarks[^\n]*/g)}`);
    // Back on their feet for the cuffs.
    on(3, { verb: "resetplayer" }, 10000);
    wait(8000);
    const log4 = clientLog(2).slice(before).split("\n").filter((l) => /share orglive:[^ ]* on the map at/.test(l));
    step("4c back up: the mark is green again (colour 5)", /colour 5/.test(log4.slice(-1)[0] ?? ""), log4.slice(-2).join(" | "));
  }

  // ---------------- 1. Prison clothes ----------------
  if (beats.includes("jail")) {
    const cuffAndBook = (tag, charge) => {
      on(3, { verb: "itemgive", prefab: LOCKPICK }, 10000);
      wait(1500);
      const pocket0 = carries(3, "LF_Lockpick");
      const pants0 = carries(3, "Pants_");
      const before = clientLog(2).length;
      on(3, { verb: "bookcharge", words: [charge] }, 10000);
      wait(1000);
      on(1, { verb: "stand", entityName: `Player${id[3]}` }, 20000);
      wait(3000);
      on(1, { verb: "handsup", words: ["offer", String(id[3])] }, 10000);
      wait(1000);
      on(3, { verb: "handsup", words: ["choose", "1"] }, 10000);
      wait(1500);
      const cuffs = ensureCuffs(on, wait, 1);
      wait(2500);
      on(1, { verb: "cuffing", playerId: Number(id[3]), kind: "cuff", mode: "pin" }, 10000);
      wait(2000);
      on(1, { verb: "cuffing", playerId: Number(id[3]), kind: "cuff", mode: "finish" }, 10000);
      wait(2500);
      step(`${tag}a C1 cuffs C3`, cuffs.ok && state(3).cuffed === "1", `cuffs ${cuffs.moves.join(",")}; cuffed=${state(3).cuffed}`);
      if (tag === "1") {
        const greyLines = clientLog(2).slice(before).split("\n").filter((l) => /share orglive:[^ ]* on the map at/.test(l));
        step("4d C3 cuffed: C2's copy of C3's mark turns grey (colour 13)", greyLines.some((l) => /colour 13/.test(l)), greyLines.slice(-2).join(" | ") || "none");
      }
      on(1, { verb: "stand", entityName: BOOKING, side: "e" });
      wait(2500);
      on(3, { verb: "stand", entityName: BOOKING, side: "w" });
      wait(3000);
      on(1, { verb: "look" });
      on(1, { verb: "use", className: "LF_BookingDeskBookAction", entityName: BOOKING }, 10000);
      h.setBoxes([clientBox(dir, 1)]);
      h.waitForText("Sign", 12000);
      on(1, { verb: "click", widget: "ChargeSheetRow0_Action" }, 10000);
      wait(800);
      on(1, { verb: "click", widget: "ChargeSheetSign" }, 10000);
      wait(3000);
      // The suspect takes the time (the jail-only charge offers only the cell): sweep the pitch to the desk, confirm.
      for (let i = 0; i < 6; i++) {
        let selected = false;
        for (const p of [-45, -30, -20, -55, -10]) {
          on(3, { verb: "input", action: "CharacterPitch", value: p }, 8000);
          wait(800);
          const aim = on(3, { verb: "aim", words: [] }, 10000);
          if (/selected=LF_BookingDeskAnswerAction/.test(String(aim.detail))) { selected = true; break; }
        }
        if (selected) break;
        wait(4000);
      }
      on(3, { verb: "interact", step: "confirm" }, 8000);
      wait(4000);
      on(3, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
      wait(3000);
      return { pocket0, pants0 };
    };
    const inCell = (tag, e) => {
      const s = state(3);
      step(`${tag}b C3 is in the cell with a sentence running`, Number(s.jail) > 0, `jail=${s.jail} pos=${s.pos}`);
      step(`${tag}c the prison coverall is worn (carried: ${carries(3, COVERALL)})`, carries(3, COVERALL) >= 1, lastLine(/[^\n]*\[LFDebug:PrisonProperty\][^\n]*booked [^\n]*/g));
      step(`${tag}d own clothes are in the property bag, not on the body`, e.pants0 > 0 && carries(3, "Pants_") === 0, `pants ${e.pants0} -> ${carries(3, "Pants_")}`);
      step(`${tag}e the pocket item is kept (inside the coverall)`, carries(3, "LF_Lockpick") === e.pocket0 && e.pocket0 >= 1, `lockpick ${e.pocket0} -> ${carries(3, "LF_Lockpick")}`);
    };
    const bail = (tag, e) => {
      on(3, { verb: "checkpoint", words: ["10"] }, 20000);
      wait(3000);
      on(3, { verb: "stand", entityName: PHONE }, 20000);
      wait(2500);
      on(3, { verb: "look" }, 10000);
      const pay = on(3, { verb: "use", className: "LF_JailBailAction", entityName: PHONE }, 10000);
      wait(4000);
      const s = state(3);
      step(`${tag}f bail: released`, pay.status === "ok" && (Number(s.jail) || 0) === 0, `jail=${s.jail}; ${lastLine(/[^\n]*paid bail[^\n]*/g)}`);
      step(`${tag}g own clothes are back and the coverall is gone`, carries(3, "Pants_") >= 1 && carries(3, COVERALL) === 0, `pants ${carries(3, "Pants_")}, coverall ${carries(3, COVERALL)}; ${lastLine(/[^\n]*property bag of [^\n]*handed back[^\n]*/g)}`);
      step(`${tag}h the pocket item is back in the clothes`, carries(3, "LF_Lockpick") === e.pocket0, `lockpick ${carries(3, "LF_Lockpick")}`);
    };
    let e = cuffAndBook("1", "robbery");
    inCell("1", e);
    shot(1, "jail_prisoner_seen");
    on(1, { verb: "stand", entityName: `Player${id[3]}`, side: "n" }, 20000);
    wait(3000);
    shot(1, "jail_coverall");
    bail("1", e);
    shot(3, "jail_after_bail");
    // Second booking, then the real restart in the cell.
    e = cuffAndBook("2", "robbery");
    inCell("2", e);
    const tail = JSON.stringify(steps);
    mkdirSync(join(ROOT, "tmp"), { recursive: true });
    writeFileSync(join(ROOT, "tmp", "replay-new-a-steps.json"), tail);
    console.log("RESTART: run `node agent-box/session.mjs restart`, then `replay-new-a --after-restart`.");
  }

  mkdirSync(join(ROOT, "tmp"), { recursive: true });
  const prev = existsSync(join(ROOT, "tmp", "replay-new-a-all.json")) ? JSON.parse(readFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), "utf8")) : [];
  writeFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), JSON.stringify([...prev, ...steps], null, 2));
  const failed = steps.filter((s) => !s.ok);
  console.log("");
  for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
  console.log(`SUMMARY replay-new-a ${failed.length ? "fail" : "ok"} steps=${steps.length} failed=${failed.length}`);
  return failed.length ? 1 : 0;
}

// After `session restart`: the bag must have survived. Client 3 rejoins as the same character; run as `replay-new-a-restart`.
async function runAfterRestart() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => { let r; for (let i = 0; i < 10; i++) { r = on(n, { verb: "state" }, 10000); if (r.status === "ok") break; wait(3000); } return parseState(r.detail); };
  const carries = (n, text) => { const r = on(n, { verb: "carries", words: [text] }, 10000); const m = /count=(\d+)/.exec(String(r.detail)); return r.status === "ok" && m ? Number(m[1]) : 0; };
  const serverLog = () => allServerLogs(dir);
  const lastLine = (re) => (serverLog().match(re) ?? ["none"]).slice(-1)[0];
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why: String(why ?? "") }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}: ${String(why ?? "").slice(0, 400)}`); };
  const PHONE = "Fit_saint_philippe_jail_jail_bail_phone";
  const s = state(3);
  step("3a after the restart C3 is still jailed", Number(s.jail) > 0, `jail=${s.jail} pos=${s.pos}`);
  step("3b the coverall is still worn", carries(3, "Suit_Tanker") >= 1, `coverall ${carries(3, "Suit_Tanker")}`);
  step("3c the pocket item is still in the coverall", carries(3, "LF_Lockpick") >= 1, `lockpick ${carries(3, "LF_Lockpick")}`);
  step("3d own clothes are not on the body (still in the bag)", carries(3, "Pants_") === 0, `pants ${carries(3, "Pants_")}`);
  on(3, { verb: "capture", mode: "ui", name: "replay_new_a_jail_after_restart" }, 30000);
  on(3, { verb: "checkpoint", words: ["10"] }, 20000);
  wait(3000);
  on(3, { verb: "stand", entityName: PHONE }, 20000);
  wait(2500);
  on(3, { verb: "look" }, 10000);
  const pay = on(3, { verb: "use", className: "LF_JailBailAction", entityName: PHONE }, 10000);
  wait(4000);
  const out = state(3);
  step("3e bail after the restart: released", pay.status === "ok" && (Number(out.jail) || 0) === 0, `jail=${out.jail}; ${lastLine(/[^\n]*paid bail[^\n]*/g)}`);
  step("3f own clothes are back and the coverall is gone", carries(3, "Pants_") >= 1 && carries(3, "Suit_Tanker") === 0, `pants ${carries(3, "Pants_")}, coverall ${carries(3, "Suit_Tanker")}; ${lastLine(/[^\n]*property bag of [^\n]*handed back[^\n]*/g)}`);
  step("3g the pocket item is back in the clothes", carries(3, "LF_Lockpick") >= 1, `lockpick ${carries(3, "LF_Lockpick")}`);
  on(3, { verb: "capture", mode: "ui", name: "replay_new_a_jail_restart_released" }, 30000);
  const prev = existsSync(join(ROOT, "tmp", "replay-new-a-all.json")) ? JSON.parse(readFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), "utf8")) : [];
  writeFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), JSON.stringify([...prev, ...steps], null, 2));
  const failed = steps.filter((x) => !x.ok);
  console.log(`SUMMARY replay-new-a-restart ${failed.length ? "fail" : "ok"} steps=${steps.length} failed=${failed.length}`);
  return failed.length ? 1 : 0;
}

export default {
  name: "replay-new-a",
  usage: "replay-new-a [--beat mask,safe,marks,jail] [--after-restart] [--name <shot prefix>]   (up --mission island --clients 3 --profile full)",
  run: () => (process.argv.includes("--after-restart") ? runAfterRestart() : runReplayNewA()),
};
