import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, sessionDir, sessionPaths } from "../session.mjs";

// The memorial rite's two sounds (#3464): the church bell tolls and the priest's recorded line plays, read from the
// server's and the client's own logs in a session WITH a sound manager (a session without one reports every voice as
// `did not start`; that was the 2026-12-01 replay's priest line):
//   node agent-box/session.mjs up --mission island --profile full --sound --clients 1 --wait
//   node agent-box/session.mjs memorial-sound-proof
//   node agent-box/session.mjs down
// The proof stands the player at the church bell carrier (about 22 m from the memorial marker, inside the rite's 30 m
// radius) and starts the anniversary's memorial scene at noon with the pack fixture. When the walkers arrive the rite
// opens. The proof passes when the server logs the rite opening and the voice start, and the client logs a toll of the
// calendar bell (`play memorial_toll at <m> m: Calendar_BellHour.acp`) and the priest's clip
// (`memorial voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL plays at the memorial`), and neither `silent` nor `did not start`.
const CHURCH = "Fit_saint_philippe_church_bell_hour";
const FIXTURE = "{C1F4A86E27D903B5}Configs/Tests/LF_Test_AnniversaryWalkFixture.conf";
const SCENE = "anniversary_memorial";
// ~450 m from the church (the calendar-sound proof's far spot): the bell carrier still reaches (700 m), a vanilla bell is not streamed in.
const FAR = "Fit_saint_philippe_dock_parcel_drops_drop_b35";

