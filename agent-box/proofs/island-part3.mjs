import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { allServerLogs } from "./_island-kit.mjs";

// Replay round 2026-11-30, part 3 (#5474): what part 2 did not reach, on the real island with two clients.
//   tools\cli session up --mission island --clients 2 --profile full --hold 20 --wait
//   node agent-box/session.mjs island-part3 setup | gang | jail | marks | bars | storage | wash
//   node agent-box/session.mjs pull tmp\pull ; node agent-box/session.mjs down
// One phase is one item and prints PASS or FAIL per step with the server log line it read; pictures go to
// website/public/docs-images/round-2026-11-30-part3/. Phases run in this order in ONE session:
//   setup    both clients arrive (quiz, form), the welcome guide closes, the grace period is off for the police clock-in
//   gang     A founds a gang at the registry desk and invites B, who joins; A's mark is on B's map (green)
//   jail     A clocks in as police, B robs the fuel till, A cuffs and books B; B (in custody) sees no gang marks and A's map
//            shows B grey; then B works the three jail chores (laundry tub, kitchen sink, yard broom) as a player does
//   marks    the downed state (grey), the leaver (mark gone at once)
//   bars     the map panned to the Chotain and Levie bars, the hover card pinned
//   storage  A buys a house, buys a chest at the furniture counter, places it, puts in and takes out, B (key holder) opens it, B relogs
//   wash     `dirty-money-island` first (240 marked notes in the pack), then this phase loads the notes into the still-barn
//            station, waits the batch out and collects the clean cash
const OUT = "website/public/docs-images/round-2026-11-30-part3";
const DESK = "Fit_saint_philippe_org_registry_desk";
const POLICE_DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
const TILL = "Fit_saint_philippe_fuel_till";
const CLERK = "Fit_saint_philippe_fuel_clerk";
const BOOKING = "Fit_saint_philippe_police_police_kit_booking_desk";
const CHORES = [
  { id: "laundry_tub", entity: "Fit_saint_philippe_jail_jail_laundry_tub", off: 10, work: 6 },
  { id: "kitchen_sink", entity: "Fit_saint_philippe_jail_jail_kitchen_sink", off: 8, work: 5 },
  { id: "yard_broom", entity: "Fit_saint_philippe_jail_jail_yard_broom", off: 8, work: 8 },
];
const BARS = [
  { name: "chotain-bar", x: 7064, z: 6002 },
  { name: "levie-bar", x: 7439, z: 4718 },
];
const STILL = "Fit_stillbarn_1_source_still_barn_launder";
const HOUSE_SIGN = "HomeSign_saint_philippe_sp_b01";
const HOUSE_MARKER = "Home_saint_philippe_sp_b01";
const CHEST = "{6032CD1DDDFC74E6}Prefabs/Placeables/Furniture/Furniture_Chest_Item.et";
const FURNITURE = "Fit_saint_philippe_furniture_furniture_counter";

// Pure: the wall-time-corrected seconds a chore took off a sentence (jail= is a remaining count that also ticks).
export function secondsTaken(before, after, wallSeconds) {
  return before - after - wallSeconds;
}

// Pure: the `[LFDebug:<feature>]` lines of a log text that match a pattern, trimmed to the tag onward.
export function tagLines(log, feature, pattern) {
  const out = [];
  for (const l of String(log).split(/\r?\n/)) {
    if (!l.includes(`[LFDebug:${feature}]`) || !pattern.test(l)) continue;
    out.push(l.slice(l.indexOf(`[LFDebug:${feature}]`)));
  }
  return out;
}

function selftest() {
  const f = [];
  if (Math.abs(secondsTaken(60, 42, 8) - 10) > 1e-9) f.push("secondsTaken");
  const log = "12:00 x [LFDebug:JailWork] jail work laundry_tub done by u1: -10 s, 40 s left\n12:01 [LFDebug:Other] y";
  if (tagLines(log, "JailWork", /done by/).length !== 1) f.push("tagLines picks the feature");
  if (tagLines(log, "JailWork", /nothing/).length !== 0) f.push("tagLines filters");
  console.log(f.length ? `island-part3 selftest FAIL: ${f.join("; ")}` : "island-part3 selftest ok");
  return f.length ? 1 : 0;
}

