import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, passQuiz, sessionDir } from "../session.mjs";

// The UI sweep (2026-11-27, docs/playtest/ui-sweep-2026-11-27.md): opens every player-facing list, desk and sheet
// on one island client, reads the screen text with `ui text`, lints it for what the morning playtest found (a cut-off
// row, a raw prefab name, a `#LF-` key, a `%1`, a bare dollar-less amount, UK spelling) and takes one UI picture of
// each screen. Run on `up --mission island --profile full --hold 20` (one client):
//   node agent-box/session.mjs ui-sweep rich      checkpoint 10 first: the licence, shop and job screens of a settled player
//   node agent-box/session.mjs ui-sweep starter   a fresh character: the F2 sheet, the first guide pages
//   node agent-box/session.mjs ui-sweep rich shops   only the sites whose id contains "shops"
// Pictures keep the names `sweep_<phase>_<site>`; the lint lines and every `ui text` land in
// `tmp/ui-sweep/<phase>.json` for the report.

const SITES = [
  // shops (the price list a till opens)
  ["shop_supermarket", "Fit_saint_philippe_supermarket_supermarket_till"],
  ["shop_general", "Fit_saint_philippe_general_store_general_store_till"],
  ["shop_general_miners", "Fit_saint_philippe_general_store_general_store_miners_till"],
  ["shop_hardware", "Fit_saint_philippe_hardware_hardware_shop_till"],
  ["shop_hardware_miners", "Fit_saint_philippe_hardware_hardware_miners_till"],
  ["shop_gun", "Fit_saint_philippe_gun_counter_gun_counter_clerk"],
  ["shop_clothing", "Fit_saint_philippe_clothing_cashier_shop_01"],
  ["shop_pharmacy", "Fit_saint_philippe_pharmacy_pharmacy_till"],
  ["shop_butcher", "Fit_saint_philippe_butcher_butcher_till"],
  ["shop_bakery", "Fit_saint_philippe_bakery_bakery_till"],
  ["shop_seedfeed", "Fit_saint_philippe_seed_feed_seed_feed_till"],
  ["shop_fuel", "Fit_saint_philippe_fuel_till"],
  ["shop_newsagent", "Fit_saint_philippe_newsagent_newsagent_till"],
  ["shop_farmsupply", "Fit_saint_philippe_farm_supply_farm_supply_till"],
  ["shop_garage", "Fit_saint_philippe_districts_garage_shop_till"],
  ["shop_cafe", "Fit_saint_philippe_cafe_cafe_till"],
  ["shop_mine_supply", "Fit_coalmans_brow_mine_mine_supply_till"],
  // desks and boards
  ["atm", "Fit_saint_philippe_atms_drop_b79"],
  ["bank_teller", "Fit_saint_philippe_bank_bank_teller"],
  ["licence_desk", "Fit_saint_philippe_arrival_Place_LicenceDesk"],
  ["town_clerk", "Fit_saint_philippe_arrival_town_hall_clerk"],
  ["labour_counter", "Fit_saint_philippe_labour_labour_counter"],
  ["export_board", "Fit_saint_philippe_dock_warehouse_export_board"],
  ["wholesale_clerk", "Fit_saint_philippe_dock_wholesale_clerk"],
  ["price_board_market", "Fit_saint_philippe_market_market_price_board"],
  ["price_board_fish", "Fit_saint_philippe_market_fish_price_board"],
  ["price_board_wholesale", "Fit_saint_philippe_dock_wholesale_price_board"],
  ["org_registry", "Fit_saint_philippe_org_registry_desk"],
  ["org_war_board", "Fit_saint_philippe_org_war_board"],
  ["payphone", "Fit_saint_philippe_payphones_drop_b06"],
  ["bail_phone", "Fit_saint_philippe_jail_jail_bail_phone"],
  ["police_duty_desk", "Fit_saint_philippe_police_police_kit_duty_desk"],
  ["police_wanted_board", "Fit_saint_philippe_police_police_kit_wanted_board"],
  ["police_booking_desk", "Fit_saint_philippe_police_police_kit_booking_desk"],
  ["medic_duty_desk", "Fit_saint_philippe_clinic_lf_medic_duty_desk"],
  ["impound_desk", "Fit_saint_philippe_carlot_impound_desk"],
  ["carlot", "Fit_saint_philippe_carlot_vehicle_lot"],
  ["truckyard", "Fit_ne_compound_truckyard_lot"],
  ["furniture_counter", "Fit_saint_philippe_furniture_furniture_counter"],
  ["fence", "Fit_saint_philippe_fence_fence_yard_fence"],
];

