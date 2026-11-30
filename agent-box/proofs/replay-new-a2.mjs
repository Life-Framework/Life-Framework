import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { allServerLogs } from "./_island-kit.mjs";
import { ensureCuffs, requireBodies } from "./_preconditions.mjs";
import { armAndDraw } from "./fuel-robbery-proof.mjs";

// Replay round 2026-11-30 "new-a2" (#5211): the half of round A the harness could not play, now that it has `wear <part>`
// (put on a carried clothing item) and `revive <playerId>` (stand a downed player up). ONE island session, three clients:
//   node agent-box/session.mjs up --mission island --clients 3 --profile full --hold 40 --wait
//   node agent-box/session.mjs replay-new-a2 [--beat mask,safe,marks,jail] [--name <shot prefix>]
//   node agent-box/session.mjs restart            (only after the jail beat booked a prisoner)
//   node agent-box/session.mjs replay-new-a --after-restart     (the after-restart half, unchanged from round A)
// Client 1 is the officer, client 2 the masked crew member and gang founder, client 3 the second crew member, the gang
// member who goes down, comes back, is cuffed, and is the prisoner. Beats, in this order because state carries over:
//   mask  (#5543)  C2 buys the heist mask from Marcel, wears it (`wear LF_HeistMask`), a picture of it worn.
//   safe  (#5567)  C2 and C3 armed at the supermarket crew safe; the officer clocks OFF, the start is refused; clocks on,
//                  C2 (masked) starts, the crime report must say the face was hidden; hold, take.
//   marks (#5474)  C2 founds a gang, C3 joins; C3 downed (`hurt`): grey; `revive`: green again.
//   jail  (#5560)  C3 cuffed (the mark's state), booked at the desk with a STANDING suspect: coverall on, pocket item kept,
//                  clothes in the bag; bail: clothes back; booked again, then `session restart`.
async function runReplayNewA2() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : dflt; };
  const prefix = flag("--name", "replay_new_a2");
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
  const press = (n, className, entityName) => { const r = on(n, { verb: "use", className, entityName }, 10000); wait(6000); return r; };
  const lastLine = (re, log = serverLog()) => (log.match(re) ?? ["none"]).slice(-1)[0];
  const markLines = (since) => clientLog(2).slice(since).split("\n").filter((l) => /share orglive:[^ ]* on the map at/.test(l));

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
  const clockIn = () => {
    on(1, { verb: "stand", entityName: DESK });
    wait(2500);
    on(1, { verb: "look" });
    if (state(1).duty !== "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
    wait(3000);
    return state(1).duty;
  };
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
  step("0 the officer (client 1) is on duty", clockIn() === "1", `duty=${state(1).duty}`);

  // ---------------- (b) The heist mask ----------------
  if (beats.includes("mask")) {
    on(2, { verb: "checkpoint", words: ["10"] }, 20000);
    wait(3000);
    const cash0 = Number(state(2).cash) || 0;
    on(2, { verb: "stand", entityName: MARCEL }, 20000);
    wait(3000);
    on(2, { verb: "look" }, 10000);
    // The south table: gang_radio, pistol_m9, carton, jeans, leaf_seeds, heist_mask (index 5), no tier on the mask.
    press(2, "LF_OutpostStockBuyAction__5", MARCEL);
    wait(2000);
    const cash1 = Number(state(2).cash) || 0;
    step("b1 buy the rubber face mask for $90", /bought heist_mask at the outpost for 90/.test(serverLog()) && cash0 - cash1 === 90, `cash ${cash0} -> ${cash1}`);
    step("b2 the mask is in the pack", carries(2, "HeistMask") >= 1, `count=${carries(2, "HeistMask")}`);
    const before = on(2, { verb: "wear", words: ["list"] }, 10000);
    console.log(`  worn before: ${before.detail}`);
    shot(2, "mask_before_wear");
    const wearReply = on(2, { verb: "wear", words: ["LF_HeistMask"] }, 15000);
    wait(3500);
    const after = on(2, { verb: "wear", words: ["list"] }, 10000);
    step("b3 `wear LF_HeistMask` puts it on: the loadout lists it, the old hat is off", wearReply.status === "ok" && /HeistMask/.test(String(after.detail)) && !/FlatCap|Hat_/.test(String(after.detail)), `wear: ${wearReply.detail}; worn after: ${after.detail}`);
    step("b4 the swapped hat is in the pack, not lost", carries(2, "Hat_") >= 1 || carries(2, "FlatCap") >= 1, `Hat_ ${carries(2, "Hat_")}`);
    // A picture of it worn: the officer faces the buyer, then the buyer's own view.
    on(1, { verb: "stand", entityName: `Player${id[2]}` }, 20000);
    wait(3500);
    shot(1, "mask_worn_officer_view");
    shot(2, "mask_worn_own_view");
  }

  // ---------------- (d) + (b) The crew safe: no officer, then the masked start ----------------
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
    // The officer clocks off: nobody is on duty.
    on(1, { verb: "stand", entityName: DESK });
    wait(2500);
    on(1, { verb: "look" });
    if (state(1).duty === "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
    wait(3000);
    const off = state(1).duty;
    step("d1 the officer is off duty (no police on duty)", off !== "1", `duty=${off}`);
    on(2, { verb: "stand", entityName: SAFE, side: "w" }, 15000);
    wait(2500);
    const noOfficerFrom = serverLog().length;
    press(2, "LF_CrewRobSafeStartAction", SAFE);
    const refusedLog = serverLog().slice(noOfficerFrom);
    step("d2 start with no officer on duty is refused", /robbery refused: not enough police on duty/.test(refusedLog) && !/crew safe job begins/.test(refusedLog), lastLine(/[^\n]*(robbery refused|crew safe job begins)[^\n]*/g, refusedLog));
    shot(2, "safe_refused_no_officer");
    step("d3 the refusal left nobody wanted", (Number(state(2).wanted) || 0) === 0 && (Number(state(3).wanted) || 0) === 0, `wanted ${state(2).wanted}/${state(3).wanted}`);

    step("d4 the officer clocks back in", clockIn() === "1", `duty=${state(1).duty}`);
    on(2, { verb: "stand", entityName: SAFE, side: "w" }, 15000);
    on(3, { verb: "stand", entityName: SAFE, side: "s" }, 15000);
    wait(3000);
    const jobFrom = serverLog().length;
    press(2, "LF_CrewRobSafeStartAction", SAFE);
    const log1 = serverLog().slice(jobFrom);
    step("d5 with one officer on duty the masked starter's job begins", /crew safe job begins: 2 in the crew/.test(log1), lastLine(/[^\n]*crew safe job begins[^\n]*/g, log1));
    const reports = log1.match(/[^\n]*crime report #\d+ [^\n]*clothing='[^\n]*/g) ?? [];
    const hidden = reports.filter((l) => /FaceHidden|face hidden/i.test(l));
    step("b5 a crime report from the masked crew member says the face was hidden", hidden.length >= 1, hidden[0] ?? reports.join(" | ") ?? "no crime report");
    const dispatched = lastLine(/[^\n]*dispatch received #\d+[^\n]*/g, clientLog(1));
    step("b6 the officer's dispatch line carries the same note", /FaceHidden|face hidden/i.test(dispatched), dispatched);
    shot(1, "mask_dispatch_officer");
    press(3, "LF_CrewRobSafeHoldAction", SAFE);
    press(2, "LF_CrewRobSafeHoldAction", SAFE);
    wait(25000);
    press(2, "LF_CrewRobSafeTakeAction", SAFE);
    step("d6 the job pays out so the safe is clear again", /crew job ends: take \d+, paid \d+ among 2/.test(serverLog().slice(jobFrom)), lastLine(/[^\n]*crew job ends[^\n]*/g, serverLog().slice(jobFrom)));
  }

  // ---------------- (c) Gang mark states ----------------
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
    const live = lastLine(/[^\n]*share orglive:[^ ]* on the map at [^\n]*colour \d+/g, clientLog(2));
    step("c1 gang of two; C2's map holds C3's live mark, green (colour 5)", /colour 5$/.test(live.trim()), live);
    // Downed.
    let from = clientLog(2).length;
    on(1, { verb: "hurt", player: id[3], kind: "fall" }, 10000);
    wait(12000);
    const downed = state(3).downed;
    const grey = markLines(from);
    step("c2 C3 downed: C2's copy of C3's mark turns grey (colour 13)", downed === "1" && grey.some((l) => /colour 13/.test(l)), `downed=${downed}; client 2 lines: ${grey.slice(-2).join(" | ") || "none"}`);
    shot(2, "marks_downed_c2_view");
    // Revived.
    from = clientLog(2).length;
    const rev = on(1, { verb: "revive", words: [String(id[3])] }, 10000);
    wait(12000);
    const s3 = state(3);
    const green = markLines(from);
    step("c3 `revive`: C3 is up again (not downed, life ALIVE)", rev.status === "ok" && s3.downed === "0" && !/INCAPACITATED/.test(String(s3.life)), `revive=${rev.status} ${rev.detail}; downed=${s3.downed} life=${s3.life}`);
    step("c4 revived: C2's copy of C3's mark is green again (colour 5)", green.length > 0 && /colour 5/.test(green.slice(-1)[0]), green.slice(-2).join(" | ") || "none");
    shot(2, "marks_revived_c2_view");
  }

  // ---------------- (a) Prison clothes ----------------
  if (beats.includes("jail")) {
    // The suspect answers the offer with the interact key as a player does: sweep the pitch to the desk, scroll to the
    // "take the time" row, confirm (booking-desk-proof `answer`).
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
      } while (!selected() && Date.now() - started < 40000);
      for (let i = 0; i < 3 && !/min/.test((/ name=(.*?) menu=/.exec(String(aim.detail)) ?? [0, ""])[1]); i++) {
        on(n, { verb: "interact", step: "next" }, 8000);
        wait(700);
        aim = on(n, { verb: "aim", words: [] }, 10000);
      }
      const r = on(n, { verb: "interact", step: "confirm" }, 8000);
      wait(4000);
      on(n, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
      wait(3000);
      return { r, selected: selected(), aim: String(aim.detail) };
    };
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
      step(`a${tag}0 C1 cuffs C3 (standing, revived)`, cuffs.ok && state(3).cuffed === "1" && state(3).downed === "0", `cuffs ${cuffs.moves.join(",")}; cuffed=${state(3).cuffed} downed=${state(3).downed}`);
      if (tag === "1") {
        wait(7000);
        const lines = markLines(before);
        step("c5 cuffed: the mark's state (a cuff is custody: grey, colour 13)", lines.some((l) => /colour 13/.test(l)), lines.slice(-3).join(" | ") || "none: no mark line after the cuffs");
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
      const ans = answer(3);
      step(`a${tag}1 the standing suspect answers the offer`, ans.selected, ans.aim.slice(0, 200));
      return { pocket0, pants0 };
    };
    const inCell = (tag, e) => {
      const s = state(3);
      step(`a${tag}2 C3 is in the cell with a sentence running`, Number(s.jail) > 0, `jail=${s.jail} pos=${s.pos}`);
      step(`a${tag}3 the prison coverall is worn (carried: ${carries(3, COVERALL)})`, carries(3, COVERALL) >= 1, lastLine(/[^\n]*\[LFDebug:PrisonProperty\][^\n]*booked [^\n]*/g));
      step(`a${tag}4 own clothes are in the property bag, not on the body`, e.pants0 > 0 && carries(3, "Pants_") === 0, `pants ${e.pants0} -> ${carries(3, "Pants_")}`);
      step(`a${tag}5 the pocket item is kept (inside the coverall)`, carries(3, "LF_Lockpick") === e.pocket0 && e.pocket0 >= 1, `lockpick ${e.pocket0} -> ${carries(3, "LF_Lockpick")}`);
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
      step(`a${tag}6 bail: released`, pay.status === "ok" && (Number(s.jail) || 0) === 0, `jail=${s.jail}; ${lastLine(/[^\n]*paid bail[^\n]*/g)}`);
      step(`a${tag}7 own clothes are back and the coverall is gone`, carries(3, "Pants_") >= 1 && carries(3, COVERALL) === 0, `pants ${carries(3, "Pants_")}, coverall ${carries(3, COVERALL)}; ${lastLine(/[^\n]*property bag of [^\n]*handed back[^\n]*/g)}`);
      step(`a${tag}8 the pocket item is back in the clothes`, carries(3, "LF_Lockpick") === e.pocket0, `lockpick ${carries(3, "LF_Lockpick")}`);
    };
    // --from-cell: C3 is already booked and serving (a first booking missed its answer row); take the pictures and bail from there.
    let e = process.argv.includes("--from-cell") ? { pocket0: carries(3, "LF_Lockpick"), pants0: 1 } : cuffAndBook("1", "robbery");
    if (!process.argv.includes("--from-cell")) inCell("1", e);
    else step("a1x C3 is already in the cell wearing the coverall", Number(state(3).jail) > 0 && carries(3, COVERALL) >= 1, `jail=${state(3).jail} coverall=${carries(3, COVERALL)}`);
    on(1, { verb: "stand", entityName: `Player${id[3]}`, side: "n" }, 20000);
    wait(3000);
    shot(1, "jail_coverall_officer_view");
    shot(3, "jail_coverall_own_view");
    bail("1", e);
    shot(3, "jail_after_bail");
    e = cuffAndBook("2", "robbery");
    inCell("2", e);
    shot(3, "jail_second_booking");
    mkdirSync(join(ROOT, "tmp"), { recursive: true });
    console.log("RESTART: run `node agent-box/session.mjs restart`, then `replay-new-a --after-restart`.");
  }

  mkdirSync(join(ROOT, "tmp"), { recursive: true });
  const prev = existsSync(join(ROOT, "tmp", "replay-new-a-all.json")) ? JSON.parse(readFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), "utf8")) : [];
  writeFileSync(join(ROOT, "tmp", "replay-new-a-all.json"), JSON.stringify([...prev, ...steps], null, 2));
  const failed = steps.filter((s) => !s.ok);
  console.log("");
  for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
  console.log(`SUMMARY replay-new-a2 ${failed.length ? "fail" : "ok"} steps=${steps.length} failed=${failed.length}`);
  return failed.length ? 1 : 0;
}

export default {
  name: "replay-new-a2",
  usage: "replay-new-a2 [--beat mask,safe,marks,jail] [--name <shot prefix>]   (up --mission island --clients 3 --profile full; the after-restart half is `replay-new-a --after-restart`)",
  run: () => runReplayNewA2(),
};
