import { readFileSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";

// Old Pascal, the prison break contact, in the Saint-Philippe bar (#5328, BB-13b): the placed bare SCR_ChimeraCharacter
// stays where the fit put him and offers both contact rows.
//   tools\cli session up --mission island --clients 1 --profile lowspec --wait
//   node agent-box/session.mjs island-pascal-proof
//   tools\cli session down
// The player stands beside him, the nearest actions list both contact rows, the ask row runs and the server logs the answer; after
// 90 s the player is stood beside him again and lands on the same spot (a character the AI had walked off would move that spot).
async function runIslandPascalProof() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const serverLog = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8") : "";
  };
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}${ok ? "" : `: ${why}`}`); };
  const PASCAL = "Fit_saint_philippe_bar_bar_pascal";
  const spot = () => {
    const s = parseState(on(1, { verb: "state" }, 10000).detail);
    return String(s.pos ?? s.position ?? "");
  };

  arrive(on, 1, wait);
  wait(3000);
  on(1, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
  wait(8000);
  on(1, { verb: "stand", entityName: PASCAL });
  wait(2500);
  const first = spot();
  const rows = String(on(1, { verb: "look" }).detail);
  step("Pascal stands in the bar and the player can reach him", first.length > 0, `pos=${first}`);
  step("his two contact rows are offered", /LF_PrisonBreakContactAction/.test(rows), rows.slice(0, 200));
  on(1, { verb: "use", className: "LF_PrisonBreakContactAction", entityName: PASCAL }, 10000);
  wait(2500);
  step("the ask row runs on the server", /LFDebug:PrisonBreak\] contact asked about the cell/.test(serverLog()), "no 'contact asked about the cell' line");
  wait(90000);
  on(1, { verb: "stand", entityName: PASCAL });
  wait(2500);
  const second = spot();
  step("Pascal has not moved in 90 s", first === second, `${first} then ${second}`);

  const failed = steps.filter((s) => !s.ok);
  console.log("");
  for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
  console.log(failed.length ? `island pascal proof: FAIL (${failed.length} of ${steps.length})` : `island pascal proof: PASS (${steps.length} steps)`);
  return failed.length ? 1 : 0;
}

export default {
  name: "island-pascal-proof",
  usage: "island-pascal-proof   (up --mission island --clients 1 --profile lowspec)",
  run: () => runIslandPascalProof(),
};
