import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, sessionDir, sessionPaths } from "../session.mjs";

// Sound check (#5211, round 2026-11-30 "sound"): the audio beats round B could not confirm, read from the
// client's own log in a session WITH a sound manager:
//   node agent-box/session.mjs up --mission island --profile full --sound --clients 1 --wait
//   node agent-box/session.mjs sound-check-proof
//   1 hideout beds    at noon, stand at the bunker, the still barn (kettle, radio) and the farm compound (dog):
//                     [LFDebug:Atmosphere] `start <emitter>` then `voice up <emitter>`; no `no voice` warning
//   2 pirate radio    a gang radio, `pirate tune` at the north outpost: [LFDebug:Comms] `pirate radio plays` and no
//                     `did not start` error (a valid AudioSystem.PlayEvent handle), `pirate radio voice up` once the
//                     engine says the handle is playing
//   3 voiced NPC line the barkeeper's rumour answer: [LFDebug:Dialogue] `line '<dialogue>/<line>' plays: event ...`
//                     (a valid sound handle) and no `has no sound`
// The first line of the report says whether the client has a sound manager at all.
const BUNKER = "Fit_bunker_1_bunker_bed_generator";
const KETTLE = "Fit_stillbarn_1_still_bed_kettle";
const STILL_RADIO = "Fit_stillbarn_1_still_bed_radio";
const DOG = "Fit_farmcompound_compound_farm_bed_dog";
const NORTH_BUYER = "Fit_outpost_north_camp_outpost_npc_buyer";
const BARKEEPER = "Fit_chotain_pub_bar_barkeeper";
const GANG_RADIO = "{42646EECFBC540D9}Prefabs/Items/Comms/LF_GangRadio.et";

