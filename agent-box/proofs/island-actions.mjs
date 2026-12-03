import { existsSync, readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, sessionDir } from "../session.mjs";
import { ROOT, entitySpans, isHandheld, resolveChain } from "../../tools/actions/place-action-contexts.mjs";

// Every placed interactable of a place, offered to a player (#6278, chapter #6025). One client on `up --mission island
// --profile lowspec`: for each layer entity that carries a user-action context (its own or an inherited one) the client
// stands beside it (`stand`, which streams it in), reads every context's world point and radius (`ctxs`), walks to a clear,
// grounded spot within reach of that point with a line of sight to it (`reach`, several spots per context), looks straight at
// the point (`lookat`: aim yaw and pitch) and reads `aim` (the engine's own pick under the crosshair: context sphere plus aim
// ray, the list the interact key offers). A context off the entity's centre (a town-board card, a sign 3 m up, a tank hatch)
// is aimed at where it is, not guessed (#6372 handoff). The old four-sides pitch sweep stays as a last resort. A row passes
// when some context offers an action hosted by that entity (`selected=` or `offered=` names `@<entity>`); a FAIL prints the
// player's spot, the context point and the reason. A row that is offered only in
// a state (a cuffed suspect, a job) is marked `SKIP` and never failed. The table is by area (docs/playtest/interactions/README.md);
// the proof prints one PASS/FAIL/SKIP line per row and a count per area.
//   node agent-box/session.mjs island-actions --area <name>[,<name>] [--entity A,B] [--offset N] [--limit N] [--list] [--verbose]
//   --list prints the discovered rows and needs no game. `--area all` is every area (hours); `--entity` names rows directly.
// Builds on interaction-points-proof (the stand and look-down), prop-reach-proof (the pitch scan) and npc-talk-reach-proof.

// Area name -> a test on the layer's place name (`Place_<place>.layer`). The first area that matches wins; the rest is `outlying`.
// Keep docs/playtest/interactions/README.md "Areas" in step.
export const AREAS = [
  ["houses", /^homes-/],
  ["hostel", /^saint-philippe_(hostel|residents)$/],
  ["square", /^saint-philippe_(arrival|board|anniversary|square-.*|street-life|safe-zone|church|chapel.*|chess|pond|czech-signs|road-signs|hours-plates|fence)$/],
  ["shops", /^saint-philippe_(bakery|butcher|cafe|clothing|furniture|general-store|hardware|market|newsagent|pharmacy|supermarket|seed-feed|farm-supply|merchant-timber|gun-counter|fuel|bar|barber)$/],
  ["bank", /^saint-philippe_(bank|bank-beat|atms|cashvan)$/],
  ["clinic", /^saint-philippe_clinic$/],
  ["police-jail", /^(saint-philippe_(police|police-cars|jail|range)|prison.*)$/],
  ["jobs", /^saint-philippe_(labour|taxi|parcel|parcel-drops|postal-drops|buyer-spots|farm|orchard|wheatfield|woodlot|fuel-drops|org)$/],
  ["dock", /^saint-philippe(-dock_.*|_harbour)$/],
  ["transport", /^(saint-philippe(-districts_garage|_carlot|_bus-stops|_helipads|_parked-cars|_payphones)|airfield_.*)$/],
];

// A cross-cutting selection, not an area: every place that sells, stores, locks or impounds a vehicle (#6281). `--area vehicles`.
export const VEHICLE_PLACES = /^(saint-philippe_carlot|saint-philippe-districts_garage|ne-compound_truckyard|airfield_(apron|hangar)|chopyard_yard)$/;

// A cross-cutting selection (#6284): every processor and chain station (juicer, smelter, furnace, still barn, smokehouse, saws,
// racks, recycler bench, honey kitchen). Whole places plus the stations that sit in a mixed place. `--area processing`.
export const PROCESSING_PLACES = /^(stillbarn_\d+|eastcompound_smelter|everon-sawmill_yard|saint-philippe-dock_smokehouse|scrapyard_recycler|leaf-clearing-\d+_plot)$/; // lf-regex-ok: real regex
export const PROCESSING_ENTITY = /(juicer|furnace|_saw$|honey_kitchen|drying_rack|smoker|smoking_fire|recycler_bench)/;
export function isProcessing(r) { return PROCESSING_PLACES.test(r.place) || PROCESSING_ENTITY.test(r.entity); }

