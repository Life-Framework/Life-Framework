import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { arrive, clientBox, parseState, sessionDir, sessionPaths } from "../session.mjs";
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
//   node agent-box/session.mjs island-actions --area <name>[,<name>] [--entity A,B] [--as prisoner|police] [--offset N] [--limit N] [--list] [--verbose]
//   --as <state> (#6286 follow-up): the rows a state gates (a STATE entry with a third field) are aimed at in that state, and only
//   those rows run. `prisoner` books client 1 a short sentence in the town jail cell (`prisonbreak jail`, renewed before each
//   row); `police` signs up at the station desk and clocks in (the island-cop-proof steps). The prison visit phone offers one
//   call row per other player online: start the session with `--clients 2` for it.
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

// A cross-cutting selection (#6288): every board, payphone and the labour counter a player reads or presses: the town map
// boards, the job, mine, outpost, depot, price and supply boards, the roadside and town payphones and the labour office.
// `--area boards`. The police boards and the jail and prison phones stay with `police` (state rows).
export const BOARDS_PLACES = /^(saint-philippe_(labour|board|payphones)|saint-philippe-(districts|dock)_payphones|[a-z0-9-]+_board)$/;
export const BOARDS_ENTITY = /(town_map|_board$|payphone|labour_(counter|sign))/i;
export const BOARDS_NOT = /(_lamp|_flood|_glow|_fill|_bench|_chair|police|jail|prison)/i;
export function isBoards(r) { return (BOARDS_PLACES.test(r.place) || BOARDS_ENTITY.test(r.entity)) && !BOARDS_NOT.test(r.entity) && !BOARDS_NOT.test(r.place); }

// A cross-cutting selection (#6291): the market square, the courier depot and its drops, the postal points and every taxi
// rank (Saint-Philippe and the four villages). `--area deliveries`; the bus stops, payphones and garage stay in `transport`.
export const DELIVERY_PLACES = /^(saint-philippe_(market|parcel|parcel-drops|postal-drops|taxi)|(chotain|levie|meaux|montignac)_taxi)$/;

// A cross-cutting selection (#6290): the crime and outlaw rows. The fence yard and chop shop, both outposts, the hideouts (still
// barn, bunker, farm compound barn, hilltop mast), the six turf poles, the reserve depot, the organisation registry and every
// robbery row (fuel and crew tills, shop crew safes, bank vault, cash van). `--area outlaw`; lamps, benches and floodlights
// are left to their own area sweep (OUTLAW_NOT).
export const OUTLAW_PLACES = /^(saint-philippe_(fence|org)|chopyard_yard|outpost-(north|south)_.*|bunker_1|farmcompound_compound|hilltopmast_a|stillbarn_1|[a-z-]+_turf|reserve-depot_.*|roadfuel_fuel)$/;
export const OUTLAW_ENTITY = /(crew_till|crew_safe|fuel_till$|lf_bank_vault$|cashvan_(Van|Box)$)/;
export const OUTLAW_NOT = /(_lamp|_flood|_lantern|turf_bench$|garage_bench$|^Fit_laruns_turf_bench$)/;
export function isOutlaw(r) { return !OUTLAW_NOT.test(r.entity) && (OUTLAW_PLACES.test(r.place) || OUTLAW_ENTITY.test(r.entity)); }

// The states `--as` can put the proof character in (a STATE row names the one it needs).
export const AS_MODES = ["prisoner", "inmate", "police", "medic"];
// A cross-cutting selection (#6287): the clinic (medic duty desk, till, cabinet, beds, motor pool board, dispatch board, doctor,
// shortage notice). `--area medic`; `--as medic` clocks in at the duty desk (no ID card needed) for the beds and the fleet board.
export const MEDIC_PLACES = /^saint-philippe_clinic$/;
export const MEDIC_DESK = "Fit_saint_philippe_clinic_lf_medic_duty_desk";
// A workplace desk's duty clock is a child entity of its prefab, so `resolveChain` sees no context on the layer entity and
// `discover` would drop the row; these desks are rows anyway (`ctxs` lists the child's context).
// The town map boards (#6288, #6227) are the same: no mesh on the root, the 12 card contexts sit on the cork child.
export const CHILD_CONTEXT = /^(Fit_saint_philippe_clinic_lf_medic_duty_desk|Fit_[a-z0-9_]+_board_sign_town_map)$/;
// A sentence short enough to stay in the town jail cell (LF_CustodyRules.CELL_MAX_SECONDS is 600) and long enough for a row.
export const PRISONER_SECONDS = 540;
// The Correctional Center tier starts above 10 minutes (LF_CustodyRules.CELL_MAX_SECONDS).
export const INMATE_SECONDS = 1200;
export const POLICE_DESK = "Fit_saint_philippe_police_police_kit_duty_desk";

