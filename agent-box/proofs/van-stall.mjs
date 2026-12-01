import { arrive, clientBox, sessionDir } from "../session.mjs";

// The cash van stall (#5630): times the longest server frame after each part of the van's step, and after the
// LF_Cleanup sweep that shares its five-minute beat (the real cause), through the server harness verb
// `vanstall <mode> <routeId>` (LF_CashVanStallHarness.c). One island session:
//   node agent-box/session.mjs up --mission island --clients 1 --wait
//   node agent-box/session.mjs van-stall arrive
//   node agent-box/session.mjs van-stall run step,van,box,restock 3
//   node agent-box/session.mjs van-stall check 3        exit 1 when a step's longest frame is over the budget
//   node agent-box/session.mjs down
// Each line is `pre=<ms>` (longest frame in the second before) and `post=<ms>` (the 4 s after).

const ROUTE = process.env.VAN_ROUTE ?? "saint-philippe.cashvan";
export const BUDGET_MS = 100;
const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);

// Pure: `vanstall mode=step pre=12 post=1700 frames=90` -> { mode, pre, post, frames }.
export function parseLine(detail) {
  const m = /vanstall mode=(\S+) pre=(\d+) post=(\d+) frames=(\d+)/.exec(String(detail ?? ""));
  if (!m) return null;
  return { mode: m[1], pre: Number(m[2]), post: Number(m[3]), frames: Number(m[4]) };
}

export function selftest() {
  const f = [];
  const r = parseLine("ok vanstall mode=step pre=12 post=1700 frames=90");
  if (!r || r.mode !== "step" || r.post !== 1700 || r.pre !== 12 || r.frames !== 90) f.push("parseLine");
  if (parseLine("error busy") !== null) f.push("parseLine error");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(f.length ? "van-stall selftest: FAIL" : "van-stall selftest: PASS");
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout = 15000) => {
    h.setBoxes([clientBox(dir, n)]);
    return h.sendCommand(spec, timeout);
  };
  const phase = args[0] ?? "";
  if (phase === "arrive") {
    arrive(on, 1, wait);
    wait(6000);
    return on(1, { verb: "state" }).status === "ok" ? 0 : 1;
  }
  if (phase !== "run" && phase !== "check") {
    console.log("usage: van-stall arrive | run <mode,...> [reps] | check [reps]");
    return 2;
  }
  const modes = phase === "check" ? ["step", "cleanupsliced"] : String(args[1] ?? "none,step").split(",");
  const reps = Number(phase === "check" ? args[1] ?? 3 : args[2] ?? 3);
  const rows = [];
  for (const mode of modes) {
    for (let i = 0; i < reps; i++) {
      const r = on(1, { verb: "vanstall", words: [mode, ROUTE] }, 20000);
      const p = parseLine(r.detail);
      if (!p) {
        console.log(`FAIL  ${mode} #${i + 1}: ${r.status} ${r.detail}`);
        return 1;
      }
      rows.push(p);
      console.log(`${mode.padEnd(9)} #${i + 1}  pre=${String(p.pre).padStart(5)} ms  post=${String(p.post).padStart(5)} ms  frames=${p.frames}`);
    }
  }
  if (phase === "check") {
    const worst = Math.max(...rows.map((r) => r.post));
    console.log(`van-stall check: worst frame after a van step or a cleanup sweep ${worst} ms (budget ${BUDGET_MS} ms) ${worst <= BUDGET_MS ? "PASS" : "FAIL"}`);
    return worst <= BUDGET_MS ? 0 : 1;
  }
  return 0;
}

export default {
  name: "van-stall",
  noReset: true,
  usage: "van-stall arrive | run <none,step,van,box,restock,vanraw,vanport,vansleep,vanoff> [reps] | check [reps]   (up --mission island --clients 1)",
  run: (ctx) => run(ctx?.args ?? []),
};