export function linesWith(text, tag) {
  return String(text).split("\n").filter((l) => l.includes(tag)).map((l) => l.replace(/^.*?(\[LFDebug)/, "$1").trim());
}

export function selftest() {
  const f = [];
  const log = "x [LFDebug:Atmosphere] start Fit_a at 2 m\nnoise\n [LFDebug:Atmosphere] voice up Fit_a";
  if (linesWith(log, "[LFDebug:Atmosphere]").length !== 2) f.push("linesWith keeps both tagged lines");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY sound-check selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const paths = sessionPaths(dir);
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const on = (spec, timeout) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout ?? 12000);
    console.log(`client 1: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 240)}`);
    return r;
  };
  const clientLog = () => {
    const f = newestLog(paths.clients[0].logs);
    return f ? readFileSync(f, "utf8") : "";
  };
  const tagged = (tag, from) => linesWith(clientLog(), tag).slice(from);
  const beats = [];
  const record = (id, name, ok, command, line) => {
    beats.push({ id, name, ok, command, line });
    console.log(`${ok ? "PASS" : "FAIL"}  ${id} ${name}\n      line: ${line}`);
  };

  arrive(on_for(on), 1, wait);
  wait(8000);
  on({ verb: "resetplayer", cash: 500 }, 20000);
  on({ verb: "guide", words: ["close"] });

  const noMgr = linesWith(clientLog(), "no sound manager").length;
  console.log(`sound manager: ${noMgr ? "MISSING (a 'no sound manager' line already)" : "no 'no sound manager' line so far"}`);

  // ---- 1. hideout beds
  on({ verb: "time", hour: 12 }, 15000);
  const spots = [
    { id: "bunker generator", at: BUNKER, who: "bed_generator" },
    { id: "still barn kettle", at: KETTLE, who: "bed_kettle" },
    { id: "still barn radio", at: STILL_RADIO, who: "bed_radio" },
    { id: "farm compound dog", at: DOG, who: "bed_dog" },
  ];
  for (const s of spots) {
    on({ verb: "stand", entityName: s.at, side: "s2" }, 25000);
    wait(9000);
    // The emitter may have started on the way in (the kettle and the radio share a barn), so read its latest events:
    // active = its last start / stop line is a start, and a voice up followed it.
    const mine = tagged("[LFDebug:Atmosphere]", 0).filter((l) => l.includes(s.who));
    let lastStart = -1;
    mine.forEach((l, k) => { if (l.includes("] start ")) lastStart = k; });
    const after = lastStart >= 0 ? mine.slice(lastStart) : [];
    const start = after[0] ?? "";
    const voice = after.find((l) => l.includes("] voice up ")) ?? "";
    const bad = after.find((l) => l.includes("] stop ") || l.includes("no voice") || l.includes("no sound manager")) ?? "";
    record("1", `hideout bed ${s.id} plays at noon`, !!start && !!voice && !bad, `time 12; stand ${s.at} s2`, `${start || "(no start)"} | ${voice || "(no voice up)"}${bad ? ` | BAD: ${bad}` : ""}`);
  }

  // ---- 2. pirate radio
  on({ verb: "itemgive", prefab: GANG_RADIO }, 12000);
  on({ verb: "stand", entityName: NORTH_BUYER, side: "s2" }, 25000);
  wait(1500);
  const mark2 = tagged("[LFDebug:Comms]", 0).length;
  const tune = on({ verb: "pirate", words: ["tune"] }, 15000);
  wait(8000);
  const comms = tagged("[LFDebug:Comms]", mark2);
  const plays = comms.find((l) => /pirate radio plays/.test(l)) ?? "";
  const failed = comms.find((l) => /did not start|has no recording/.test(l)) ?? "";
  const voiceUp = comms.find((l) => /pirate radio voice up/.test(l)) ?? "";
  record("2", "pirate radio: the voiced line plays on 43000 kHz at the north outpost", tune.status === "ok" && !!plays && !!voiceUp && !failed, "itemgive LF_GangRadio; stand north outpost buyer; pirate tune", `${plays || "(no 'plays')"} | ${voiceUp || "(no 'voice up')"}${failed ? ` | BAD: ${failed}` : ""}`);
  on({ verb: "pirate", words: ["away"] }, 15000);
  wait(3000);

  // ---- 3. one voiced NPC line shipped today (the barkeeper's rumour answer, twice in a day)
  const mark3 = tagged("[LFDebug:Dialogue]", 0).length;
  for (let i = 0; i < 2; i++) {
    on({ verb: "stand", entityName: BARKEEPER, side: "w" }, 25000);
    wait(2500);
    on({ verb: "use", className: "LF_DialogueTalkAction", entityName: BARKEEPER }, 10000);
    for (const until = Date.now() + 40000; Date.now() < until; wait(500)) {
      if (/phase=choosing/.test(h.sendCommand({ verb: "dialogue" }, 5000).detail || "")) break;
    }
    on({ verb: "dialogue", arg: "pick", value: "1" }, 10000);
    wait(6000);
    on({ verb: "dialogue", arg: "skip" }, 5000);
    wait(500);
    on({ verb: "input", action: "MenuBack" }, 5000);
    wait(1500);
  }
  const dlg = tagged("[LFDebug:Dialogue]", mark3);
  const playLine = dlg.find((l) => /plays: event/.test(l)) ?? "";
  const noSound = dlg.find((l) => /has no sound/.test(l)) ?? "";
  record("3", "voiced NPC line: the barkeeper's answer starts with a valid sound handle", !!playLine && !noSound, "talk to the Chotain barkeeper, pick 'Heard anything?' twice", `${playLine || "(no 'plays: event' line)"}${noSound ? ` | BAD: ${noSound}` : ""}`);

  const out = join(ROOT, "tmp");
  mkdirSync(out, { recursive: true });
  writeFileSync(join(out, "sound-check.json"), JSON.stringify(beats, null, 2));
  const failedBeats = beats.filter((b) => !b.ok);
  console.log(`SUMMARY sound-check ${failedBeats.length ? "fail" : "ok"} ${beats.length - failedBeats.length}/${beats.length} -> tmp/sound-check.json`);
  return failedBeats.length ? 1 : 0;
}

// arrive() takes `on(n, spec, timeout)`; this proof has one client, so adapt.
function on_for(on) {
  return (_n, spec, timeout) => on(spec, timeout);
}

export default {
  name: "sound-check-proof",
  usage: "sound-check-proof | --selftest   (`up --mission island --profile full --sound`: hideout beds, pirate radio, one voiced NPC line, read from the client log)",
  run: (ctx) => run(ctx?.args ?? []),
};