export function areaOf(place) {
  for (const [name, re] of AREAS) if (re.test(place)) return name;
  return "outlying";
}

// A row offered only in a state: a cuffed suspect, a job, a sentence, an owned car. `aim none` there means "no state", not a hidden row.
const STATE = [
  // The motor-pool board's four Take rows show only to an on-duty officer (LF_PoliceCarPoolDrawAction.CanBeShownScript, #6343).
  [/police_cars_board/i, "needs on-duty police", "police"],
  // The booking desk's "Book suspect" row shows to an on-duty officer alone (LF_BookingDeskBookAction); the two answer rows
  // appear on the suspect's client after a signed sheet (booking-desk-proof aims at them).
  [/booking/i, "needs on-duty police", "police"],
  [/labour/i, "needs a job state"],
  // The Correctional Center gate and cell block (Fit_prison_gate_*, Fit_prison_cells_*) are public fronts: the clerk, warden,
  // doors and getaway markers, and the plain cell doors and inmates, are aimed at like any row (#6235, #6236); the other prison
  // slots (work, visit, bay) hold prisoner-only rows.
  // The town jail's two cell doors, its outer door and wing doors (vanilla SCR_DoorUserAction) and the bail phone
  // (LF_JailBailAction.CanBeShownScript is the Police switch alone) are public rows, aimed at like any other: a jailed body is
  // held in the cell, which is no place to walk to a door that belongs to the street side (#6286 follow-up).
  // The two outer wings are leaves of one door pair: their contexts sit 0.28 m apart, so the pick on either goes to the same
  // leaf (`aim` names outer_wing_2); the pair is offered, and outer_wing_2 passes on its own.
  [/jail_outer_wing$/, "door leaf 0.28 m from outer_wing_2: the pick goes to that leaf (outer_wing_2 PASS)"],
  [/^(?!Fit_prison_(gate|cells)_)(?!Fit_saint_philippe_jail_jail_(cell_door|outer_door|outer_wing(_2)?|bail_phone)$).*(jail_|prison|cell)/i, "needs a prisoner state", "prisoner"],
  [/shipment|raid|cashvan|supply_?drop/i, "needs a running event or job"],
  // The clinic (#6320): the bed's delivery row and the fleet board's draw rows need an on-duty medic (LF_BedDelivery.CanOffer,
  // LF_MedicFleetPool.CanBeShownScript); the shortage notice hangs, and reads, only while the clinic is short (LF_ShortageNotice.Hangs).
  [/hospital_bed|medic_fleet_board/i, "needs medic duty", "medic"],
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
  [/police_kit_armory$|case_board/i, "needs on-duty police", "police"],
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
  // Opening-hours plates (#4834, #6083, gate #7048): a printed face flush on the entrance wall, read by sight. Its LF_Sign context
  // carries no action (aimed from 0.8 m at every side and pitch: "aim none"; the b06 one only picks the payphone beside it).
  [/saint_philippe_hours_plates_drop_b\d+$/, "sign only: an opening-hours plate read by sight, no action row"],
];