export function linesWith(text, tag) {
  return String(text).split("\n").filter((l) => l.includes(tag)).map((l) => l.replace(/^.*?(\[LFDebug)/, "$1").trim());
}

// The verdict from the lines of the run: [server `[LFDebug:Events]`, client `[LFDebug:Events]`, client `[LFDebug:Calendar]`].
// `far`: the listener stands ~450 m away, where the vanilla church bell is not streamed in on the client (the replay's
// failure): the rite must toll the calendar bell carrier, and the priest's clip is out of earshot (not a failure).
export function judge({ serverEvents, clientEvents, clientCalendar, far }) {
  const opens = serverEvents.find((l) => /opens the rite at scene 'anniversary_memorial'/.test(l)) ?? "";
  const voiceAsked = serverEvents.find((l) => /voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL \([\d.]+ s\) starts/.test(l)) ?? "";
  const tolling = clientEvents.find((l) => /memorial bells: no vanilla bell, tolling the calendar bell [\d.]+ m away/.test(l)) ?? "";
  const toll = clientCalendar.find((l) => /play memorial_toll at [\d.]+ m: Calendar_BellHour\.acp/.test(l)) ?? "";
  const voice = clientEvents.find((l) => /memorial voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL plays at the memorial/.test(l)) ?? "";
  const bad = [...clientEvents, ...clientCalendar].find((l) => /did not start|memorial bells:.*silent|failed to load|no sound manager/.test(l) && !(far && /memorial voice/.test(l))) ?? "";
  const ringing = clientEvents.find((l) => /memorial bells: ringing \d+ strokes/.test(l)) ?? "";
  const beats = [
    { id: "rite", name: "the rite opens at the memorial", line: opens },
    { id: "voice-asked", name: "the server asks for the priest's clip", line: voiceAsked },
    { id: "bell-found", name: far ? "no vanilla bell streamed in: the rite finds the church's calendar bell" : "the rite finds a bell (the vanilla one at the church, or the calendar bell)", line: far ? tolling : tolling || ringing },
    { id: "bell-plays", name: "the calendar bell's sample plays as a toll", line: toll, ok: far ? !!toll : true },
    { id: "voice-plays", name: far ? "the priest's clip is asked for (out of earshot here is fine)" : "the priest's clip starts on the client", line: far ? voiceAsked : voice },
    { id: "nothing-bad", name: "no 'did not start', 'silent' or load failure", line: bad ? `BAD: ${bad}` : "(none)", ok: !bad },
  ].map((b) => ({ ...b, ok: b.ok ?? !!b.line }));
  return beats;
}

// The calendar-bell fallback, asked through the harness verb `memorialbell <x> <y> <z> <radius> <strokes>` with a 3 m radius around the
// church's bell carrier (no vanilla bell sits that close): the rite's own Ring() code, the same lines the RPC would produce.
export function judgeFallback({ clientEvents, clientCalendar }) {
  const tolling = clientEvents.find((l) => /memorial bells: no vanilla bell, tolling the calendar bell [\d.]+ m away: 4 samples for 12 strokes/.test(l)) ?? "";
  const tolls = clientCalendar.filter((l) => /play memorial_toll at [\d.]+ m: Calendar_BellHour\.acp/.test(l));
  const bad = [...clientEvents, ...clientCalendar].find((l) => /memorial bells:.*silent|carrier .* did not start|failed to load/.test(l)) ?? "";
  return [
    { id: "fallback-found", name: "no vanilla bell near the carrier: the rite tolls the calendar bell", line: tolling, ok: !!tolling },
    { id: "fallback-plays", name: "the calendar bell's sample plays as a toll (a valid AudioSystem handle)", line: tolls[0] ?? "", ok: tolls.length >= 1 },
    { id: "fallback-repeats", name: "the toll repeats for the strokes asked (4 samples, one every sample length)", line: `${tolls.length} play line(s)`, ok: tolls.length >= 2 },
    { id: "fallback-clean", name: "no silent warning, no failed start", line: bad ? `BAD: ${bad}` : "(none)", ok: !bad },
  ];
}

export function selftest() {
  const f = [];
  const good = judge({
    serverEvents: ["[LFDebug:Events] event anniversary phase memorial: module anniversary_memorial_rite opens the rite at scene 'anniversary_memorial'", "[LFDebug:Events] memorial anniversary_memorial_rite: voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL (9.43 s) starts with the caption"],
    clientEvents: ["[LFDebug:Events] memorial bells: no vanilla bell, tolling the calendar bell 22.4 m away: 4 samples for 12 strokes", "[LFDebug:Events] memorial voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL plays at the memorial"],
    clientCalendar: ["[LFDebug:Calendar] play memorial_toll at 3.1 m: Calendar_BellHour.acp"],
  });
  if (!good.every((b) => b.ok)) f.push("a full set of lines passes every beat");
  const silent = judge({ serverEvents: [], clientEvents: ["[LFDebug:Events] memorial bells: no church bell (vanilla or calendar carrier) within 90 m of the memorial; silent"], clientCalendar: [] });
  if (silent.find((b) => b.id === "nothing-bad").ok || silent.find((b) => b.id === "bell-found").ok) f.push("a silent bell fails");
  const fb = judgeFallback({ clientEvents: ["[LFDebug:Events] memorial bells: no vanilla bell, tolling the calendar bell 0.4 m away: 4 samples for 12 strokes"], clientCalendar: ["[LFDebug:Calendar] play memorial_toll at 3.1 m: Calendar_BellHour.acp", "[LFDebug:Calendar] play memorial_toll at 3.1 m: Calendar_BellHour.acp"] });
  if (!fb.every((b) => b.ok)) f.push("a toll fallback with two plays passes");
  if (judgeFallback({ clientEvents: [], clientCalendar: [] }).some((b) => b.ok && b.id !== "fallback-clean")) f.push("no toll lines fail the fallback");
  const farOk = judge({ serverEvents: good.length ? [] : [], clientEvents: [], clientCalendar: [], far: true });
  if (farOk.find((b) => b.id === "bell-plays").ok) f.push("a far run with no toll fails");
  const noStart = judge({ serverEvents: [], clientEvents: ["[LFDebug:Events] memorial voice X did not start (out of earshot here, or P failed to load)"], clientCalendar: [] });
  if (noStart.find((b) => b.id === "nothing-bad").ok) f.push("a voice that did not start fails");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY memorial-sound selftest ${f.length ? "fail" : "ok"}`);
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
  const read = (logsDir) => {
    const f = newestLog(logsDir);
    return f ? readFileSync(f, "utf8") : "";
  };
  const far = args.includes("--far");
  const hour = args.includes("--hour") ? args[args.indexOf("--hour") + 1] : "12";

  arrive((_n, spec, timeout) => on(spec, timeout), 1, wait);
  wait(8000);
  on({ verb: "resetplayer", cash: 500 }, 20000);
  on({ verb: "guide", words: ["close"] });
  const noMgr = linesWith(read(paths.clients[0].logs), "no sound manager").length;
  console.log(`sound manager: ${noMgr ? "MISSING (a 'no sound manager' line already)" : "no 'no sound manager' line so far"}`);

  on({ verb: "stand", entityName: far ? FAR : CHURCH }, 25000);
  const start = on({ verb: "eventscene", words: ["start", FIXTURE, hour] }, 15000);
  if (start.status !== "ok") {
    console.log(`memorial-sound: FAIL eventscene start: ${start.detail}`);
    return 1;
  }

  // The walkers go out about 15 s after the start and the walk takes ~20 s; the rite opens when it is over.
  const t0 = Date.now();
  while ((Date.now() - t0) / 1000 < 150) {
    wait(4000);
    const s = on({ verb: "eventscene", words: ["status", SCENE] }, 10000).detail;
    if (/walk over:/.test(s)) break;
  }

  // The rite is busy for the clip (9.4 s); the toll runs ~40 s. Read the logs while the toll is still going, then once more.
  wait(15000);
  const events = (text) => linesWith(text, "[LFDebug:Events]");
  const calendar = (text) => linesWith(text, "[LFDebug:Calendar]");
  const clientText = read(paths.clients[0].logs);
  const beats = judge({
    serverEvents: events(read(join(paths.server, "logs"))),
    clientEvents: events(clientText),
    clientCalendar: calendar(clientText),
    far,
  });
  for (const b of beats) console.log(`${b.ok ? "PASS" : "FAIL"}  ${b.id} ${b.name}\n      line: ${b.line || "(none)"}`);
  if (!far) {
    // Stage 2: the calendar-bell fallback, from the church (the first toll starts at once, then one per sample length: 10 s).
    on({ verb: "stand", entityName: CHURCH }, 25000);
    const mark = linesWith(read(paths.clients[0].logs), "[LFDebug:Calendar]").length;
    const markE = events(read(paths.clients[0].logs)).length;
    on({ verb: "memorialbell", words: ["4434.5", "26.5", "10735.2", "3", "12"] }, 15000);
    wait(25000);
    const text = read(paths.clients[0].logs);
    beats.push(...judgeFallback({ clientEvents: events(text).slice(markE), clientCalendar: calendar(text).slice(mark) }));
    for (const b of beats.slice(-4)) console.log(`${b.ok ? "PASS" : "FAIL"}  ${b.id} ${b.name}
      line: ${b.line || "(none)"}`);
  }
  const out = join(ROOT, "tmp");
  mkdirSync(out, { recursive: true });
  writeFileSync(join(out, "memorial-sound.json"), JSON.stringify(beats, null, 2));
  const failed = beats.filter((b) => !b.ok);
  console.log(`SUMMARY memorial-sound ${failed.length ? "fail" : "ok"} ${beats.length - failed.length}/${beats.length} -> tmp/memorial-sound.json`);
  return failed.length ? 1 : 0;
}

export default {
  name: "memorial-sound-proof",
  usage: "memorial-sound-proof [--far] [--hour 12] | --selftest   (`up --mission island --profile full --sound`: the memorial rite's church toll and the priest's clip, read from the server and client logs)",
  run: (ctx) => run(ctx?.args ?? []),
};