// What a screen must not print. The `ui text` line is `kind:name=text | ...`; only the text after `=` is a player's.
const LINTS = [
  [/#(LF|EL|AR)-[A-Za-z0-9_]+/, "raw string key"],
  [/%\d/, "stray placeholder"],
  [/\b[A-Za-z]+_[A-Za-z0-9_]+\b/, "id with an underscore"],
  [/\b[A-Za-z]{2,}[a-z][A-Z][a-z]+\b/, "camelCase id"],
  [/\b(?:null|undefined|NaN|\(null\))\b/i, "null or NaN text"],
  [/\b(colour|armour|neighbour|favour|honour|centre|metre|litre|licence plate|grey|travelling|cancelled|organis\w+|realis\w+|analys\w+|programme|defence|offence)\b/i, "UK spelling"],
  [/\S(?:\.\.\.|…)$/, "cut-off with an ellipsis"],
  [/[£€]/, "wrong currency"],
  [/\b\d{1,3}(?:,\d{3})*\s?(?:dollars|USD|bucks)\b/i, "money spelt out"],
];

const sleep = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);

export function parseUiText(detail) {
  // `kind:name=text | kind:name=text`; a text may hold ` | ` rarely, so split on the next `word:name=` marker.
  const parts = [];
  const re = /(?:^|\s\|\s)([a-z]+):([A-Za-z0-9_#.\-]+)=/g;
  const marks = [];
  let m;
  while ((m = re.exec(detail))) marks.push({ at: m.index, end: re.lastIndex, kind: m[1], name: m[2] });
  marks.forEach((mk, i) => {
    const text = detail.slice(mk.end, i + 1 < marks.length ? marks[i + 1].at : detail.length).trim();
    parts.push({ kind: mk.kind, name: mk.name, text });
  });
  return parts;
}

export function lintParts(parts) {
  const out = [];
  for (const p of parts) {
    if (!p.text) {
      if (p.kind === "button" || p.kind === "line") out.push({ part: `${p.kind}:${p.name}`, problem: "empty label", text: "" });
      continue;
    }
    for (const [re, why] of LINTS) {
      // The credits name projects and repositories (LNGCLifeRP_Public, thebonbon/EveronLife) as they are written.
      if (p.name === "CreditsBody" && /id|camelCase/.test(why)) continue;
      const hit = re.exec(p.text);
      if (hit) out.push({ part: `${p.kind}:${p.name}`, problem: why, text: p.text.slice(0, 120), match: hit[0] });
    }
    // Money: a bare number next to a money word, or a row total with no dollar sign.
    // A number with a unit (15 m, 30 seconds, 10 min, 5%) is not money.
    const noUnits = p.text.replace(/\b\d+(?:,\d{3})*\s?(?:m|metres?|meters?|km|s|sec|seconds?|min|minutes?|h|hours?|days?|%|kg|rounds?|items?|times?)\b/gi, "");
    if (/\b(price|total|fine|fee|cash|bank|balance|pays?|cost)\b/i.test(p.name + " " + p.text) && /(^|\s)\d{2,}(?:,\d{3})*(\s|$)/.test(noUnits) && !/\$/.test(p.text)) {
      out.push({ part: `${p.kind}:${p.name}`, problem: "money with no dollar sign", text: p.text.slice(0, 120) });
    }
  }
  return out;
}

async function runUiSweep(args) {
  const phase = args[0] === "starter" ? "starter" : "rich";
  const only = args.slice(1).find((a) => !a.startsWith("--")) || "";
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const quiet = args.includes("--quiet");
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    if (!quiet) console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 300)}`);
    return r;
  };
  const c = (spec, timeout = 15000) => on(1, spec, timeout);
  const wait = sleep;
  const record = [];
  const outDir = join(process.cwd(), "tmp", "ui-sweep");
  mkdirSync(outDir, { recursive: true });
  const save = () => writeFileSync(join(outDir, `${phase}.json`), JSON.stringify(record, null, 1));
  const shot = (name) => c({ verb: "capture", mode: "ui", name: `sweep_${phase}_${name}` }, 25000);

  // `character` (#6303): the first screens a player sees. The registration form is photographed as it opens and again
  // with a refusal on it (an age no clerk accepts), then signed; the barber's sheet and the death screen follow below.
  // Pictures `sweep_<phase>_character_*`.
  const characterOnly = only.includes("character");
  const lintScreen = (id, text, extra = {}) => {
    const parts = parseUiText(text);
    const problems = lintParts(parts);
    record.push({ id, kind: "screen", text, problems, ...extra });
    console.log(`SCREEN ${id}: ${parts.length} parts, ${problems.length} problem(s) :: ${text.replace(/\s+/g, " ").slice(0, 400)}`);
    for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
    save();
  };
  if (characterOnly) {
    passQuiz(on, 1, wait);
    wait(1500);
    const form = String(c({ verb: "ui", mode: "text" }, 12000).detail);
    if (/RegFirstName/.test(form)) {
      shot("character_registration");
      lintScreen("character_registration", form);
      c({ verb: "type", widget: "RegFirstName", text: "Pat" });
      c({ verb: "type", widget: "RegLastName", text: "Player" });
      c({ verb: "type", widget: "RegAge", text: "3" });
      wait(400);
      c({ verb: "click", widget: "SignButton" });
      wait(1800);
      const refused = String(c({ verb: "ui", mode: "text" }, 12000).detail);
      shot("character_registration_refused");
      lintScreen("character_registration_refused", refused);
    } else {
      console.log(`SCREEN character_registration: not on screen (${form.slice(0, 120)})`);
    }
  }
  arrive(on, 1, wait);
  wait(6000);
  c({ verb: "guide", words: ["close"] });
  wait(500);
  if (phase === "rich") {
    c({ verb: "checkpoint", words: ["10"] }, 20000);
    wait(6000);
  }

  const readScreen = () => {
    const r = c({ verb: "ui", mode: "text" }, 12000);
    return String(r.detail);
  };
  const close = () => {
    c({ verb: "input", action: "MenuBack" });
    wait(700);
  };

  // `hud` (#6297): the always-on HUD (cash and bank corner, survival bars, the "Next:" line, the waypoint marker) as the
  // player walks the square, by day and at 22:00, then the level cards below. Pictures `sweep_<phase>_hud_*`.
  if (only.includes("hud")) {
    for (const [name, hour] of [["hud_day", 12], ["hud_night", 22]]) {
      c({ verb: "time", hour }, 15000);
      wait(4000);
      const text = readScreen();
      const problems = lintParts(parseUiText(text));
      shot(name);
      record.push({ id: name, kind: "screen", text, problems });
      console.log(`SCREEN ${name}: ${problems.length} problem(s)`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
    }
    c({ verb: "time", hour: 12 }, 15000);
  }

  // `toasts` (#6300): the notification slips. Each beat sends real toasts (`toast` verb, `#LF-` keys through the same
  // translation a real slip gets), reads the screen text, lints it and takes one picture: every kind, four stacked, a
  // long line, and a slip sent after an earlier one expired (it must stack below the one still up, never on it).
  // Pictures `sweep_<phase>_toasts_*`.
  if (only.includes("toasts")) {
    const toast = (kind, text, { arg = "-", secs = 8, title = "-" } = {}) => c({ verb: "toast", words: [kind, text, arg, String(secs), title] }, 10000);
    const LONG = "You_ask_the_clerk_for_the_form_and_he_tells_you_to_come_back_after_lunch_with_two_copies_stamped_by_the_town_hall.";
    const beats = [
      ["kinds_plain", () => { for (const k of ["info", "success", "warning", "error"]) toast(k, "#LF-Garage_PadBusy"); }],
      ["kinds_alert", () => { for (const k of ["police", "ems", "robbery", "sms"]) toast(k, "#LF-JailBook_Failed"); }],
      ["titled", () => { toast("info", "#LF-Garage_Stored", { arg: "Escort", title: "Garage" }); toast("warning", "#LF-Duty_TrialExpired", { title: "Police" }); }],
      ["long", () => { toast("info", LONG, { title: "Town_hall" }); toast("error", LONG); }],
      ["gap", () => {
        toast("info", "First_slip,_gone_in_a_few_seconds.", { secs: 3 });
        toast("success", "Second_slip,_still_up.", { secs: 14 });
        wait(5500);
        toast("warning", "Third_slip,_arrives_after_the_first_left.", { secs: 10 });
      }],
    ];
    for (const [name, fire] of beats) {
      fire();
      wait(1800);
      const text = readScreen();
      const parts = parseUiText(text);
      const problems = lintParts(parts);
      shot(`toasts_${name}`);
      record.push({ id: `toasts_${name}`, kind: "screen", text, problems });
      console.log(`SCREEN toasts_${name}: ${parts.length} parts, ${problems.length} problem(s) :: ${text.slice(0, 260)}`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      save();
      // Let every slip of this beat run out before the next one (a slip lasts the seconds it was sent for).
      wait(name === "gap" ? 14000 : 8000);
    }
  }

  // `chat` (#6305): the chat HUD and the inventory screen. Chat lines go out through the real send path (`chat` verb):
  // a short line per channel, then one long enough to wrap twice, then a burst that fills the history; each beat is
  // read, linted and photographed. The inventory screen follows with a stack of apples in the pack (its slot and the
  // split-quantity key). Pictures `sweep_<phase>_chat_*`.
  if (only.includes("chat")) {
    const LONG = "Anyone_selling_a_pickup_truck_this_week?_Looking_to_haul_lumber_from_the_mill_down_to_the_docks_before_the_ferry_leaves_on_Friday.".replace(/_/g, " ");
    const say = (channel, text) => c({ verb: "chat", channel, text }, 10000);
    const beats = [
      ["lines", () => { say("global", "Morning everyone, the bakery has fresh bread."); say("local", "Anyone near the square?"); say("ooc", "Server is running well today."); }],
      ["long", () => { say("global", LONG); say("local", LONG); }],
      ["burst", () => { for (let i = 1; i <= 9; i++) say("global", `Message number ${i} of the burst, to fill the chat history.`); }],
    ];
    for (const [name, fire] of beats) {
      fire();
      wait(800);
      // Chat shows when the player presses the chat key (the base game's fade-out hides it again after a few seconds).
      c({ verb: "input", action: "ChatToggle" });
      wait(1200);
      const text = readScreen();
      const parts = parseUiText(text);
      const problems = lintParts(parts);
      shot(`chat_${name}`);
      c({ verb: "input", action: "ChatEscape" });
      wait(600);
      record.push({ id: `chat_${name}`, kind: "screen", text, problems });
      console.log(`SCREEN chat_${name}: ${parts.length} parts, ${problems.length} problem(s) :: ${text.replace(/\s+/g, " ").slice(0, 300)}`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      save();
    }
    // The inventory screen with a stackable item in the pack; the split key is pressed on the focused slot.
    for (let i = 0; i < 6; i++) c({ verb: "itemgive", prefab: "{6B1D3F5A92C47E08}Prefabs/Items/Fence/LF_Lockpick.et" }, 10000);
    // The inventory screen takes seconds to draw on a full-profile client (its 3D character); 2.5 s photographed the world.
    c({ verb: "invstore", words: ["open"] }, 10000);
    wait(7000);
    for (const [name, act] of [["inventory", null], ["split", "invstore"]]) {
      // The split key needs a focused slot a proof cannot give: `invstore split` opens the same dialog on the stack.
      if (act) { c({ verb: "invstore", words: ["split", "LF_Lockpick"] }, 10000); wait(1500); }
      const text = readScreen();
      const parts = parseUiText(text);
      const problems = lintParts(parts);
      shot(`chat_${name}`);
      record.push({ id: `chat_${name}`, kind: "screen", text, problems });
      console.log(`SCREEN chat_${name}: ${parts.length} parts, ${problems.length} problem(s) :: ${text.replace(/\s+/g, " ").slice(0, 300)}`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      save();
    }
    c({ verb: "input", action: "MenuBack" });
    wait(600);
    c({ verb: "invstore", words: ["close"] }, 10000);
    wait(1500);
    shot("chat_hud_back");
  }

  // `papers` (#6304): the paper sheets no desk opens on its own for a lone client: the rules quiz (question, right,
  // wrong, passed, failed pages), the pilot's written sheet (first and last question), the give-cash sheet, the
  // officer's ID question and the rota papers, each through its harness verb with no server round trip, then the
  // (the org war sheet opens from a grid desk only, so the sweep skips it). Pictures `sweep_<phase>_papers_*`.
  if (only.includes("papers")) {
    const beats = [
      ["quiz_question", ["quizsheet", "open"], ["quizsheet", "close"]],
      ["quiz_right", ["quizsheet", "right"], ["quizsheet", "close"]],
      ["quiz_wrong", ["quizsheet", "wrong"], ["quizsheet", "close"]],
      ["quiz_passed", ["quizsheet", "pass"], ["quizsheet", "close"]],
      ["quiz_failed", ["quizsheet", "fail"], ["quizsheet", "close"]],
      ["flight_q1", ["flightsheet", "open", "1"], ["flightsheet", "close"]],
      ["flight_q5", ["flightsheet", "open", "5"], ["flightsheet", "close"]],
      ["give_cash", ["givecashsheet", "open", "1250"], ["givecashsheet", "close"]],
      ["id_request", ["idsheet", "open"], ["idsheet", "close"]],
      ["rota", ["rotasheet", "open", "5"], ["rotasheet", "close"]],
    ];
    for (const [name, open, shut] of beats) {
      const r = c({ verb: open[0], words: open.slice(1) }, 15000);
      wait(1500);
      const text = readScreen();
      const parts = parseUiText(text);
      const problems = lintParts(parts);
      shot(`papers_${name}`);
      record.push({ id: `papers_${name}`, kind: "screen", opened: r.status, text, problems });
      console.log(`SCREEN papers_${name}: ${r.status}, ${parts.length} parts, ${problems.length} problem(s) :: ${text.slice(0, 300)}`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      c({ verb: shut[0], words: shut.slice(1) }, 10000);
      wait(600);
      save();
    }
  }

  // `dialogue` (#6298): the conversation scene. Talk to the town hall clerk, photograph each reply menu down the first
  // few nodes (`dialogue rows` reports the scene's own text, since `ui text` cannot see it), say goodbye.
  if (only.includes("dialogue")) {
    const clerk = "Fit_saint_philippe_arrival_town_hall_clerk";
    c({ verb: "stand", entityName: clerk, side: "w" }, 15000);
    wait(2500);
    c({ verb: "use", className: "LF_QuestAction", entityName: clerk }, 10000);
    wait(5000);
    for (let n = 0; n < 4; n++) {
      const w = h.waitForDialogue("choosing", undefined, 30000);
      if (w.status !== "ok") { console.log(`SCREEN dialogue_${n}: not choosing (${String(w.detail).slice(0, 120)})`); break; }
      wait(600);
      const text = String(c({ verb: "dialogue", arg: "rows" }, 10000).detail);
      const problems = lintParts(parseUiText(text.replace(/^rows=/, "")));
      shot(`dialogue_${n}`);
      record.push({ id: `dialogue_${n}`, kind: "screen", text, problems });
      console.log(`SCREEN dialogue_${n}: ${problems.length} problem(s) :: ${text.slice(0, 300)}`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      save();
      c({ verb: "dialogue", arg: "pick", value: "0" }, 10000);
      wait(1500);
    }
    c({ verb: "dialogue", arg: "bye" }, 10000);
    wait(1500);
    c({ verb: "input", action: "MenuBack" });
  }

  if (characterOnly) {
    // The barber's sheet: sit in the chair (the action shows only to the sitter), open it, try the next look, close.
    // `emote sit` is the engine's own perform path and answers which chair took the sitter (the nearer of the two).
    c({ verb: "click", widget: "BillClose" }, 8000);	// a bill left from an earlier death sits behind the sheet
    let chair = "Fit_saint_philippe_barber_barber_chair_1";
    c({ verb: "stand", entityName: chair, side: "s1" }, 15000);
    wait(2000);
    const sat = c({ verb: "emote", arg: "sit" }, 10000);
    chair = (/performed on (\S+)/.exec(String(sat.detail)) || [0, chair])[1];
    wait(3000);
    const opened = c({ verb: "use", className: "LF_BarberAction", entityName: chair }, 10000);
    wait(2000);
    if (opened.status === "ok") {
      lintScreen("character_barber", readScreen());
      shot("character_barber");
      c({ verb: "click", widget: "BarberNext" });
      wait(3500);	// the new head's skin streams in; a shorter wait photographs the placeholder (chrome face)
      lintScreen("character_barber_next", readScreen());
      shot("character_barber_next");
      c({ verb: "click", widget: "BarberClose" });
      wait(1000);
    } else {
      console.log(`SCREEN character_barber: not opened (${opened.status} ${String(opened.detail).slice(0, 160)})`);
      record.push({ id: "character_barber", kind: "screen", text: "", problems: [{ part: "barber", problem: "sheet not opened", text: String(opened.detail).slice(0, 120) }] });
    }
    c({ verb: "emote", arg: "sit" }, 10000);
    wait(1500);
    // The death screen: die for real, read and photograph it, press Respawn.
    c({ verb: "die" }, 15000);
    wait(6000);
    const dead = readScreen();
    lintScreen("character_death", dead);
    shot("character_death");
    c({ verb: "click", widget: "RespawnButton" });
    wait(8000);
    save();
  }

  // Phase screens that are not a world site: F2, F3, level cards, credits, welcome guide pages.
  const screens = [];
  if (!only || only.startsWith("!") || only.includes("f2")) {
    for (const [tab, name] of [["person", "f2_person"], ["progress", "f2_progress"], ["next", "f2_next"], ["file", "f2_file"]]) {
      // "My file" is a tab button of the Person page (`playermenu open file` opens nothing): open Person, click the button.
      screens.push({ id: name, open: () => {
        if (tab === "file") {
          c({ verb: "playermenu", words: ["open", "person"] });
          wait(3500);
          c({ verb: "click", widget: "PlayerMenuFileButton" });
          wait(2500);
        } else {
          c({ verb: "playermenu", words: ["open", tab] });
          wait(3500);
        }
      }, close: () => c({ verb: "playermenu", words: ["close"] }) });
    }
  }
  if (!only || only.startsWith("!") || only.includes("guide")) {
    for (let p = 1; p <= 9; p++) screens.push({ id: `guide_page${p}`, open: () => { c({ verb: "guide", words: ["open", String(p)] }); wait(1200); }, close: () => c({ verb: "guide", words: ["close"] }) });
  }
  if (!only || only.startsWith("!") || only.includes("credits")) {
    screens.push({ id: "credits", open: () => { c({ verb: "kit", step: "credits" }, 10000); wait(1800); }, close: () => c({ verb: "kit", step: "hide" }, 10000) });
    // #6306: the sheet pages. Page 2 after Next, and the last page after Previous from the first (it wraps).
    screens.push({ id: "credits_page2", open: () => { c({ verb: "kit", step: "credits" }, 10000); wait(1800); c({ verb: "click", widget: "CreditsNext" }); wait(1200); }, close: () => c({ verb: "kit", step: "hide" }, 10000) });
    screens.push({ id: "credits_last", open: () => { c({ verb: "kit", step: "credits" }, 10000); wait(1800); c({ verb: "click", widget: "CreditsPrev" }); wait(1200); }, close: () => c({ verb: "kit", step: "hide" }, 10000) });
  }
  // #6306: the pause menu with its Handbook button, the handbook's list and both pages (HandbookPage<n>_Action rows).
  if (!only || only.startsWith("!") || only.includes("pause")) {
    const pause = () => { c({ verb: "pausemenu", words: ["open"] }, 10000); wait(1500); };
    screens.push({ id: "pause_menu", open: pause, close: () => c({ verb: "pausemenu", words: ["close"] }, 10000) });
    // The previous screen's Back can leave the menu half shut: a button that is not found closes the menu and opens it again.
    const handbook = () => {
      pause();
      wait(1500); // the Handbook button is added a tick after the menu opens, later when the last Back is still closing
      if (c({ verb: "click", widget: "HandbookButton" }).status !== "ok") {
        c({ verb: "pausemenu", words: ["close"] }, 10000);
        wait(1000);
        pause();
        c({ verb: "click", widget: "HandbookButton" });
      }
      wait(1500);
    };
    screens.push({ id: "pause_handbook_list", open: handbook, close: () => {} });
    for (const n of [0, 1]) {
      screens.push({ id: `pause_handbook_page${n}`, open: () => { handbook(); c({ verb: "click", widget: `HandbookPage${n}_Action` }); wait(1200); }, close: () => {} });
    }
  }

  for (const s of screens) {
    s.open();
    const text = readScreen();
    const parts = parseUiText(text);
    const problems = lintParts(parts);
    shot(s.id);
    record.push({ id: s.id, kind: "screen", text, problems });
    console.log(`SCREEN ${s.id}: ${parts.length} parts, ${problems.length} problem(s)`);
    for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
    s.close();
    wait(600);
    c({ verb: "input", action: "MenuBack" });
    wait(600);
    save();
  }

  if (phase === "rich") {
    for (const [job, lvl] of [["MINER", 2], ["MINER", 3], ["MINER", 6], ["LUMBER", 2], ["DELIVERY", 4]]) {
      if (only && !only.startsWith("!") && !only.includes("level") && !only.includes("hud")) break;
      c({ verb: "levelset", words: [job, String(lvl)] });
      wait(700);
      const text = readScreen();
      const problems = lintParts(parseUiText(text));
      shot(`levelcard_${job.toLowerCase()}_${lvl}`);
      record.push({ id: `levelcard_${job}_${lvl}`, kind: "screen", text, problems });
      console.log(`SCREEN levelcard ${job} ${lvl}: ${problems.length} problem(s)`);
      for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
      wait(2500);
    }
  }

  for (const [id, entity] of SITES) {
    if (phase === "starter" && !/licence|clerk|atm|shop_general|shop_supermarket|labour|carlot/.test(id)) continue;
    if (only && only.startsWith("!") ? id.includes(only.slice(1)) : only && !id.includes(only)) continue;
    c({ verb: "input", action: "MenuBack" }); wait(500);
    let look = "";
    let offered = "";
    for (const side of ["e", "w", "n", "s", "n2", "e2"]) {
      const st = c({ verb: "stand", entityName: entity, side }, 15000);
      if (st.status !== "ok") { offered = `stand:${st.detail}`; break; }
      wait(1800);
      look = String(c({ verb: "look" }, 12000).detail);
      if (/LF_\w+Action/.test(look)) { offered = look; break; }
    }
    if (!/LF_\w+Action/.test(offered)) {
      // A desk whose rows are F-key lines only (the labour counter's perk rows, the licence desk's rows) shows nothing
      // to `look` from the plain stand spots: stand close on each side, pitch down at the prop and read the F-key menu
      // (`aim`), as ui-sweep-p2 does. A licence desk offers no driving row to a character who holds the license.
      let menu = "";
      let menuSide = "";
      let stood = false;
      for (menuSide of ["e1", "w1", "n1", "s1", "e2", "w2", "n2", "s2"]) {
        const st = c({ verb: "stand", entityName: entity, side: menuSide }, 15000);
        if (st.status !== "ok") continue;
        stood = true;
        wait(1500);
        c({ verb: "input", action: "CharacterPitch", value: -45 }, 8000);
        wait(700);
        const aim = String(c({ verb: "aim", words: [] }, 10000).detail);
        const lk = String(c({ verb: "look" }, 10000).detail);
        menu = (/ menu=(.*?)( caninteract=|$)/.exec(aim) || [0, ""])[1];
        if (/LF_\w+Action/.test(lk) || /LF_/.test(menu)) { menu = menu || lk; break; }
        menu = menu || `none (${lk.slice(0, 80)})`;
      }
      if (stood) {
        shot(`${id}_menu`);
        c({ verb: "input", action: "CharacterPitch", value: 0 }, 8000);
        const problems = lintParts(parseUiText(`line:menu=${menu}`));
        record.push({ id, kind: "menu", entity, side: menuSide, menu: menu.slice(0, 400), problems });
        console.log(`MENU ${id} (${menuSide}): ${menu.slice(0, 200)}, ${problems.length} problem(s)`);
        for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
        save();
        continue;
      }
      record.push({ id, kind: "site", entity, error: `no action offered: ${offered || look}`.slice(0, 300) });
      console.log(`SITE ${id}: no LF action offered (${(offered || look).slice(0, 160)})`);
      save();
      continue;
    }
    // The classes the F key lists here, in the order a player would pick.
    const classes = [...new Set(offered.split(",").map((x) => x.split("@")[0].trim()).filter((x) => /^LF_\w+Action/.test(x)))];
    const prefer = ["LF_VehicleBuyAction", "LF_VehicleLotAction", "LF_ShopAction", "LF_StoreTillAction", "LF_ATMQuickAction", "LF_ATMAction", "LF_LicenceDeskAction", "LF_QuestAction", "LF_TraderSellAction", "LF_PriceBoardReadAction", "LF_OrganizationDeskAction", "LF_OrgWarBoardReadAction", "LF_PhoneDialAction", "LF_JailBailAction", "LF_DutyAction", "LF_ExportBoardTakeAction", "LF_RankBoardReadAction", "LF_WantedBoardReadAction", "LF_SignReadAction"];
    // A price board stage reads the board: the trader beside it offers a sell row only to a player carrying something
    // it buys, and a bare press answers `cannot_perform` (#6303: a player with an apple sells fine, aimed at the trader).
    const pick = (id.startsWith("price_board") && classes.includes("LF_PriceBoardReadAction") ? "LF_PriceBoardReadAction" : "") || prefer.find((p) => classes.includes(p)) || classes[0];
    const hostRow = offered.split(",").find((x) => x.startsWith(`${pick}@`));
    const host = hostRow ? hostRow.split("@")[1].trim() : entity;
    const money = () => { const st = String(c({ verb: "state" }, 10000).detail); return { cash: Number((/ cash=(\d+)/.exec(st) || [0, NaN])[1]), bank: Number((/ bank=(\d+)/.exec(st) || [0, NaN])[1]), toast: (/ toast=(\S+)/.exec(st) || [0, ""])[1] }; };
    const before = pick === "LF_ATMQuickAction" ? money() : null;
    const used = c({ verb: "use", className: pick, entityName: host }, 15000);
    wait(2500);
    // A street ATM opens no window: its lines move the money in the world and a toast reports it (LF_ATMQuickAction), so
    // the result is the last toast on the client, read from the account state.
    let atmToast = "";
    if (before) {
      wait(1500);
      const after = money();
      atmToast = after.toast;
      const moved = after.cash !== before.cash && after.bank !== before.bank && after.cash - before.cash === before.bank - after.bank;
      console.log(`ATM ${id}: ${used.status}; cash ${before.cash} -> ${after.cash}, bank ${before.bank} -> ${after.bank}; ${moved ? "the quick line moved the money, no window" : "NO MONEY MOVED"}`);
      if (!moved) record.push({ id: `${id}_money`, kind: "screen", text: "", problems: [{ part: "atm", problem: "street ATM line moved no money", text: JSON.stringify({ before, after }) }] });
    }
    const text = readScreen();
    const parts = parseUiText(text);
    const problems = lintParts(parts);
    const rows = parts.filter((p) => /Row/.test(p.name)).length;
    shot(id);
    if (rows > 8) {
      for (let i = 0; i < 8; i++) { c({ verb: "input", action: "MenuDown" }); wait(250); }
      wait(600);
      shot(`${id}_scrolled`);
    }
    record.push({ id, kind: "site", entity, classes, used: pick, useStatus: used.status, rows, text, problems, atmToast });
    console.log(`SITE ${id}: ${pick} -> ${used.status}, ${parts.length} parts, ${rows} rows, ${problems.length} problem(s)`);
    for (const p of problems) console.log(`   LINT ${p.problem}: ${p.part} "${p.text}"`);
    close();
    save();
  }
  save();
  console.log(`ui-sweep ${phase}: ${record.length} screens, ${record.reduce((n, r) => n + (r.problems?.length || 0), 0)} lint problem(s); data tmp/ui-sweep/${phase}.json`);
  // The four sites the 2026-11 sweep could not reach must now be reached on a full run (an `only` filter skips the check).
  if (phase === "rich" && !only) {
    const must = ["f2_file", "labour_counter", "fence", "licence_desk"];
    const missed = must.filter((id) => !record.some((r) => r.id === id && !r.error));
    if (missed.length) {
      console.log(`ui-sweep FAIL: not reached: ${missed.join(", ")}`);
      return 1;
    }
  }
  return 0;
}

export default {
  name: "ui-sweep",
  usage: "ui-sweep [rich|starter] [site-id substring] [--quiet]",
  run: (ctx) => runUiSweep(ctx?.args || []),
};
