import { spawn } from "node:child_process";
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { arrive, clientBox, sessionDir } from "../session.mjs";

// Multi-client frame cost of the 0.4.0 systems (docs/testing/perf-2026-12-01.md "Multi-client run"). One island
// session with four clients and the measuring levers, the server started with -lfPerf:
//   $env:LF_PERF = "1"
//   node agent-box/session.mjs up --mission island --clients 4 --profile lowspec --levers uncapped,slog,suncapped --wait
//   node agent-box/session.mjs perf-multiclient arrive
//   node agent-box/session.mjs perf-multiclient baseline 60       all four at the spawn square, nothing staged
//   node agent-box/session.mjs perf-multiclient stage             1 hideout, 2 pirate radio, 3 watcher farmer, 4 pilot
//   node agent-box/session.mjs perf-multiclient measure 150       one `perf` window per client, run at the same time
//   node agent-box/session.mjs down
// Each window prints the client's frame time (World.GetTimeSlice, the `perf` verb) and, from the server's -logStats
// lines of the same window, the server frame time. The server's `[LFDebug:Perf]` counters are in its console.log.

const HERE = dirname(fileURLToPath(import.meta.url));
const HARNESS = join(HERE, "..", "harness.mjs");
const SLOG = /FPS: ([\d.]+), frame time \(avg: ([\d.]+) ms, min: ([\d.]+) ms, max: ([\d.]+) ms.*?Mem: (\d+) kB/;
const HIDEOUT = process.env.PERF_HIDEOUT ?? "Fit_hilltopmast_a_hideout_stash";
const OUTPOST = process.env.PERF_OUTPOST ?? "Fit_outpost_north_camp_clear_box1";
const FARMER = process.env.PERF_FARMER ?? "Fit_leaf_clearing_1_plot_leaf_watcher_farmer";
const RADIO = "{42646EECFBC540D9}Prefabs/Items/Comms/LF_GangRadio.et";
const HANGAR = process.env.PERF_HANGAR ?? "Fit_airfield_apron_airfield_apron_hangar_pad";

const kv = (detail) => Object.fromEntries(String(detail ?? "").split(/\s+/).filter((p) => p.includes("=")).map((p) => [p.slice(0, p.indexOf("=")), p.slice(p.indexOf("=") + 1)]));
const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);

function newestLog(dir) {
  if (!existsSync(dir)) return "";
  const runs = readdirSync(dir).filter((d) => d.startsWith("logs_")).sort();
  const f = runs.length ? join(dir, runs[runs.length - 1], "console.log") : "";
  return f && existsSync(f) ? readFileSync(f, "utf8") : "";
}

// Pure: the server's -logStats lines in a log slice -> mean fps, mean and worst frame ms.
export function serverStats(text) {
  const rows = String(text).split("\n").map((l) => SLOG.exec(l)).filter(Boolean);
  if (!rows.length) return { lines: 0, fps: NaN, avgMs: NaN, maxMs: NaN };
  const mean = (i) => rows.reduce((a, m) => a + Number(m[i]), 0) / rows.length;
  return { lines: rows.length, fps: mean(1), avgMs: mean(2), maxMs: Math.max(...rows.map((m) => Number(m[4]))) };
}