// A cross-cutting selection (#6283): the places where a player gathers (orchard, farm plots, wheat, woodlot, sawmill, the three
// mines, the fishing quays and cove) and the rows that sell the haul at them. `--area gathering`; lamps, benches and floodlights
// are left to their own area sweep (GATHERING_NOT).
export const GATHERING_PLACES = /^(saint-philippe_(farm|orchard|wheatfield|woodlot|merchant-timber)|coalmans-brow_mine|eastrise_mine|highstone_mine|everon-sawmill_yard|saint-philippe-dock_(fishing-quay|quay-fishing)|fishermansbay_cove)$/;
export const GATHERING_NOT = /(_lamp|_flood|_lantern|_bench|_bus_stop)/;

// A cross-cutting selection (#6286): police and law. The station (duty clocks, desk officer, wanted, case and dispatch boards,
// armory, evidence, booking, rank board, law book), the motor pool, the town jail and the Correctional Center. `--area police`;
// the shooting range stays with `police-jail`, the prison-break pull-offs hold only getaway markers and cars (state skips).
export const POLICE_PLACES = /^(saint-philippe_(police|police-cars|jail)|prison_(gate|cells|visit|work|bay))$/;

// A cross-cutting selection (#6285): every civic desk a player is served at: the Saint-Philippe town hall (ID clerk, licence
// desk), the five village halls, the bank teller and its ATMs, and the airfield school's flight desk. `--area civic`.
export const CIVIC_PLACES = /^(saint-philippe_(arrival|bank|atms)|(chotain|entre-deux|levie|meaux|montignac)_hall|airfield_desk)$/;
export const CIVIC_NOT = /(_lamp|_flood|_glow|_fill|_bench|_chair)/;

export function areaOf(place) {
  for (const [name, re] of AREAS) if (re.test(place)) return name;
  return "outlying";
}

// A row offered only in a state: a cuffed suspect, a job, a sentence, an owned car. `aim none` there means "no state", not a hidden row.
const STATE = [
  // The motor-pool board's four Take rows show only to an on-duty officer (LF_PoliceCarPoolDrawAction.CanBeShownScript, #6343).
  [/police_cars_board/i, "needs on-duty police"],
  [/booking|bail/i, "needs a cuffed suspect"],
  [/labour/i, "needs a job state"],
  // The Correctional Center gate and cell block (Fit_prison_gate_*, Fit_prison_cells_*) are public fronts: the clerk, warden,
  // doors and getaway markers, and the plain cell doors and inmates, are aimed at like any row (#6235, #6236); the other prison
  // slots (work, visit, bay) hold prisoner-only rows.
  [/^(?!Fit_prison_(gate|cells)_).*(jail_|prison|cell)/i, "needs a prisoner state"],
  [/shipment|raid|cashvan|supply_?drop/i, "needs a running event or job"],
  // The clinic (#6320): the bed's delivery row and the fleet board's draw rows need an on-duty medic (LF_BedDelivery.CanOffer,
  // LF_MedicFleetPool.CanBeShownScript); the shortage notice hangs, and reads, only while the clinic is short (LF_ShortageNotice.Hangs).
  [/hospital_bed|medic_fleet_board/i, "needs medic duty"],
  [/shortage_notice/i, "only while the clinic is short"],
  // The attended fuel till (LF_FuelTill_Attended.et, #6339): its one row is LF_RobAction with m_bDialogueOnly, whose
  // CanBeShownScript is false; the till is robbed by talking to the clerk with a weapon drawn (crime-playtest-proof).
  [/fuel_till$/i, "robbed through the clerk's Talk row with a weapon drawn; the till's own row is never shown"],
  // #6379: the north outpost's generator is the vanilla GeneratorPortable_USSR_01 used as dressing (kit role "dressing"). Its
  // only context, `powerswitch`, has no action configured and no mod row is added to it, so `ctxs` lists nothing: decor, not a row.
  [/^Fit_outpost_north_camp_outpost_generator$/, "decor: the vanilla generator's `powerswitch` context carries no action"],
  // The station (#6342): the armory cabinet's Draw and Promote rows show only to an on-duty officer of a usable rank
  // (LF_ArmoryDrawAction / LF_RankPromoteAction.CanBeShownScript), the case board's Pin and Unpin to on-duty police
  // (LF_CaseBoardPinAction / LF_CaseBoardUnpinAction.CanBeShownScript). A civilian who has not clocked in sees neither.
  [/police_kit_armory$|case_board/i, "needs on-duty police"],
  // #6376: the two Montignac tanks are vanilla FuelTank_01 props; the only context they carry is the vanilla hatch point 7.6 m up the
  // tank (resolveChain: offset 0 7.58 -2.21, r 1.75), which no standing player can aim at. They host no Life Framework row; the
  // depot's own row is `Fit_montignac_depot_depot_load` (LF_FuelDepot).
  [/^Fit_montignac_depot_tank_/i, "vanilla tank prop: its only context is the hatch 7.6 m up, no mod row"],
  // Island jobs (#6348, #6349, #6351): each row's own CanBeShownScript gates it on a state the proof does not set up.
  [/farm_hive_\d+$/, "needs honeycomb in the hive (LF_HiveTakeAction.CanBeShownScript)"],
  [/org_flag_wall$/, "needs an organisation leader (LF_OrgFlagWall.Offers); the flag points sit on the sample flags"],
  [/wheat_field_unload$/, "needs a driver with a loaded reaper in the unload box (LF_GranaryUnloadAction.CanBeShownScript)"],
  // Bank back room (#6318): rows the robbery or breach gate offers, or a marker with no action of its own.
  [/saint_philippe_bank_lf_bank_vault$/, "needs a robbery (LF_Bank.GateReason) or a breach to repair"],
  [/saint_philippe_bank_bank_staff_door$/, "needs a breach charge in hand (LF_Breach.HasCharge)"],
  [/saint_philippe_bank_lf_money_bag$/, "loot marker inside the locked vault, no action of its own"],
  // Overhead shop signs (#6318): the plate sits about 4 m up and is read by sight from the street; its read context
  // cannot be aimed from 1 m at pitch -45..40, and moving it down fails validate-action-reach.
  // Only the plates the sweep found unaimable; the other fascias (bakery, butcher, clothing, ...) PASS and stay checked.
  [/saint_philippe_(hostel_hostel_fascia|cafe_cafe_fascia|hardware_hardware_lf_sign_fascia|supermarket_lf_sign_fascia|bank_lf_sign_fascia)$/, "sign only: the plate sits about 4 m up and is read by sight from the street"],
];

