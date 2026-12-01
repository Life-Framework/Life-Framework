import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, sessionDir, sessionPaths } from "../session.mjs";

// Calendar sound carriers (#4565, #4477): the church bell, the Sunday peal, the mine siren and the quay horn each start at
// their scheduled hour, read from the server's and the client's own logs in a session WITH a sound manager:
//   node agent-box/session.mjs up --mission island --profile full --sound --clients 1 --wait
//   node agent-box/session.mjs calendar-sound-proof          (at the carriers, 15 beats)
//   node agent-box/session.mjs calendar-sound-proof --far     (~500 m from the bells and horn, ~1 km from the siren)
//   node agent-box/session.mjs down
// The calendar fires a row once per island day and hour, so each beat moves the clock's date first (`weekday <1-7>`,
// LF_CalendarHarness) and then the hour (`time`). A beat passes when the server logs
//   [LFDebug:Calendar] calendar <op> rings (row <id>): 1 carrier(s)
// and the client standing at the carrier logs
//   [LFDebug:Calendar] play <op> at <m> m: <project>.acp        (a valid AudioSystem.PlayEvent handle)
// and logs no `did not start`; the hour before the window logs neither.
const CHURCH = "Fit_saint_philippe_church_bell_hour";
const MINE = "Fit_coalmans_brow_mine_siren";
const QUAY = "Fit_saint_philippe_dock_harbor_life_ship_horn";

