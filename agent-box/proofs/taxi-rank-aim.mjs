import { arrive, clientBox, sessionDir } from "../session.mjs";

// A taxi rank's "Start a run" is the row a player at the pad must be offered (#6151, #6685). The pad has no mesh: its
// pick is the context sphere (`default`, radius 4, a point 1 m over the pad), and the stand pole sign's own Read row used
// to win it when the sign sat 0.24 m from the pad. One client on `up --mission island`: it stands 1.2 m from the pad on
// each of four sides (`stand <pad> e1|w1|n1|s1`, turned to face it) and reads `aim` at view pitch 0, -15 and -30 (a
// player looking at the pad from where they stand). A cell passes when the engine's pick under the crosshair is
// `LF_JobStartRunAction` (`selected=`), not the sign's Read row.
//   node agent-box/session.mjs taxi-rank-aim --place montignac [--pad Fit_montignac_taxi_job_taxi_pad] [--verbose]
// `--place` is the layer's place word with `-` written `_` in the entity names (`saint_philippe`).

const SIDES = ["e1", "w1", "n1", "s1"];
const PITCHES = [0, -15, -30, -45];
// The pad is a mesh-less entity: the engine finds it only when the aim ray ends on a solid within about 0.6 m of the pad's
// origin (a pad on the ground is found only by looking down at -45 or lower). The kit lifts the pad onto the stand pole
// (`lift` 1.5 m over the kerb), so a ray at the pole's body, pitch 0 to -30 from 1.2 m (eye 1.8 m), ends near it and wins
// the pick; the sign plate's Read row is picked by looking up at the plate (pitch +20 and above).
// A pitch listed here is printed (INFO) but not counted: -45 reaches the ground at the pole's foot, which only some ranks hold.
const INFO_PITCHES = [-45];
const ROW = "LF_JobStartRunAction";

export function selectedStartRun(aim) {
  return new RegExp(`selected=[^\\s,@]*${ROW}`).test(String(aim));
}

async function run() {
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : dflt; };
  const verbose = process.argv.includes("--verbose") || !!process.env.LF_PROOF_NOTES;
  const place = flag("--place", "");
  const pad = flag("--pad", place ? `Fit_${place.replace(/-/g, "_")}_taxi_job_taxi_pad` : "");
  if (!pad) { console.log("taxi-rank-aim: name --place <place> or --pad <entity>"); return 1; }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (spec, timeout) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout);
    if (verbose) console.log(`client 1: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 240)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(3000);
  on({ verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
  wait(1500);
  const cells = [];
  let stoodSides = 0;
  for (const side of SIDES) {
    const s = on({ verb: "stand", entityName: pad, side }, 30000);
    if (s.status !== "ok") { console.log(`${side}: stand ${String(s.detail).slice(0, 80)}`); if (/entity_not_found/.test(String(s.detail))) break; continue; }
    stoodSides++;
    wait(1500); // the pole streams in after a stand: the first read on a fresh spot can be `none`
    for (const pitch of PITCHES) {
      on({ verb: "input", action: "CharacterPitch", value: pitch }, 8000);
      const aim = String(on({ verb: "aim", words: [] }, 10000).detail);
      const ok = selectedStartRun(aim);
      const info = INFO_PITCHES.includes(pitch);
      if (!info) cells.push({ side, pitch, ok });
      console.log(`${info ? "INFO" : ok ? "PASS" : "FAIL"} ${side} pitch ${pitch}: ${aim.replace(/^aim /, "").replace(/ menu=.*$/, "").slice(0, 150)}`);
    }
  }
  on({ verb: "input", action: "CharacterPitch", value: 0 }, 8000);
  const bad = cells.filter((c) => !c.ok);
  console.log(`taxi-rank-aim: ${cells.length - bad.length} of ${cells.length} cells select ${ROW} (${stoodSides} sides stood)`);
  if (!cells.length || bad.length) { console.log(`taxi-rank-aim: FAIL ${pad} (${bad.map((c) => `${c.side}@${c.pitch}`).join(" ") || "no cells"})`); return 1; }
  console.log(`taxi-rank-aim: PASS ${pad}`);
  return 0;
}

export default {
  name: "taxi-rank-aim",
  usage: "taxi-rank-aim --place <place> [--pad <entity>] [--verbose]   (one client on `up --mission island`; pitch 0/-15/-30 at 1.2 m on four sides must select Start a run)",
  run: () => run(),
};