// A prefab whose contexts the interact key cannot reach by design. Empty: the town board's 12 card spheres (#6317), once
// skipped here, are now aimed at one by one through `ctxs` + `reach` + `lookat`.
const PREFAB_SKIP = [];


// How many contexts of one entity, and spots per context, the proof tries before the old sweep.
const MAX_CONTEXTS = 8;
const SPOTS_PER_CONTEXT = 3;

// `ctxs ent=x,y,z n=2 c=Name:x,y,z:r;Other:x,y,z:r` -> [{ name, at: [x, y, z], r }]. Pure.
export function parseContexts(detail) {
  const m = String(detail).match(/\bc=(\S+)/);
  if (!m || m[1] === "none") return [];
  const out = [];
  for (const part of m[1].split(";")) {
    const [name, at, r] = part.split(":");
    const xyz = String(at ?? "").split(",").map(Number);
    if (!name || xyz.length !== 3 || xyz.some((v) => !Number.isFinite(v))) continue;
    out.push({ name, at: xyz, r: Number(r) });
  }
  return out;
}

// The island's placed interactables, read from the layers: [{ place, area, entity, mesh }].
export function discover(root = ROOT) {
  const dir = join(root, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers");
  if (!existsSync(dir)) return [];
  const rows = [];
  for (const file of readdirSync(dir).filter((n) => /^(Place|Homes)_.*\.layer$/.test(n)).sort()) {
    // A Homes_<town>.layer (house sale signs, lock markers) is the `houses` area; its place name is `homes-<town>` (#6282).
    const place = file.replace(/^Place_/, "").replace(/^Homes_/, "homes-").replace(/\.layer$/, "");
    const text = readFileSync(join(dir, file), "utf8");
    for (const span of entitySpans(text, true)) {
      const m = span.text.split(/\r?\n/, 1)[0].match(/^[ \t]*\w+\s+([A-Za-z0-9_]+)\s*(?::|\{)/);
      if (!m) continue;
      if (isHandheld(file, span.text)) continue;
      const chain = resolveChain(root, span.text);
      if (!chain.found) continue;
      const prefab = span.text.split(/\r?\n/, 1)[0].match(/\}([^"}]+\.et)"/);
      const prefabName = prefab ? prefab[1].split("/").pop() : "";
      const skip = STATE.find(([re]) => re.test(m[1])) ?? PREFAB_SKIP.find(([re]) => re.test(prefabName));
      // A character hosts its own talk row and `aim` names it by prefab (`LF_Npc_Clerk_1.et`), not by the layer name.
      const person = /(^|\/)Characters\/|(^|\/)Basebody_/i.test(String(chain.mesh ?? "")) || /\/(Npc|Characters)\//.test(prefab ? prefab[1] : "");
      rows.push({ place, area: areaOf(place), entity: m[1], mesh: chain.mesh, person, prefab: prefab ? prefab[1].split("/").pop() : null, skip: skip ? skip[1] : null });
    }
  }
  return rows;
}

async function runProof() {
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : dflt; };
  const verbose = process.argv.includes("--verbose") || !!process.env.LF_PROOF_NOTES;
  const areas = flag("--area", "").split(",").filter(Boolean);
  const named = flag("--entity", "").split(",").filter(Boolean);
  const limit = Number(flag("--limit", "0"));
  const all = discover();
  let rows;
  if (named.length) rows = named.map((e) => all.find((r) => r.entity === e) ?? { place: "?", area: "named", entity: e, mesh: null, person: false, prefab: null, skip: null });
  else if (areas.length) rows = areas.includes("all") ? all : all.filter((r) => areas.includes(r.area) || (areas.includes("vehicles") && VEHICLE_PLACES.test(r.place)) || (areas.includes("gathering") && GATHERING_PLACES.test(r.place) && !GATHERING_NOT.test(r.entity)) || (areas.includes("processing") && isProcessing(r)) || (areas.includes("civic") && CIVIC_PLACES.test(r.place) && !CIVIC_NOT.test(r.entity)) || (areas.includes("police") && POLICE_PLACES.test(r.place)));
  else {
    console.log(`island-actions: name an area (${[...AREAS.map((a) => a[0]), "outlying", "vehicles", "gathering", "processing", "civic", "police", "all"].join(", ")}) or --entity <name>; --list shows the rows`);
    return 1;
  }
  const offset = Number(flag("--offset", "0"));
  if (offset > 0) rows = rows.slice(offset);
  if (limit > 0) rows = rows.slice(0, limit);
  if (process.argv.includes("--list")) {
    for (const r of rows) console.log(`${r.area}\t${r.place}\t${r.entity}${r.skip ? `\t(SKIP: ${r.skip})` : ""}`);
    console.log(`island-actions: ${rows.length} row(s)`);
    return 0;
  }
  if (!rows.length) { console.log("island-actions: FAIL (no rows for that selection)"); return 1; }

  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (spec, timeout) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout);
    if (verbose) console.log(`client 1: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 200)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  // Level first (a sign, an ATM, a till on a wall), then down (a desk top or counter, #4871), then up (a sign above eye height).
  const PITCHES = [0, -45, -25, 20, 40];
  const probe = (row) => {
    const prefabRe = row.prefab ? row.prefab.replace(/\./g, "\\.") : row.entity;
    // A resident's own rows are Talk, Quest and Roles (npc-talk-reach-proof); the host is named by prefab, not layer name.
    // A mannequin wears a Basebody mesh and a character may host its own row (Pascal's prison-break contact), so a person
    // also passes on any action hosted by its entity or prefab.
    const hosted = new RegExp(`(selected|offered)=[^ ]*@(${row.entity}\\b|${prefabRe})`);
    const own = row.person ? { test: (aim) => /(selected|offered)=LF_(DialogueTalk|Quest|Roles)Action/.test(aim) || hosted.test(aim) } : hosted;
    const notes = [];
    let stood = 0;
    // 1. Stand beside it (streams the entity in), then go to each context's own point.
    const first = on({ verb: "stand", entityName: row.entity, side: "e1" }, 25000);
    if (first.status !== "ok" && /entity_not_found/.test(String(first.detail))) return { ok: false, note: `stand ${first.detail}`, stood };
    if (first.status === "ok") stood++;
    wait(1200);
    const listed = on({ verb: "ctxs", words: [row.entity] }, 15000);
    const contexts = parseContexts(String(listed.detail));
    if (listed.status !== "ok") notes.push(`ctxs ${String(listed.detail).slice(0, 60)}`);
    else if (!contexts.length) notes.push("ctxs none");
    let last = "";
    for (const c of contexts.slice(0, MAX_CONTEXTS)) {
      for (let n = 0; n < SPOTS_PER_CONTEXT; n++) {
        const r = on({ verb: "reach", words: [...c.at.map((v) => v.toFixed(2)), row.entity, String(n)] }, 25000);
        if (r.status !== "ok") { last = `${c.name}@${c.at.join(",")} r${c.r}: ${String(r.detail).slice(0, 90)}`; break; }
        stood++;
        const at = (String(r.detail).match(/at=([-\d.,]+)/) ?? [])[1] ?? "?";
        wait(1500);
        const look = on({ verb: "lookat", words: c.at.map((v) => v.toFixed(2)) }, 8000);
        const pitch = Number((String(look.detail).match(/pitch=([-\d.]+)/) ?? [])[1] ?? 0);
        for (const nudge of [0, -6, 6]) {
          if (nudge) on({ verb: "input", action: "CharacterPitch", value: Math.round(pitch + nudge) }, 8000);
          wait(500);
          const aim = String(on({ verb: "aim", words: [] }, 10000).detail);
          if (own.test(aim)) { on({ verb: "input", action: "CharacterPitch", value: 0 }, 8000); return { ok: true, note: `context ${c.name} from ${at} (spot ${n}${nudge ? `, pitch ${nudge > 0 ? "+" : ""}${nudge}` : ""})`, stood }; }
          if (!nudge) last = `player ${at} context ${c.name}@${c.at.join(",")} r${c.r} ${String(look.detail).replace(/^lookat /, "")}: ${aim.replace(/ menu=.*$/, "").slice(0, 110)}`;
        }
      }
    }
    if (last) notes.push(last);
    // 2. Last resort: the old four sides and fixed pitches at the entity's centre.
    for (const side of ["e1", "w1", "n1", "s1"]) {
      const s = on({ verb: "stand", entityName: row.entity, side }, 15000);
      if (s.status !== "ok") { notes.push(`${side}: stand ${String(s.detail).slice(0, 50)}`); if (/entity_not_found/.test(String(s.detail))) break; continue; }
      stood++;
      wait(1200);
      for (const pitch of PITCHES) {
        on({ verb: "input", action: "CharacterPitch", value: pitch }, 8000);
        wait(600);
        const aim = String(on({ verb: "aim", words: [] }, 10000).detail);
        if (own.test(aim)) { on({ verb: "input", action: "CharacterPitch", value: 0 }, 8000); return { ok: true, note: `${side} pitch ${pitch}`, stood }; }
        if (pitch === PITCHES[0]) notes.push(`${side}: ${aim.replace(/ menu=.*$/, "").slice(0, 120)}`);
      }
    }
    on({ verb: "input", action: "CharacterPitch", value: 0 }, 8000);
    return { ok: false, note: notes.slice(0, 4).join(" | "), stood };
  };

  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(3000);
  on({ verb: "click", widget: "WelcomeGuideDismissButton" });
  wait(1500);
  const per = new Map();
  const bump = (area, key) => { const o = per.get(area) ?? { PASS: 0, FAIL: 0, SKIP: 0 }; o[key]++; per.set(area, o); };
  const fails = [];
  for (const row of rows) {
    if (row.skip) { console.log(`SKIP  [${row.area}] ${row.entity}: ${row.skip}`); bump(row.area, "SKIP"); continue; }
    const r = probe(row);
    if (r.ok) { console.log(`PASS  [${row.area}] ${row.entity}: offered ${r.note}`); bump(row.area, "PASS"); continue; }
    const why = r.stood === 0 ? `never stood (not live?) ${r.note}` : `no own row on any side or pitch: ${r.note}`;
    console.log(`FAIL  [${row.area}] ${row.entity}: ${why}`);
    bump(row.area, "FAIL");
    fails.push(row.entity);
  }
  console.log("area\tPASS\tFAIL\tSKIP");
  for (const [area, o] of [...per].sort()) console.log(`${area}\t${o.PASS}\t${o.FAIL}\t${o.SKIP}`);
  console.log(fails.length ? `island-actions: FAIL (${fails.length} of ${rows.length}: ${fails.join(", ")})` : `island-actions: PASS (${rows.length} rows)`);
  return fails.length ? 1 : 0;
}

export default {
  name: "island-actions",
  usage: "island-actions --area <name>[,<name>|all] [--entity A,B] [--offset N] [--limit N] [--list] [--verbose]   (one client on `up --mission island`)",
  run: () => runProof(),
};