export function selftest() {
  const f = [];
  const line = "x FPS: 30.0, frame time (avg: 33.30 ms, min: 30.00 ms, max: 40.50 ms, a) Mem: 1048576 kB";
  const s = serverStats(`${line}\n${line.replace("40.50", "50.50")}\nnoise`);
  if (s.lines !== 2 || s.maxMs !== 50.5 || Math.abs(s.avgMs - 33.3) > 1e-9) f.push("serverStats parse");
  if (serverStats("nothing").lines !== 0) f.push("serverStats empty");
  if (kv("a=1 b=two c").b !== "two") f.push("kv");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(f.length ? "perf-multiclient selftest: FAIL" : "perf-multiclient selftest: PASS");
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const phase = args[0] ?? "";
  const on = (n, spec, timeout = 15000) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 240)}`);
    return r;
  };
  const server = () => newestLog(join(dir, "server", "logs"));

  if (phase === "arrive") {
    for (const n of [1, 2, 3, 4]) arrive((m, spec, t) => on(m, spec, t), n, wait);
    wait(8000);
    for (const n of [1, 2, 3, 4]) {
      if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" });
      on(n, { verb: "guide", words: ["close"] });
      on(n, { verb: "state" });
    }
    return 0;
  }

  if (phase === "stage") {
    // 1 a hideout with its ambient emitters.
    on(1, { verb: "stand", entityName: HIDEOUT });
    // 2 tuned to the pirate radio at the north camp.
    on(2, { verb: "stand", entityName: OUTPOST });
    on(2, { verb: "itemgive", prefab: RADIO }, 15000);
    wait(1500);
    on(2, { verb: "pirate", words: ["tune"] });
    // 3 beside a watcher farmer at a leaf clearing.
    on(3, { verb: "stand", entityName: FARMER });
    // 4 a pilot in a helicopter at the airfield: licence, money, buy, take out, sit, hover over the pad.
    on(4, { verb: "licence", name: "PILOT" });
    on(4, { verb: "checkpoint", words: ["20"] }, 20000);
    wait(3000);
    on(4, { verb: "stand", entityName: HANGAR, words: ["e3"] });
    wait(2500);
    on(4, { verb: "heli", words: ["buy"] }, 20000);
    wait(2500);
    on(4, { verb: "heli", words: ["takeout"] }, 20000);
    wait(3000);
    let seat;
    for (let i = 0; i < 6; i++) {
      seat = on(4, { verb: "vehicle", words: ["enter", "driver", "r=40", "veh_UH1H"] }, 15000);
      if (seat.status === "ok") break;
      wait(2000);
    }
    const pad = kv(on(4, { verb: "heli", words: ["state"] }).detail);
    const [px, , pz] = String(pad.pos ?? "0,0,0").split(",").map(Number);
    on(4, { verb: "heli", words: ["hover", String(px), String(pz), "12", "600000"] }, 15000);
    return seat?.status === "ok" ? 0 : 1;
  }

  if (phase === "radio") {
    // Client 2 carries a gang radio on the pirate station (`radio off` powers it down for the A/B window).
    if (args[1] === "off") return on(2, { verb: "pirate", words: ["off"] }).status === "ok" ? 0 : 1;
    on(2, { verb: "itemgive", prefab: RADIO }, 15000);
    wait(1500);
    return on(2, { verb: "pirate", words: ["tune"] }).status === "ok" ? 0 : 1;
  }

  if (phase === "solo") {
    // One client alone on the box (no clamp from other clients): `solo <n> spawn|hideout|farmer|outpost-off|outpost-on|heli <seconds>`.
    const n = Number(args[1] ?? 1);
    const where = args[2] ?? "spawn";
    const seconds = Number(args[3] ?? 45);
    if (where === "hideout") on(n, { verb: "stand", entityName: HIDEOUT });
    if (where === "farmer") on(n, { verb: "stand", entityName: FARMER });
    if (where === "outpost-off" || where === "outpost-on") {
      on(n, { verb: "stand", entityName: OUTPOST });
      on(n, { verb: "itemgive", prefab: RADIO }, 15000);
      wait(1500);
      on(n, { verb: "pirate", words: [where === "outpost-on" ? "tune" : "off"] });
    }
    if (where === "heli") {
      on(n, { verb: "licence", name: "PILOT" });
      on(n, { verb: "checkpoint", words: ["20"] }, 20000);
      wait(3000);
      on(n, { verb: "stand", entityName: HANGAR, words: ["e3"] });
      wait(2500);
      on(n, { verb: "heli", words: ["buy"] }, 20000);
      wait(2500);
      on(n, { verb: "heli", words: ["takeout"] }, 20000);
      wait(3000);
      for (let i = 0; i < 6; i++) {
        if (on(n, { verb: "vehicle", words: ["enter", "driver", "r=40", "veh_UH1H"] }, 15000).status === "ok") break;
        wait(2000);
      }
      const pad = kv(on(n, { verb: "heli", words: ["state"] }).detail);
      const [px, , pz] = String(pad.pos ?? "0,0,0").split(",").map(Number);
      on(n, { verb: "heli", words: ["hover", String(px), String(pz), "12", "600000"] }, 15000);
    }
    wait(8000);
    const before = server().length;
    const r = on(n, { verb: "perf", seconds, label: `solo_${where.replace(/-/g, "_")}` }, (seconds + 20) * 1000);
    const s = serverStats(server().slice(before));
    console.log(`SOLO ${where}: ${String(r.detail).replace(/\s+/g, " ").slice(0, 220)} | server ${s.lines} lines ${s.avgMs.toFixed(2)} ms avg ${s.maxMs} ms worst`);
    return r.status === "ok" ? 0 : 1;
  }

  if (phase === "baseline" || phase === "measure") {
    const seconds = Number(args[1] ?? 60);
    const label = phase === "baseline" ? "base" : "staged";
    const before = server().length;
    const runOne = (n) => new Promise((resolve) => {
      const p = spawn(process.execPath, [HARNESS, "--client", String(n), "perf", String(seconds), `${label}_c${n}`], { cwd: join(HERE, "..", ".."), windowsHide: true });
      let out = "";
      p.stdout.on("data", (d) => { out += d; });
      p.stderr.on("data", (d) => { out += d; });
      p.on("close", () => resolve({ n, out: out.trim() }));
    });
    const results = await Promise.all([1, 2, 3, 4].map(runOne));
    const s = serverStats(server().slice(before));
    for (const r of results) console.log(`client ${r.n} ${label}: ${r.out.replace(/\s+/g, " ").slice(0, 300)}`);
    console.log(`server ${label}: ${s.lines} -logStats lines, ${s.fps.toFixed(1)} fps, ${s.avgMs.toFixed(2)} ms avg, ${s.maxMs} ms worst`);
    console.log("PERFMULTI_JSON " + JSON.stringify({ label, seconds, at: new Date().toISOString(), clients: results, server: s }));
    return 0;
  }

  console.log("usage: perf-multiclient arrive | baseline <s> | stage | measure <s> | --selftest");
  return 1;
}

export default {
  name: "perf-multiclient",
  // The wrapper's player reset would power the radio down and undo the staging between phases.
  noReset: true,
  usage: "perf-multiclient arrive|baseline <s>|stage|measure <s>   (LF_PERF=1 up --mission island --clients 4 --levers uncapped,slog,suncapped)",
  run: (ctx) => run(ctx?.args ?? []),
};
