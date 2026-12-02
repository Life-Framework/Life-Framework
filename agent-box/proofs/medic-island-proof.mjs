import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// #5065 medic half: the handbook page "The hospital" says anyone may sign on at the clinic's medic duty desk. A fresh
// arrival with no ID card clocks in there and is a medic on duty (no licence, no roster; `LF_DutyAction` with the MEDIC
// role). Clocks out again afterwards so the session is left as it was.
//
//   node agent-box/session.mjs up --mission island --profile lowspec
//   node agent-box/session.mjs medic-island-proof
//   node agent-box/session.mjs down
const DESK = "Fit_saint_philippe_clinic_lf_medic_duty_desk";

// Pure. The failures for the account state read before and after the clock-in (`parseState` objects).
export function judgeClockIn(before, after) {
  const fails = [];
  if (String(before.faction) !== "CIVILIAN" || String(before.duty) !== "0") fails.push(`start: expected a civilian off duty, read faction=${before.faction} duty=${before.duty}`);
  if (String(before.idcard) !== "none") fails.push(`start: expected no ID card, read idcard=${before.idcard} (the proof is about signing on without one)`);
  if (String(after.faction) !== "MEDIC" || String(after.duty) !== "1") fails.push(`clock-in: expected faction=MEDIC duty=1, read faction=${after.faction} duty=${after.duty}`);
  return fails;
}

async function run() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (spec, timeout = 15000) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`${r.line.replace(/^\d+ /, "")} -> ${r.status} ${r.detail}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);

  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(6000);
  const before = parseState(on({ verb: "state" }, 10000).detail);

  const stand = on({ verb: "stand", entityName: DESK }, 20000);
  wait(2500);
  const look = on({ verb: "look" });
  const offered = String(look.detail).split(",").includes("LF_DutyAction");
  const used = on({ verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(2500);
  const after = parseState(on({ verb: "state" }, 10000).detail);

  const fails = judgeClockIn(before, after);
  if (stand.status !== "ok") fails.push(`stand ${DESK}: ${stand.detail}`);
  if (!offered) fails.push(`look at the desk does not list LF_DutyAction: ${look.detail}`);
  if (used.status !== "ok") fails.push(`use LF_DutyAction ${DESK}: ${used.detail}`);

  // Leave the account as found: the same row clocks out.
  if (String(after.faction) === "MEDIC") {
    on({ verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
    wait(1500);
  }
  if (fails.length) {
    for (const f of fails) console.log(`FAIL ${f}`);
    console.log(`SUMMARY medic-island-proof fail ${fails.length} check(s)`);
    return 1;
  }
  console.log("SUMMARY medic-island-proof ok a newcomer with no ID card clocked in at the clinic desk: faction=MEDIC duty=1");
  return 0;
}

export default {
  name: "medic-island-proof",
  usage: "medic-island-proof   (up --mission island --profile lowspec, one client; clocks in at the clinic desk with no ID)",
  run: () => run(),
};