// The gated action class a `--as` run must see offered on the row (a case board also hosts a read-sign row every civilian sees,
// so "some row of the entity" would pass a board the officer cannot pin to). Only used when the state is lifted.
export const MUST_OFFER = [
  [/police_cars_board$/, "LF_PoliceCarPoolDrawAction"],
  [/clinic_lf_hospital_bed(_\d+)?$/, "LF_BedDeliveryAction"],
  [/clinic_medic_fleet_board$/, "LF_MedicCarPoolDrawAction"],
  [/police_kit_armory$/, "LF_ArmoryDrawAction|LF_RankPromoteAction"],
  [/case_board$/, "LF_CaseBoardPinAction|LF_CaseBoardUnpinAction"],
  [/police_kit_booking_desk$/, "LF_BookingDeskBookAction"],
  [/jail_(laundry_tub|kitchen_sink|yard_broom)$/, "LF_JailWorkAction"],
  [/jail_cell_phone$/, "LF_JailCallCrewAction"],
  [/jail_bail_phone$/, "LF_JailBailAction"],
  [/visit_phone$/, "LF_PrisonPhoneAction"],
  [/prison_work_(laundry|kitchen|workshop)_station$/, "LF_PrisonWorkAction"],
  [/prison_work_hatch$/, "LF_CommissaryHatchAction"],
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
      let chain = resolveChain(root, span.text);
      if (!chain.found && CHILD_CONTEXT.test(m[1])) chain = { ...chain, found: true };
      if (!chain.found) continue;
      const prefab = span.text.split(/\r?\n/, 1)[0].match(/\}([^"}]+\.et)"/);
      const prefabName = prefab ? prefab[1].split("/").pop() : "";
      const skip = STATE.find(([re]) => re.test(m[1])) ?? PREFAB_SKIP.find(([re]) => re.test(prefabName));
      // A prisoner at the Correctional Center visit phone calls a friend: the row has one per other player online.
      const friend = /^Fit_prison_visit_visit_phone$/.test(m[1]);
      // A character hosts its own talk row and `aim` names it by prefab (`LF_Npc_Clerk_1.et`), not by the layer name.
      const person = /(^|\/)Characters\/|(^|\/)Basebody_/i.test(String(chain.mesh ?? "")) || /\/(Npc|Characters)\//.test(prefab ? prefab[1] : "");
      rows.push({ place, area: areaOf(place), entity: m[1], mesh: chain.mesh, person, prefab: prefab ? prefab[1].split("/").pop() : null, skip: skip ? skip[1] : null, needs: skip && skip[2] === "prisoner" && /^Fit_prison_/.test(m[1]) ? "inmate" : skip ? skip[2] ?? null : null, friend, must: (MUST_OFFER.find(([re]) => re.test(m[1])) ?? [])[1] ?? null });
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
  const as = flag("--as", "");
  if (as && !AS_MODES.includes(as)) { console.log(`island-actions: --as takes ${AS_MODES.join(" or ")}, not "${as}"`); return 1; }
  const all = discover();
  let rows;
  if (named.length) rows = named.map((e) => all.find((r) => r.entity === e) ?? { place: "?", area: "named", entity: e, mesh: null, person: false, prefab: null, skip: null });
  else if (areas.length) rows = areas.includes("all") ? all : all.filter((r) => areas.includes(r.area) || (areas.includes("vehicles") && VEHICLE_PLACES.test(r.place)) || (areas.includes("gathering") && GATHERING_PLACES.test(r.place) && !GATHERING_NOT.test(r.entity)) || (areas.includes("processing") && isProcessing(r)) || (areas.includes("civic") && CIVIC_PLACES.test(r.place) && !CIVIC_NOT.test(r.entity)) || (areas.includes("police") && POLICE_PLACES.test(r.place)) || (areas.includes("medic") && MEDIC_PLACES.test(r.place)) || (areas.includes("boards") && isBoards(r)) || (areas.includes("outlaw") && isOutlaw(r)) || (areas.includes("npcs") && r.person && !/_lf_mannequin_/i.test(r.entity)) || (areas.includes("deliveries") && DELIVERY_PLACES.test(r.place)));
  else {
    console.log(`island-actions: name an area (${[...AREAS.map((a) => a[0]), "outlying", "vehicles", "gathering", "processing", "civic", "police", "medic", "boards", "outlaw", "npcs", "deliveries", "all"].join(", ")}) or --entity <name>; --list shows the rows`);
    return 1;
  }
  if (as && !named.length) rows = rows.filter((r) => r.needs === as);
  const offset = Number(flag("--offset", "0"));
  if (offset > 0) rows = rows.slice(offset);
  if (limit > 0) rows = rows.slice(0, limit);
  if (process.argv.includes("--list")) {
    for (const r of rows) console.log(`${r.area}\t${r.place}\t${r.entity}${r.skip ? `\t(SKIP: ${r.skip}${r.needs ? `; --as ${r.needs}` : ""})` : ""}`);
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
  // Any client (the officer who signs a transfer is client 2).
  const onN = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    if (verbose) console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 200)}`);
    return r;
  };
  // Level first (a sign, an ATM, a till on a wall), then down (a desk top or counter, #4871), then up (a sign above eye height).
  const PITCHES = [0, -45, -25, 20, 40];
  const probe = (row, strict) => {
    const prefabRe = row.prefab ? row.prefab.replace(/\./g, "\\.") : row.entity;
    // A resident's own rows are Talk, Quest and Roles (npc-talk-reach-proof); the host is named by prefab, not layer name.
    // A mannequin wears a Basebody mesh and a character may host its own row (Pascal's prison-break contact), so a person
    // also passes on any action hosted by its entity or prefab.
    // A workplace desk's row is hosted by its child entity `DutyClock` (CHILD_CONTEXT), which `aim` names instead of the desk.
    const hostRe = CHILD_CONTEXT.test(row.entity) ? `${row.entity}\\b|DutyClock\\b|${prefabRe}` : `${row.entity}\\b|${prefabRe}`;
    const hosted = new RegExp(`(selected|offered)=[^ ]*@(${hostRe})`);
    // In a state run the row must offer its gated action, not just any action its entity hosts.
    const gated = strict && row.must ? new RegExp(`(selected|offered)=[^ ]*(${row.must})[^,@ ]*@(${row.entity}\\b|${prefabRe})`) : null;
    const own = gated ? gated : row.person ? { test: (aim) => /(selected|offered)=LF_(DialogueTalk|Quest|Roles)Action/.test(aim) || hosted.test(aim) } : hosted;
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

  // `--area npcs` (#6289): a person passes only when the crosshair selects a Talk, Quest or Trade row from where a player stands
  // (1 m on each of four sides, the way npc-talk-reach-proof stands), never on the Witness or a limb context the reach sweep
  // lands on (#6620: a clerk behind glass offered only Witness). A counter or station worker needs one side (the customer
  // side); everyone else three of four.
  const npcsMode = areas.includes("npcs") || process.argv.includes("--talk");
  // Any person row on a Talk, Quest, Trade or Check context: DialogueTalk, Quest, Roles, Pascal's prison-break contact, the
  // truck examiner's check. A till (`default` context) or a Witness/limb context is not one.
  const TALK_ROW = /selected=LF_\w+Action\S* context=(RoleTalk|Talk|Quest|Trade|Check)\b/;
  const COUNTER_WORKER = /(clerk|teller|shopkeeper|dealer|mechanic|instructor|fishmonger|examiner|vendor|warden|chandler|foreman|quartermaster|buyer|marcel|bar_pascal)/i;
  const talkProbe = (row) => {
    const sides = [];
    const seen = [];
    let stood = 0;
    for (const side of ["e1", "w1", "n1", "s1"]) {
      const s = on({ verb: "stand", entityName: row.entity, side }, 25000);
      if (s.status !== "ok") { seen.push(`${side}: stand ${String(s.detail).slice(0, 50)}`); if (/entity_not_found/.test(String(s.detail))) break; continue; }
      stood++;
      wait(stood === 1 ? 2500 : 1500); // the first stand after a long walk is still streaming the person in
      let aim = String(on({ verb: "aim", words: [] }, 10000).detail);
      if (!TALK_ROW.test(aim)) { wait(1000); aim = String(on({ verb: "aim", words: [] }, 10000).detail); }
      if (TALK_ROW.test(aim)) { sides.push(side[0]); seen.push(`${side} ${(aim.match(/context=(\w+)/) ?? [])[1]}`); }
      else seen.push(`${side}: ${aim.replace(/^aim /, "").replace(/ (menu|caninteract)=.*$/, "").slice(0, 90)}`);
    }
    const need = COUNTER_WORKER.test(row.entity) ? 1 : 3;
    // A seated worker or a till that wins the pick (the Talk sphere sits at the chest, off the entity's origin): look at the
    // Talk context itself from a spot `reach` finds within 2.6 m with a line of sight, which is where a player faces the person.
    if (sides.length < need && stood > 0) {
      const listed = on({ verb: "ctxs", words: [row.entity] }, 15000);
      const talk = parseContexts(String(listed.detail)).find((c) => /^(RoleTalk|Talk|Quest|Trade)$/.test(c.name));
      if (talk) {
        for (let n = 0; n < SPOTS_PER_CONTEXT; n++) {
          const r = on({ verb: "reach", words: [...talk.at.map((v) => v.toFixed(2)), row.entity, String(n)] }, 25000);
          if (r.status !== "ok") { seen.push(`reach ${n}: ${String(r.detail).slice(0, 60)}`); break; }
          const at = (String(r.detail).match(/at=([-\d.,]+)/) ?? [])[1] ?? "?";
          wait(1500);
          on({ verb: "lookat", words: talk.at.map((v) => v.toFixed(2)) }, 8000);
          wait(500);
          const aim = String(on({ verb: "aim", words: [] }, 10000).detail);
          if (TALK_ROW.test(aim)) return { ok: true, note: `${sides.length} of 4 sides at 1 m [${sides.join(" ")}]; Talk offered facing the ${talk.name} point from ${at}`, detail: seen.join(" | "), stood };
          seen.push(`reach ${n} ${at}: ${aim.replace(/^aim /, "").replace(/ (menu|caninteract)=.*$/, "").slice(0, 80)}`);
        }
      } else seen.push("no Talk context");
    }
    return { ok: stood > 0 && sides.length >= need, note: `${sides.length} of 4 sides offer Talk at 1 m [${sides.join(" ")}] (needs ${need})`, detail: seen.join(" | "), stood };
  };

  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(3000);
  on({ verb: "click", widget: "WelcomeGuideDismissButton" });
  wait(1500);
  // Client 2, when the session has one, is the friend the prison visit phone calls (one row per other player online).
  let sessionClients = 1;
  try { sessionClients = (JSON.parse(readFileSync(sessionPaths(dir).state, "utf8")).clients ?? []).length || 1; } catch {}
  const hasFriend = sessionClients > 1;
  const state = () => {
    const r = on({ verb: "state" }, 10000);
    return r.status === "ok" ? parseState(r.detail) : {};
  };
  // Puts client 1 in the `--as` state and says so: signed up and on duty at the station desk (the desk shows Apply to an
  // account off the roster and Clock in to one on it), or serving a short sentence (`prisonbreak jail`, no arrest). A sentence
  // a row has run down is ended (`prisonbreak reset`) and booked again.
  // Client n signs up at the station desk (the alpha approves on submit) and clocks in; true when on duty.
  let configured = false;
  let officerReady = false;
  let inmateAt = false;
  const signUpAndClockIn = (n) => {
    const st = () => parseState(onN(n, { verb: "state" }, 10000).detail);
    if (st().duty === "1") return true;
    if (!configured) {
      // The flagship owner config, with no grace minutes, as island-cop-proof and prison-term write it.
      const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
      const c = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
      c.grace = { minutes: 0 };
      mkdirSync(dirname(ownerFile), { recursive: true });
      writeFileSync(ownerFile, JSON.stringify(c, null, 2));
      onN(1, { verb: "configreload" }, 10000);
      wait(3500);
      configured = true;
    }
    onN(n, { verb: "stand", entityName: POLICE_DESK }, 25000);
    wait(2500);
    if (/LF_PoliceApplyAction/.test(String(onN(n, { verb: "look" }, 10000).detail))) {
      onN(n, { verb: "use", className: "LF_PoliceApplyAction", entityName: POLICE_DESK }, 10000);
      wait(1500);
      onN(n, { verb: "type", widget: "PolAppName", text: "Ada_Newcomer" });
      onN(n, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
      onN(n, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
      onN(n, { verb: "click", widget: "PolAppSubmit" });
      wait(3000);
    }
    if (st().duty !== "1") onN(n, { verb: "use", className: "LF_DutyAction", entityName: POLICE_DESK }, 10000);
    wait(3000);
    return st().duty === "1";
  };
  // Puts client 1 in the `--as` state and says so: on duty (police); serving a short sentence in the town jail cell
  // (prisoner, `prisonbreak jail`, no arrest); or an inmate of the Correctional Center (a sentence over 10 minutes books the
  // transfer, client 2 as the officer signs the transfer log and `prisonbreak transfer` takes the run to the gate, as
  // prison-term --transfer harness does: a jailed body walked there by `stand` is pulled back to the cell). A sentence a row
  // has run down is ended (`prisonbreak reset`) and booked again.
  const enter = () => {
    if (as === "police") {
      const ok = signUpAndClockIn(1);
      return { ok, note: `duty=${state().duty}` };
    }
    if (as === "medic") {
      // The clinic's duty desk is open to every registered player (no roster, no ID card): Clock in puts the account on MEDIC duty.
      if (state().duty === "1") return { ok: true, note: `faction=${state().faction} duty=1` };
      on({ verb: "stand", entityName: MEDIC_DESK }, 25000);
      wait(2500);
      on({ verb: "look" }, 10000);
      on({ verb: "use", className: "LF_DutyAction", entityName: MEDIC_DESK }, 10000);
      wait(3000);
      const st = state();
      return { ok: st.duty === "1" && String(st.faction) === "MEDIC", note: `faction=${st.faction} duty=${st.duty}` };
    }
    if (as === "prisoner") {
      if (Number(state().jail || 0) > 90) return { ok: true, note: `serving ${state().jail} s` };
      on({ verb: "prisonbreak", words: ["reset"] }, 10000);
      wait(1500);
      const r = on({ verb: "prisonbreak", words: ["jail", String(PRISONER_SECONDS)] }, 10000);
      wait(2500);
      const st = state();
      return { ok: Number(st.jail || 0) > 0, note: `jail ${r.status} ${String(r.detail).slice(0, 60)}; jail=${st.jail}` };
    }
    if (as === "inmate") {
      if (Number(state().jail || 0) > 90 && inmateAt) return { ok: true, note: `inmate, ${state().jail} s left` };
      if (!hasFriend) return { ok: false, note: "the transfer needs an officer: up --clients 2" };
      if (!officerReady) {
        for (const n of [2]) { arrive((cn, spec, t) => onN(cn, spec, t), n, wait); wait(3000); onN(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000); }
        wait(6000);
        officerReady = signUpAndClockIn(2);
      }
      if (!officerReady) return { ok: false, note: "client 2 could not clock in as the officer" };
      inmateAt = false;
      on({ verb: "prisonbreak", words: ["reset"] }, 10000);
      wait(1500);
      const j = on({ verb: "prisonbreak", words: ["jail", String(INMATE_SECONDS)] }, 10000);
      wait(2500);
      onN(2, { verb: "stand", entityName: POLICE_DESK }, 25000);
      wait(2500);
      onN(2, { verb: "look" }, 10000);
      const open = onN(2, { verb: "use", className: "LF_PrisonTransferLogAction", entityName: POLICE_DESK }, 10000);
      wait(2500);
      onN(2, { verb: "ui", mode: "text" }, 10000);
      const sign = onN(2, { verb: "click", widget: "TransferSign0" }, 10000);
      wait(2500);
      const t = on({ verb: "prisonbreak", words: ["transfer"] }, 15000);
      wait(6000);
      const st = state();
      inmateAt = t.status === "ok";
      return { ok: inmateAt && Number(st.jail || 0) > 0, note: `jail ${j.status}; log ${open.status}/${sign.status}; transfer ${t.status} ${String(t.detail).slice(0, 50)}; jail=${st.jail} pos=${st.pos}` };
    }
    return { ok: true, note: "" };
  };
  const per = new Map();
  const bump = (area, key) => { const o = per.get(area) ?? { PASS: 0, FAIL: 0, SKIP: 0 }; o[key]++; per.set(area, o); };
  const fails = [];
  if (as) {
    const first = enter();
    console.log(`island-actions --as ${as}: ${first.ok ? "in state" : "NOT in state"} (${first.note})`);
    if (!first.ok) { console.log(`island-actions: FAIL (could not enter the ${as} state: ${first.note})`); return 1; }
  }
  for (const row of rows) {
    // A row offered only in this state is pressed in it; any other state skip stays.
    const lifted = !!as && row.needs === as;
    if (lifted && row.friend && !hasFriend) { console.log(`SKIP  [${row.area}] ${row.entity}: its call rows are one per other player online; up --clients 2`); bump(row.area, "SKIP"); continue; }
    if (lifted) {
      const e = enter();
      if (!e.ok) { console.log(`FAIL  [${row.area}] ${row.entity}: not in the ${as} state (${e.note})`); bump(row.area, "FAIL"); fails.push(row.entity); continue; }
    }
    if (row.skip && !lifted) { console.log(`SKIP  [${row.area}] ${row.entity}: ${row.skip}`); bump(row.area, "SKIP"); continue; }
    if (npcsMode && !row.skip) {
      const t = talkProbe(row);
      if (t.ok) { console.log(`PASS  [${row.area}] ${row.entity}: ${t.note}`); bump(row.area, "PASS"); continue; }
      console.log(`FAIL  [${row.area}] ${row.entity}: ${t.stood === 0 ? "never stood (not live?) " : ""}${t.note}: ${t.detail}`);
      bump(row.area, "FAIL");
      fails.push(row.entity);
      continue;
    }
    const r = probe(row, lifted);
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
  usage: "island-actions --area <name>[,<name>|all] [--entity A,B] [--as prisoner|inmate|police|medic] [--offset N] [--limit N] [--list] [--verbose]   (one client on `up --mission island`)",
  run: () => runProof(),
};