export function linesWith(text, tag) {
  return String(text).split("\n").filter((l) => l.includes(tag)).map((l) => l.replace(/^.*?(\[LFDebug)/, "$1").trim());
}

export function playMeters(line) {
  return Number((String(line).match(/ at ([\d.]+) m:/) || [])[1] ?? NaN);
}

// A beat's verdict from the lines since its mark: the server ring, the client play, and nothing wrong.
// `minM`: the listener stands at least this far from the carrier (the far beats of #4565), so a play line closer than it fails.
export function judge({ op, row, project, serverLines, clientLines, expectSilent, expectYield, minM }) {
  const ring = serverLines.find((l) => new RegExp(`calendar ${op} rings \\(row ${row}\\): [1-9]\\d* carrier`).test(l)) ?? "";
  const play = clientLines.find((l) => new RegExp(`play ${op} at [\\d.]+ m: ${project}`).test(l) && !(minM && playMeters(l) < minM)) ?? "";
  const bad = [...serverLines, ...clientLines].find((l) => /did not start|has no sound project|no carrier answers/.test(l)) ?? "";
  const yields = serverLines.find((l) => new RegExp(`calendar ${op} yields to the Sunday peal`).test(l)) ?? "";
  if (expectSilent) return { ok: !ring && !play && !bad, line: `${ring || "(no ring)"} | ${play || "(no play)"}${bad ? ` | BAD: ${bad}` : ""}` };
  if (expectYield) return { ok: !!yields && !ring && !play && !bad, line: `${yields || "(no yield line)"} | ${ring || "(no ring)"} | ${play || "(no play)"}${bad ? ` | BAD: ${bad}` : ""}` };
  return { ok: !!ring && !!play && !bad, line: `${ring || "(no ring)"} | ${play || "(no play)"}${bad ? ` | BAD: ${bad}` : ""}` };
}

export function selftest() {
  const f = [];
  const ok = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell rings (row calendar_hour_bell): 1 carrier(s)"], clientLines: ["[LFDebug:Calendar] play calendar_bell at 2.5 m: Calendar_BellHour.acp"] });
  if (!ok.ok) f.push("a ring and a play pass");
  const noPlay = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell rings (row calendar_hour_bell): 1 carrier(s)"], clientLines: [] });
  if (noPlay.ok) f.push("a ring with no play fails");
  const silent = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "x", serverLines: [], clientLines: [], expectSilent: true });
  if (!silent.ok) f.push("nothing logged is a pass for a silent beat");
  const loud = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell rings (row calendar_hour_bell): 1 carrier(s)"], clientLines: [], expectSilent: true });
  if (loud.ok) f.push("a ring in a silent beat fails");
  const yielded = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell yields to the Sunday peal (row calendar_hour_bell)"], clientLines: [], expectYield: true });
  if (!yielded.ok) f.push("a yield line passes the yield beat");
  const near = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell rings (row calendar_hour_bell): 1 carrier(s)"], clientLines: ["[LFDebug:Calendar] play calendar_bell at 2.5 m: Calendar_BellHour.acp"], minM: 400 });
  if (near.ok) f.push("a play at 2.5 m does not pass a 400 m far beat");
  const far = judge({ op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", serverLines: ["[LFDebug:Calendar] calendar calendar_bell rings (row calendar_hour_bell): 1 carrier(s)"], clientLines: ["[LFDebug:Calendar] play calendar_bell at 496.1 m: Calendar_BellHour.acp"], minM: 400 });
  if (!far.ok) f.push("a play at 496 m passes a 400 m far beat");
  return f;
}

// The far beats (#4565): the listener stands a named entity's distance away from each carrier, and the voice must still
// start (a valid handle), which it could not when the projects ended at outerRange 120. Distances are from the layers:
// church 4434.5 10735.2, mine 4339.5 10403, quay 4400.5 11100 (tmp scripts measure them; the play line prints the real one).
const FAR = {
  bell: { stand: "Fit_saint_philippe_dock_parcel_drops_drop_b35", minM: 450 },
  peal: { stand: "Fit_saint_philippe_dock_parcel_drops_drop_b35", minM: 450 },
  horn: { stand: "Fit_saint_philippe_farm_farm_sign", minM: 450 },
  siren: { stand: "Fit_meaux_speedtrap_speedtrap_barrier", minM: 950 },
};

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY calendar-sound selftest ${f.length ? "fail" : "ok"}`);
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
  const clientLines = () => linesWith(read(paths.clients[0].logs), "[LFDebug:Calendar]");
  const serverLines = () => linesWith(read(join(paths.server, "logs")), "[LFDebug:Calendar]");
  const beats = [];
  const record = (id, name, verdict, command) => {
    beats.push({ id, name, ok: verdict.ok, command, line: verdict.line });
    console.log(`${verdict.ok ? "PASS" : "FAIL"}  ${id} ${name}\n      line: ${verdict.line}`);
  };
  // Sets the clock hour at the carrier, waits for the once-a-second calendar tick and the voice, and judges the new lines.
  const beat = (id, name, hour, spec) => {
    const markC = clientLines().length;
    const markS = serverLines().length;
    on({ verb: "time", hour }, 15000);
    wait(7000);
    const window = { serverLines: serverLines().slice(markS), clientLines: clientLines().slice(markC) };
    record(id, name, judge({ ...spec, ...window }), `time ${hour}`);
    return window;
  };

  arrive((_n, spec, timeout) => on(spec, timeout), 1, wait);
  wait(8000);
  on({ verb: "resetplayer", cash: 500 }, 20000);
  on({ verb: "guide", words: ["close"] });
  const noMgr = linesWith(read(paths.clients[0].logs), "no sound manager").length;
  console.log(`sound manager: ${noMgr ? "MISSING (a 'no sound manager' line already)" : "no 'no sound manager' line so far"}`);

  if (args.includes("--far")) {
    // Far beats (#4565): the same hours, the listener ~500 m from the church and quay, ~1 km from the mine.
    const sirenFar = { op: "calendar_siren", row: "calendar_shift_siren", project: "Calendar_SirenShift.acp", minM: FAR.siren.minM };
    on({ verb: "time", hour: 5.5 }, 15000);
    on({ verb: "weekday", words: ["1"] }, 15000);
    on({ verb: "stand", entityName: FAR.siren.stand }, 25000);
    beat("F1", "mine siren rings at 06:00 ~1 km away", 6.01, sirenFar);
    on({ verb: "time", hour: 6.5 }, 15000);
    on({ verb: "weekday", words: ["2"] }, 15000);
    on({ verb: "stand", entityName: FAR.horn.stand }, 25000);
    beat("F2", "ship's horn sounds at 07:00 ~500 m away", 7.01, { op: "calendar_horn", row: "calendar_ship_horn", project: "Calendar_HornShip.acp", minM: FAR.horn.minM });
    on({ verb: "time", hour: 6.5 }, 15000);
    on({ verb: "weekday", words: ["3"] }, 15000);
    on({ verb: "stand", entityName: FAR.bell.stand }, 25000);
    beat("F3", "church bell rings at 07:00 ~500 m away", 7.01, { op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp", minM: FAR.bell.minM });
    on({ verb: "time", hour: 8.5 }, 15000);
    on({ verb: "weekday", words: ["7"] }, 15000);
    on({ verb: "stand", entityName: FAR.peal.stand }, 25000);
    beat("F4", "Sunday 09:00 peal rings ~500 m away", 9.01, { op: "calendar_service", row: "calendar_service", project: "Calendar_BellService.acp", minM: FAR.peal.minM });
    const farOut = join(ROOT, "tmp");
    mkdirSync(farOut, { recursive: true });
    writeFileSync(join(farOut, "calendar-sound-far.json"), JSON.stringify(beats, null, 2));
    const farFailed = beats.filter((b) => !b.ok);
    console.log(`SUMMARY calendar-sound-far ${farFailed.length ? "fail" : "ok"} ${beats.length - farFailed.length}/${beats.length} -> tmp/calendar-sound-far.json`);
    return farFailed.length ? 1 : 0;
  }

  // ---- siren at the mine: 06, 14, 22 (Monday)
  on({ verb: "time", hour: 5.5 }, 15000);
  on({ verb: "weekday", words: ["1"] }, 15000);
  on({ verb: "stand", entityName: MINE }, 25000);
  const siren = { op: "calendar_siren", row: "calendar_shift_siren", project: "Calendar_SirenShift.acp" };
  beat("1a", "mine siren is silent at 05:30", 5.5, { ...siren, expectSilent: true });
  beat("1b", "mine siren rings at 06:00", 6.01, siren);
  beat("1c", "mine siren rings at 14:00", 14.01, siren);
  beat("1d", "mine siren rings at 22:00", 22.01, siren);

  // ---- ship's horn on the quay: 07, 19 (Tuesday)
  on({ verb: "time", hour: 6.5 }, 15000);
  on({ verb: "weekday", words: ["2"] }, 15000);
  on({ verb: "stand", entityName: QUAY }, 25000);
  const horn = { op: "calendar_horn", row: "calendar_ship_horn", project: "Calendar_HornShip.acp" };
  beat("2a", "ship's horn is silent at 06:30", 6.5, { ...horn, expectSilent: true });
  beat("2b", "ship's horn sounds at 07:00", 7.01, horn);
  beat("2c", "ship's horn sounds at 19:00", 19.01, horn);

  // ---- church hour bell: 07 to 21 (Wednesday)
  on({ verb: "time", hour: 6.5 }, 15000);
  on({ verb: "weekday", words: ["3"] }, 15000);
  on({ verb: "stand", entityName: CHURCH }, 25000);
  const bell = { op: "calendar_bell", row: "calendar_hour_bell", project: "Calendar_BellHour.acp" };
  beat("3a", "church bell is silent at 06:30", 6.5, { ...bell, expectSilent: true });
  beat("3b", "church bell rings at 07:00", 7.01, bell);
  beat("3c", "church bell rings at 21:00", 21.01, bell);
  beat("3d", "church bell is silent at 22:00", 22.01, { ...bell, expectSilent: true });

  // ---- Sunday: the peal at 09:00 wins over the hour bell, the hour bell is back at 10:00
  on({ verb: "time", hour: 8.5 }, 15000);
  on({ verb: "weekday", words: ["7"] }, 15000);
  on({ verb: "stand", entityName: CHURCH }, 25000);
  beat("4a", "Sunday 08:00: the hour bell rings", 8.01, bell);
  const peal = beat("4b", "Sunday 09:00: the service peal rings", 9.01, { op: "calendar_service", row: "calendar_service", project: "Calendar_BellService.acp" });
  // The hour bell row ran in the same 09:00 slot: it must have yielded (a yield line, no ring, no play of its own).
  record("4c", "Sunday 09:00: the hour bell yields to the peal", judge({ ...bell, expectYield: true, ...peal }), "(same 09:00 window)");
  beat("4d", "Sunday 10:00: the hour bell is back", 10.01, bell);

  const out = join(ROOT, "tmp");
  mkdirSync(out, { recursive: true });
  writeFileSync(join(out, "calendar-sound.json"), JSON.stringify(beats, null, 2));
  const failed = beats.filter((b) => !b.ok);
  console.log(`SUMMARY calendar-sound ${failed.length ? "fail" : "ok"} ${beats.length - failed.length}/${beats.length} -> tmp/calendar-sound.json`);
  return failed.length ? 1 : 0;
}

export default {
  name: "calendar-sound-proof",
  usage: "calendar-sound-proof | --selftest   (`up --mission island --profile full --sound`: the church bell, Sunday peal, mine siren and quay horn at their hours, read from the server and client logs)",
  run: (ctx) => run(ctx?.args ?? []),
};