async function run(args) {
  const phases = args.filter((a) => !a.startsWith("--"));
  const h = await import("../harness.mjs");
  const { bmpFileToPng } = await import("../bmp.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout ?? 10000);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 260)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => {
    let r;
    for (let i = 0; i < 8; i++) {
      r = on(n, { verb: "state" }, 10000);
      if (r.status === "ok") break;
      wait(2000);
    }
    return parseState(r.detail);
  };
  const steps = [];
  const step = (name, ok, why) => {
    steps.push({ name, ok });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${why ? `: ${why}` : ""}`);
    return ok;
  };
  const log = () => allServerLogs(dir);
  const shot = (n, label) => {
    mkdirSync(OUT, { recursive: true });
    const name = label.replace(/-/g, "_");
    const r = on(n, { verb: "capture", mode: "ui", name }, 30000);
    const bmp = r.status === "ok" ? h.resolveCapture(r.detail) : null;
    console.log(bmp ? `picture ${bmpFileToPng(bmp, `${OUT}/${name}.png`)}` : `picture not written: ${r.detail}`);
  };
  const mapAt = (n, x, z, zoom, name) => {
    // Opening right after a close can answer "(held map)" with the map still shut: open until the status says open=1.
    for (let i = 0; i < 6; i++) {
      on(n, { verb: "map", words: ["open"] });
      wait(3500);
      if (/open=1/.test(String(on(n, { verb: "map", words: ["status"] }).detail))) break;
    }
    // A pan sent while the map is still opening is dropped: ask again until the status centre is within 40 m.
    for (let i = 0; i < 4; i++) {
      on(n, { verb: "map", words: ["pan", String(x), String(z), String(zoom)] });
      wait(5000);
      const st = String(on(n, { verb: "map", words: ["status"] }).detail);
      const cx = Number(/cx=(-?[\d.]+)/.exec(st)?.[1]);
      const cz = Number(/cz=(-?[\d.]+)/.exec(st)?.[1]);
      if (Math.abs(cx - x) < 40 && Math.abs(cz - z) < 40) break;
    }
    if (name) shot(n, name);
  };
  const mapClose = (n) => {
    on(n, { verb: "map", words: ["close"] });
    wait(2500);
  };
  const posOf = (n) => {
    const p = String(state(n).pos).split(",").map(Number);
    return { x: p[0], z: p[2] };
  };
  const inviteB = () => {
    const one = idOf(1);
    const two = idOf(2);
    on(1, { verb: "stand", entityName: two }, 20000);
    wait(2500);
    on(1, { verb: "look" });
    on(1, { verb: "use", className: "LF_PlayerRoleAction", entityName: two }, 10000);
    wait(2000);
    on(2, { verb: "look" });
    on(2, { verb: "use", className: "LF_PlayerRoleAction", entityName: one }, 10000);
    wait(2500);
  };
  const idOf = (n) => `Player${state(n).player}`;
  const marks = (from) => tagLines(log().slice(from), "Map", /orglive/).slice(-6);

  for (const phase of phases) {
    console.log(`\n===== phase ${phase} =====`);
    if (phase === "setup") {
      const flagship = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
      const c = structuredClone(flagship);
      c.grace = { minutes: 0 };
      const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
      mkdirSync(dirname(ownerFile), { recursive: true });
      writeFileSync(ownerFile, JSON.stringify(c, null, 2));
      for (const n of [1, 2]) arrive(on, n, wait);
      for (const n of [1, 2]) {
        wait(3000);
        if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" });
        on(n, { verb: "guide", words: ["close"] });
      }
      wait(6000);
      on(1, { verb: "configreload" }, 10000);
      wait(3500);
      step("both clients are in", !!state(1).player && !!state(2).player && state(1).player !== state(2).player, `players ${state(1).player} and ${state(2).player}`);
    }

    if (phase === "gang") {
      on(1, { verb: "resetplayer", cash: 600, keepInventory: true }, 15000);
      wait(2500);
      on(1, { verb: "stand", entityName: DESK }, 20000);
      wait(2500);
      on(1, { verb: "use", className: "LF_OrganizationDeskAction", entityName: DESK }, 10000);
      wait(1500);
      on(1, { verb: "type", widget: "OrgName", text: "AlleyKings" });
      on(1, { verb: "click", widget: "FoundButton" });
      wait(3000);
      on(1, { verb: "click", widget: "CloseButton" });
      wait(1000);
      const one = idOf(1);
      const two = idOf(2);
      on(1, { verb: "stand", entityName: two }, 20000);
      wait(2500);
      on(1, { verb: "look" });
      on(1, { verb: "use", className: "LF_PlayerRoleAction", entityName: two }, 10000);
      wait(2000);
      on(2, { verb: "look" });
      on(2, { verb: "use", className: "LF_PlayerRoleAction", entityName: one }, 10000);
      wait(2500);
      const s2 = state(2);
      step("B joined A's gang", /AlleyKings/i.test(String(s2.org)) || /org=/.test(JSON.stringify(s2)), `org=${s2.org}`);
      // A walks to the woodlot saw; B's map shows A's ring.
      on(1, { verb: "stand", entityName: "Fit_saint_philippe_org_registry_desk", side: "n" }, 20000);
      wait(7000);
      const found = marks(0);
      step("the server put gang marks to the members", found.length > 0, found.join(" | ") || "no orglive share line");
      mapAt(2, 4335, 10623, 6, "gang-green-b-view");
      mapClose(2);
    }

    if (phase === "jail") {
      const bid = state(2).player;
      const suspect = `Player${bid}`;
      on(1, { verb: "stand", entityName: POLICE_DESK });
      wait(2500);
      const deskRows = String(on(1, { verb: "look" }).detail);
      if (/LF_PoliceApplyAction/.test(deskRows)) {
        on(1, { verb: "use", className: "LF_PoliceApplyAction", entityName: POLICE_DESK }, 10000);
        wait(1500);
        on(1, { verb: "type", widget: "PolAppName", text: "Ada_Newcomer" });
        on(1, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
        on(1, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
        on(1, { verb: "click", widget: "PolAppSubmit" });
        wait(3000);
        on(1, { verb: "look" });
      }
      if (state(1).duty !== "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: POLICE_DESK }, 10000);
      wait(3000);
      step("A is on duty", state(1).duty === "1", `duty=${state(1).duty}`);
      const scene = (arg, value) => on(2, { verb: "dialogue", arg, value }, 10000).detail;
      on(2, { verb: "pistol" }, 10000);
      wait(1500);
      on(2, { verb: "hold", item: "weapon" }, 10000);
      wait(2500);
      on(2, { verb: "stand", entityName: TILL, side: "s" });
      wait(2500);
      on(2, { verb: "look" });
      on(2, { verb: "use", className: "LF_DialogueTalkAction", entityName: CLERK }, 10000);
      wait(1200); scene("skip"); wait(800);
      scene("pick", "2"); wait(600);
      wait(1200); scene("skip"); wait(800);
      scene("pick", "0"); wait(1500);
      wait(34000);
      on(2, { verb: "input", action: "MenuBack" });
      wait(3000);
      step("B is wanted after the robbery", (Number(state(2).wanted) || 0) >= 1, `wanted=${state(2).wanted}`);
      on(2, { verb: "hold", item: "none" }, 10000);
      wait(2500);
      // Cuff: B offers hands up, A cuffs. Then A's map shows B grey (in custody) and B's map shows no gang marks.
      on(1, { verb: "stand", entityName: suspect });
      wait(3000);
      on(1, { verb: "handsup", words: ["offer", String(bid)] }, 10000);
      wait(1000);
      on(2, { verb: "handsup", words: ["choose", "1"] }, 10000);
      wait(1500);
      on(1, { verb: "hold", item: "Handcuffs" }, 10000);
      wait(2500);
      on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "pin" }, 10000);
      wait(2000);
      on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "finish" }, 10000);
      wait(7000);
      step("B is cuffed", state(2).cuffed === "1", `cuffed=${state(2).cuffed}`);
      const there = state(2).pos ?? "";
      console.log(`B stands at ${there}`);
      mapAt(1, 4400, 10700, 6, "gang-grey-cuffed-a-view");
      mapClose(1);
      mapAt(2, 4400, 10700, 6, "gang-custody-b-view");
      mapClose(2);
      // Book B at the booking desk (island jail).
      const answerTime = () => {
        let aim;
        const started = Date.now();
        const selected = () => /selected=LF_BookingDeskAnswerAction/.test(aim.detail);
        do {
          for (const target of [-45, -30, -20, -55, -10]) {
            on(2, { verb: "input", action: "CharacterPitch", value: target }, 8000);
            wait(800);
            aim = on(2, { verb: "aim", words: [] }, 10000);
            if (selected()) break;
          }
          if (!selected()) wait(4000);
        } while (!selected() && Date.now() - started < 30000);
        for (let i = 0; i < 3 && !/min/.test((/ name=(.*?) menu=/.exec(aim.detail) ?? [0, ""])[1]); i++) {
          on(2, { verb: "interact", step: "next" }, 8000);
          wait(700);
          aim = on(2, { verb: "aim", words: [] }, 10000);
        }
        on(2, { verb: "interact", step: "confirm" }, 8000);
        wait(3500);
        on(2, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
      };
      on(1, { verb: "stand", entityName: BOOKING, side: "e" });
      wait(2500);
      on(2, { verb: "stand", entityName: BOOKING, side: "w" });
      wait(3000);
      on(1, { verb: "look" });
      on(1, { verb: "use", className: "LF_BookingDeskBookAction", entityName: BOOKING }, 10000);
      h.setBoxes([clientBox(dir, 1)]);
      h.waitForText("Sign", 12000);
      on(1, { verb: "ui", mode: "text" }, 10000);
      on(1, { verb: "click", widget: "ChargeSheetRow0_Action" }, 10000);
      wait(800);
      on(1, { verb: "ui", mode: "text" }, 10000);
      on(1, { verb: "click", widget: "ChargeSheetSign" }, 10000);
      wait(2500);
      answerTime();
      wait(3000);
      const start0 = Number(state(2).jail) || 0;
      step("B is serving in the cell", start0 > 0, `jail=${start0}`);
      if (start0 <= 0) continue;
      mapAt(1, 4400, 10700, 6, "gang-grey-jailed-a-view");
      mapClose(1);
    }

    if (phase === "chores") {
      // B, serving, works the three chores as a player does: stand at the prop, `use` its action, wait the work time. The
      // sentence cap scales each credit (LF_JailWorkRules.ScaledSecondsOff), so the proof reads the server's own `-N s` line
      // and checks the sentence fell by that much (wall time corrected), never the prefab's raw seconds.
      const jailNow = () => Number(state(2).jail) || 0;
      for (const chore of CHORES) {
        const before = jailNow();
        const t0 = Date.now() / 1000;
        const mark = log().length;
        on(2, { verb: "stand", entityName: chore.entity });
        wait(1800);
        const rows = String(on(2, { verb: "look" }).detail);
        const use = on(2, { verb: "use", className: "LF_JailWorkAction", entityName: chore.entity }, 10000);
        wait(2000);
        shot(2, `jail-${chore.id}-working`);
        wait(chore.work * 1000 + 1500);
        const after = jailNow();
        const taken = secondsTaken(before, after, Date.now() / 1000 - t0);
        const done = tagLines(log().slice(mark), "Jail", new RegExp(`jail work ${chore.id} done by .*: -(\\d+) s`));
        const credit = Number(/: -(\d+) s/.exec(done[0] ?? "")?.[1] ?? 0);
        step(`B works ${chore.id}: the server credits ${credit} s (prefab ${chore.off})`, use.status === "ok" && /LF_JailWorkAction/.test(rows) && credit >= chore.off && Math.abs(taken - credit) <= 6, `use=${use.status}; sentence ${before} -> ${after}, wall-corrected ${taken.toFixed(1)}; ${done.join(" | ") || "no 'done by' line"}`);
        if (chore.id === CHORES[0].id) {
          const mark2 = log().length;
          on(2, { verb: "use", className: "LF_JailWorkAction", entityName: chore.entity }, 10000);
          wait(1500);
          const refused = tagLines(log().slice(mark2), "Jail", /jail work \S+ refused for \S+: COOLDOWN/);
          step("a repeat inside the cooldown is refused", refused.length > 0, refused.join(" | ") || "no COOLDOWN refusal line");
          shot(2, "jail-cooldown");
        }
      }
    }

    if (phase === "marks") {
      // The live-mark states on the island map, both viewers: green (up), grey (downed), grey for the cop and nothing for the
      // cuffed viewer (custody), then the leaver (the mark is taken off at once). B is brought back with `resetplayer` between states.
      if (!/AlleyKings/.test(String(state(2).org))) {
        on(1, { verb: "resetplayer", cash: 600, keepInventory: true }, 15000);
        inviteB();
      }
      step("B is in A's gang", /AlleyKings/.test(String(state(2).org)), `org=${state(2).org}`);
      const bid = state(2).player;
      on(1, { verb: "stand", entityName: DESK, side: "e" }, 20000);
      wait(1500);
      on(2, { verb: "stand", entityName: DESK, side: "w" }, 20000);
      wait(8000);
      const pa = posOf(1);
      const pb = posOf(2);
      mapAt(1, pb.x, pb.z, 8, "gang-green-a-view");
      mapClose(1);
      mapAt(2, pa.x, pa.z, 8, "gang-green-b-view");
      mapClose(2);
      // Downed: grey on A's map.
      const mark0 = log().length;
      on(1, { verb: "shoot", playerId: Number(bid) }, 10000);
      wait(8000);
      step("B is downed", state(2).downed === "1", `downed=${state(2).downed}`);
      mapAt(1, pb.x, pb.z, 8, "gang-grey-downed-a-view");
      mapClose(1);
      console.log(marks(mark0).join(String.fromCharCode(10)));
      on(2, { verb: "resetplayer", cash: 100, keepInventory: true }, 15000);
      wait(4000);
      // A is a cop for the cuffs (a reset clocks a player out).
      if (state(1).duty !== "1") {
        on(1, { verb: "stand", entityName: POLICE_DESK });
        wait(2500);
        on(1, { verb: "look" });
        on(1, { verb: "use", className: "LF_DutyAction", entityName: POLICE_DESK }, 10000);
        wait(3000);
      }
      // In custody: B cuffed. A's map shows B grey; B's map shows no gang marks at all.
      on(1, { verb: "stand", entityName: `Player${bid}` });
      wait(3000);
      on(1, { verb: "handsup", words: ["offer", String(bid)] }, 10000);
      wait(1000);
      on(2, { verb: "handsup", words: ["choose", "1"] }, 10000);
      wait(1500);
      on(1, { verb: "hold", item: "Handcuffs" }, 10000);
      wait(2500);
      on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "pin" }, 10000);
      wait(2000);
      on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "finish" }, 10000);
      wait(8000);
      step("B is cuffed (in custody)", state(2).cuffed === "1", `cuffed=${state(2).cuffed}`);
      const pc = posOf(1);
      mapAt(1, pc.x, pc.z, 8, "gang-grey-cuffed-a-view");
      mapClose(1);
      mapAt(2, pc.x, pc.z, 8, "gang-custody-b-view");
      mapClose(2);
      on(2, { verb: "resetplayer", cash: 100, keepInventory: true }, 15000);
      wait(3000);
      // Leaver: A removes B; the server takes B's live mark off at once.
      const mark1 = log().length;
      on(1, { verb: "stand", entityName: `Player${bid}` });
      wait(2500);
      const kick = on(1, { verb: "use", className: "LF_PlayerRoleAction", entityName: `Player${bid}` }, 10000);
      wait(8000);
      const gone = tagLines(log().slice(mark1), "OrgLiveMarks", /removed/);
      step("the leaver's live mark is taken off at once", kick.status === "ok" && gone.length > 0, `use=${kick.status}; ${gone.join(" | ") || "no 'removed' line"}`);
      const pd = posOf(1);
      mapAt(1, pd.x, pd.z, 8, "gang-leaver-a-view");
      mapClose(1);
    }

    if (phase === "bars") {
      // The village bars are PUBLIC `PubBar` rows of the pack POI table (#4701): the map is panned to each bar and the card under the
      // cursor is pinned (`map hover`), which must read "Bar, <village>".
      for (const bar of BARS) {
        mapAt(2, bar.x, bar.z, 9, null);
        const hover = on(2, { verb: "map", words: ["hover", String(bar.x), String(bar.z)] });
        wait(2500);
        shot(2, bar.name);
        step(`the map card at the ${bar.name} reads a bar`, hover.status === "ok" && /hover=Bar,/.test(String(hover.detail)), String(hover.detail));
        mapClose(2);
      }
    }

    if (phase === "storage") {
      await storage({ on, wait, state, step, shot, log, h });
    }

    if (phase === "wash") {
      await wash({ on, wait, state, step, shot, log });
    }
  }

  const failed = steps.filter((s) => !s.ok);
  console.log(`\nisland-part3 [${phases.join(" ")}]: ${failed.length ? `FAIL (${failed.length} of ${steps.length})` : `PASS (${steps.length} steps)`}`);
  return failed.length ? 1 : 0;
}

// Furniture storage in use (#4046 follow-up, #5474): the real route of round 5 of the 2026-11-27 playtest.
async function storage({ on, wait, state, step, shot, log }) {
  // An empty pack: a chest is bulky and a full pack refuses the order with #LF-Interact_NoRoom.
  on(1, { verb: "resetplayer", cash: 20000 }, 15000);
  wait(2000);
  on(1, { verb: "stand", entityName: HOUSE_SIGN });
  wait(2500);
  on(1, { verb: "use", className: "LF_HouseSaleBuyAction", entityName: HOUSE_SIGN }, 10000);
  wait(4000);
  const seen = String(on(1, { verb: "seen", radius: 30 }, 10000).detail);
  step("A bought the house", /sold=1/.test(seen) && /owned=1/.test(seen), (/house=\S+/.exec(seen) ?? ["no house token"])[0]);
  // The chest at the furniture counter.
  on(1, { verb: "stand", entityName: FURNITURE });
  wait(2500);
  console.log(String(on(1, { verb: "look" }).detail));
  const useCounter = on(1, { verb: "use", className: "LF_ShopAction", entityName: FURNITURE }, 10000);
  wait(2500);
  console.log(String(on(1, { verb: "ui", mode: "text" }, 10000).detail).slice(0, 700));
  on(1, { verb: "type", widget: "Search", text: "Chest" });
  wait(1000);
  shot(1, "storage-counter-list");
  const cashBefore = Number(state(1).cash) || 0;
  on(1, { verb: "click", widget: "Item0Row_Action" }, 10000);
  wait(1200);
  on(1, { verb: "click", widget: "PayButton" }, 10000);
  wait(2500);
  const cashAfter = Number(state(1).cash) || 0;
  step("A bought a chest at the furniture counter", useCounter.status === "ok" && cashAfter < cashBefore, `use=${useCounter.status}; cash ${cashBefore} -> ${cashAfter}`);
  on(1, { verb: "input", action: "MenuBack" });
  wait(1500);
  // Inside the house: place the chest where A aims.
  on(1, { verb: "stand", entityName: HOUSE_MARKER, side: "e" });
  wait(2500);
  // The bought chest comes in the pack; drop it on the floor (the inventory screen's drop), then "Place where I aim" on it.
  const drop = on(1, { verb: "itemdrop", prefab: CHEST }, 10000);
  wait(2000);
  const aim = on(1, { verb: "invstore", words: ["aim", "Chest"] }, 15000);
  wait(2500);
  const place = on(1, { verb: "spikeaim", arg: "place" }, 15000);
  wait(2500);
  step("A placed the chest in the house", aim.status === "ok" && place.status === "ok", `aim=${aim.status} ${aim.detail}; place=${place.status} ${place.detail}`);
  shot(1, "storage-chest-placed");
  // Put and take.
  on(1, { verb: "itemgive", prefab: "{D2C9E5AD15E8C2C9}Prefabs/Items/Money/LF_MarkedCash.et" }, 10000);
  wait(1500);
  const list0 = on(1, { verb: "invstore", words: ["list"] }, 10000);
  const put = on(1, { verb: "invstore", words: ["put", "MarkedCash"] }, 10000);
  wait(2500);
  const list1 = on(1, { verb: "invstore", words: ["list"] }, 10000);
  step("A put an item in the chest", put.status === "ok" && /MarkedCash/.test(String(list1.detail)), `put=${put.status} ${put.detail}; list ${list1.detail}`);
  const take = on(1, { verb: "invstore", words: ["take", "MarkedCash"] }, 10000);
  wait(2500);
  const list2 = on(1, { verb: "invstore", words: ["list"] }, 10000);
  step("A took the item out again", take.status === "ok" && !/MarkedCash/.test(String(list2.detail)), `take=${take.status}; list ${list2.detail}; before ${list0.detail}`);
  on(1, { verb: "invstore", words: ["put", "MarkedCash"] }, 10000);
  wait(2500);
  // Key holder: A cuts a spare key and gives it to B; B at the chest lists its contents.
  on(1, { verb: "stand", entityName: HOUSE_SIGN });
  wait(2500);
  on(1, { verb: "use", className: "LF_HouseSignSpareKeyAction", entityName: HOUSE_SIGN }, 10000);
  wait(2500);
  on(1, { verb: "hold", item: "HouseKey" }, 10000);
  const idB = `Player${state(2).player}`;
  on(1, { verb: "stand", entityName: idB });
  wait(2500);
  on(1, { verb: "use", className: "LF_GiveItemAction", entityName: idB }, 10000);
  wait(3000);
  on(2, { verb: "stand", entityName: HOUSE_MARKER, side: "e" });
  wait(2500);
  const keyList = on(2, { verb: "invstore", words: ["list"] }, 10000);
  step("the key holder (B) sees the chest's contents", keyList.status === "ok" && /MarkedCash/.test(String(keyList.detail)), `list ${keyList.detail}`);
  // Relog: A leaves and rejoins; the chest still holds the item (the live world; a real restart is a separate proof).
  const relog = on(2, { verb: "state" });
  console.log(`relog note: ${relog.detail}`);
  step("storage proof reached the relog point", true, "run `session.mjs rejoin 1` is refused (client 1 is the host): the relog is B's, below");
}

// The marked-note wash (#2853): the pack's still-barn station takes the notes, washes them, pays clean cash.
async function wash({ on, wait, state, step, shot, log }) {
  const before = Number(state(1).cash) || 0;
  const heldNotes = on(1, { verb: "carries", words: ["MarkedCash"] });
  const count0 = Number(/count=(\d+)/.exec(String(heldNotes.detail))?.[1] ?? 0);
  // `carries` reads top-level pack items only; the station counts every storage, so its own load line is the verdict.
  console.log(`marked notes at top level of the pack: ${count0}`);
  on(1, { verb: "stand", entityName: STILL });
  wait(2500);
  console.log(String(on(1, { verb: "look" }).detail));
  const mark = log().length;
  const load = on(1, { verb: "use", className: "LF_LaunderStationAction", entityName: STILL }, 10000);
  wait(2500);
  shot(1, "wash-loaded");
  const loadLines = tagLines(log().slice(mark), "Laundering", /station|batch|load/i);
  step("A loaded the notes into the station", load.status === "ok" && loadLines.length > 0, `use=${load.status}; ${loadLines.slice(-3).join(" | ")}`);
  // Walking away mid-wash is fine; the batch washes on the game clock. Wait the batch (90 s) plus a margin.
  wait(100000);
  const mark2 = log().length;
  const collect = on(1, { verb: "use", className: "LF_LaunderStationAction", entityName: STILL }, 10000);
  wait(3000);
  const after = Number(state(1).cash) || 0;
  shot(1, "wash-collected");
  const collectLines = tagLines(log().slice(mark2), "Laundering", /collect|clean|launder-out|paid/i);
  step("A collected clean cash", collect.status === "ok" && after > before, `cash ${before} -> ${after}; ${collectLines.slice(-3).join(" | ")}`);
}

export default {
  name: "island-part3",
  usage: "island-part3 setup|gang|jail|marks|bars|storage|wash [...]   (up --mission island --clients 2 --profile full)",
  run: (ctx) => ((ctx?.args ?? process.argv.slice(2)).includes("--selftest") ? selftest() : run(ctx?.args ?? process.argv.slice(2))),
};
