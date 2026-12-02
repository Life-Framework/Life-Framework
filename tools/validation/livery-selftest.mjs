// tools/validation/livery-selftest.mjs
// inputs: tools/livery/**, tools/commands/livery.mjs, addons/LF_Everon1989/Prefabs/Vehicles/Liveries/**, addons/LF_Everon1989/Assets/Liveries/**, addons/LF_Everon1989/Configs/Signs/**
//
// Proves the `tools\cli livery build` generator (tools/livery/generate.mjs) offline: each fixture row in
// tools/livery/fixtures/rows.json, built against the vanilla prefab texts in tools/livery/fixtures/vanilla/,
// writes exactly the files in tools/livery/fixtures/expected/<row id>/ (variant prefab, body material,
// door parts with their door plates, plate sign row), the pack strings in expected/<row id>/strings.st and the
// credit row in expected/<row id>/credit.md. A row without a credit fails, and so do mask lettering (it
// scrambles across UV islands; words go on door plates), a plate text that is not capitals and a GUID shared
// by two rows. Each front door carries one plate and the rear doors none. The real table
// (tools/livery/table.mjs) must build against the same fixtures with unique GUIDs. Fixed-panel plates
// (`panels`) are named children of the variant prefab, and every generated file in the pack must equal what
// the build writes, so a hand edit the next build would drop fails here (#4559).
// red-proof: before tools/livery/generate.mjs existed this printed
// "FAIL cannot load tools/livery/generate.mjs: ERR_MODULE_NOT_FOUND" (2026-11-23).
// red-proof: with the credit check in planLivery turned off this printed
// "FAIL  a row without a credit: wrong error \"Cannot read properties of undefined (reading 'source')\"" (2026-11-23).
// red-proof: before rows/ and vehicles/ existed this printed
// "FAIL  table.mjs must export loadLiveries(dir) and generate.mjs loadVehicles(dir)" (2026-11-23).
// red-proof: with the door plate child turned off this printed
// "FAIL  addons/LF_Everon1989/Prefabs/Vehicles/Liveries/UAZ469_FixtureBlue_door_L01.et: 0 plates, want 1" (2026-11-23).
//
// red-proof: before panels took a tilt this printed
// "FAIL  a panel tilted past 45 degrees: no error" and "panel FixtureLetters_L does not carry its tilt" (2026-11-23).
// red-proof: with the rows' panels removed and the hand-added plates on disk this printed
// "FAIL  addons/LF_Everon1989/Prefabs/Vehicles/Liveries/LF_S105_Police.et: hand edit the next livery build would drop" (2026-11-23).
// red-proof: before the generator took `actions` this printed
// "FAIL  the S105 police row does not add LF_RunPlateAction" and the fixture action row was not written (2026-11-23).
//
// `node tools/validation/livery-selftest.mjs --update` rewrites expected/ from the generator (review the diff).

import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { scratchDir } from "../lib/scratch.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const FIX = join(ROOT, "tools", "livery", "fixtures");
const UPDATE = process.argv.includes("--update");
let failed = 0;
const fail = (m) => { console.log(`FAIL  ${m}`); failed++; };

let gen, table;
try {
  gen = await import(pathToFileURL(join(ROOT, "tools", "livery", "generate.mjs")).href);
  table = await import(pathToFileURL(join(ROOT, "tools", "livery", "table.mjs")).href);
} catch (e) {
  console.log(`FAIL cannot load tools/livery/generate.mjs: ${e.code || e.message}`);
  process.exit(1);
}

const vanilla = (rel) => {
  const p = join(FIX, "vanilla", rel);
  if (!existsSync(p)) throw new Error(`fixture has no vanilla file ${rel}`);
  return readFileSync(p, "utf8");
};
const throws = (fn, re, what) => {
  try { fn(); fail(`${what}: no error`); } catch (e) { if (!re.test(e.message)) fail(`${what}: wrong error "${e.message}"`); }
};

const rows = JSON.parse(readFileSync(join(FIX, "rows.json"), "utf8"));
for (const row of rows.good) {
  const plan = gen.planLivery(row, vanilla);
  const dir = join(FIX, "expected", row.id);
  const got = new Map(plan.files.map((f) => [f.rel.replace(/\//g, "__"), f.text]));
  for (const f of plan.files) got.set(f.rel.replace(/\//g, "__") + ".meta", gen.metaText(f));
  got.set("credit.md", plan.credit + "\n");
  if (plan.mask) {
    got.set("mask-meta.txt", plan.mask.meta);
    got.set("mask-spec.json", JSON.stringify(plan.mask.spec) + "\n");
  }
  if (UPDATE) {
    mkdirSync(dir, { recursive: true });
    for (const [n, t] of got) writeFileSync(join(dir, n), t);
    console.log(`updated ${row.id}: ${got.size} files`);
    continue;
  }
  if (!existsSync(dir)) { fail(`${row.id}: no expected/${row.id}/ (run with --update)`); continue; }
  const want = new Set(readdirSync(dir));
  for (const [n, t] of got) {
    if (!want.has(n)) { fail(`${row.id}: unexpected file ${n}`); continue; }
    want.delete(n);
    const w = readFileSync(join(dir, n), "utf8");
    if (w !== t) {
      const a = w.split("\n"), b = t.split("\n");
      const i = a.findIndex((l, k) => l !== b[k]);
      fail(`${row.id}: ${n} differs at line ${i + 1}: want "${a[i]}" got "${b[i]}"`);
    }
  }
  for (const n of want) fail(`${row.id}: expected ${n} was not written`);
}

// A material reference in the variant prefab must name the material file this row writes.
for (const row of rows.good) {
  const plan = gen.planLivery(row, vanilla);
  const emat = plan.files.find((f) => f.rel.endsWith(".emat"));
  const veh = plan.files.find((f) => f.role === "vehicle");
  if (!emat || !veh) { fail(`${row.id}: no material or no vehicle prefab`); continue; }
  if (!veh.text.includes(`"{${emat.guid}}${emat.rel.replace(/^addons\/LF_Everon1989\//, "")}"`)) fail(`${row.id}: the vehicle prefab does not reference its own material`);
}

throws(() => gen.planLivery(rows.noCredit, vanilla), /credit/i, "a row without a credit");
throws(() => gen.planLivery(rows.maskLettering, vanilla), /mask lettering is gone/i, "a row with mask lettering");
throws(() => gen.planLivery(rows.badPlateText, vanilla), /plate.text must be/i, "a plate text that is not capitals");

// One plate per front door, none on the rear doors, and every plate names the row's sign id.
{
  const plan = gen.planLivery(rows.good[0], vanilla);
  const signs = plan.files.find((f) => f.role === "signs");
  const id = signs && /m_sId "([^"]+)"/.exec(signs.text)?.[1];
  if (!id) fail("the plate row wrote no sign row");
  for (const f of plan.files.filter((x) => x.role === "door")) {
    const n = (f.text.match(/LF_SignComponent/g) || []).length;
    const front = /_door_(L01|R01).et$/.test(f.rel);
    if (n !== (front ? 1 : 0)) fail(`${f.rel}: ${n} plates, want ${front ? 1 : 0}`);
    if (front && !f.text.includes(`m_sSignId "${id}"`)) fail(`${f.rel}: the plate does not name sign ${id}`);
  }
  if (!plan.strings.some((s) => signs?.text.includes(`"#${s.id}"`) && s.text === "POLICE")) fail("the sign row does not use the plate's string");
}
throws(() => gen.checkUnique([rows.good[0], { ...rows.good[0] }].map((r) => gen.planLivery(r, vanilla))), /GUID .* twice/i, "two rows with one id");

// Rows and vehicles are one file each (#4467): every tools/livery/rows/*.mjs and vehicles/*.mjs is read, with
// no central list. A scratch folder holds a rows file and a vehicle file nothing else names.
{
  const dir = scratchDir("lf-livery-");
  const rowsDir = join(dir, "rows"), vehDir = join(dir, "vehicles");
  mkdirSync(rowsDir); mkdirSync(vehDir);
  writeFileSync(join(rowsDir, "extra.mjs"), `export default [{ id: "Extra", vehicle: "Truck", base: "{0123456789ABCDEF}Prefabs/x.et", colors: { 1: [1, 1, 1] } }];\n`);
  writeFileSync(join(rowsDir, "notes.txt"), "not a rows file\n");
  writeFileSync(join(vehDir, "Truck.mjs"), `export default { baseEmat: "e", mesh: "A", assign: "B", source: "S", doors: null };\n`);
  if (typeof table.loadLiveries !== "function" || typeof gen.loadVehicles !== "function") {
    fail("table.mjs must export loadLiveries(dir) and generate.mjs loadVehicles(dir)");
  } else {
    const got = await table.loadLiveries(rowsDir);
    if (got.length !== 1 || got[0].id !== "Extra") fail(`a rows file outside table.mjs was not read: ${JSON.stringify(got)}`);
    const veh = await gen.loadVehicles(vehDir);
    if (Object.keys(veh).join() !== "Truck") fail(`a vehicle file outside generate.mjs was not read: ${Object.keys(veh).join()}`);
    writeFileSync(join(rowsDir, "bad.mjs"), "export const nope = 1;\n");
    let bad = false;
    try { await table.loadLiveries(rowsDir); } catch (e) { bad = /bad\.mjs/.test(e.message); }
    if (!bad) fail("a rows file with no default array did not name itself in the error");
  }
  const ls = (d) => (existsSync(join(ROOT, "tools", "livery", d)) ? readdirSync(join(ROOT, "tools", "livery", d)) : []);
  const shipped = ls("rows").filter((n) => n.endsWith(".mjs"));
  if (!shipped.includes("police.mjs")) fail("tools/livery/rows/police.mjs is missing");
  // Each card adds its own vehicle and rows file (#4467), so these are lower bounds, not an exact list.
  const vShipped = ls("vehicles").filter((n) => n.endsWith(".mjs"));
  for (const want of ["S105.mjs", "S1203.mjs", "UAZ469.mjs", "Ural4320.mjs"]) if (!vShipped.includes(want)) fail(`tools/livery/vehicles lacks ${want}`);
  for (const want of ["S105", "S1203", "UAZ469", "Ural4320"]) if (!(want in gen.VEHICLES)) fail(`VEHICLES lacks ${want}`);
  const ids = table.LIVERIES.map((r) => `${r.vehicle}_${r.id}`);
  const police = ids.filter((i) => i.endsWith("_Police")).join();
  if (police !== "UAZ469_Police,S105_Police,S1203_Police") fail(`the three police rows are not in table.LIVERIES in order (${police})`);
  for (const want of ["UAZ469_Rebel", "Ural4320_Rebel"]) if (!ids.includes(want)) fail(`table.LIVERIES lacks ${want}`);
}

// The real table builds against the fixture vanilla files and no GUID repeats.
try {
  gen.checkUnique(table.LIVERIES.map((r) => gen.planLivery(r, vanilla)));
} catch (e) { fail(`table.mjs: ${e.message}`); }

// Fixed-panel plates (#4559): children of the variant prefab, named, each naming the panels' sign.
{
  const plan = gen.planLivery(rows.good[1], vanilla);
  const veh = plan.files.find((f) => f.role === "vehicle");
  const names = rows.good[1].panels?.at.map((a) => a.name) || [];
  if (names.length !== 2) fail("fixture row FixtureWhite has no two panels");
  for (const n of names) if (!veh.text.includes(`GenericEntity ${n} {`)) fail(`${veh.rel}: no panel plate ${n}`);
  const n = (veh.text.match(/m_sSignId "livery_fixture"/g) || []).length;
  if (n !== names.length) fail(`${veh.rel}: ${n} panel plates name sign livery_fixture, want ${names.length}`);
  const bad = (panels) => ({ ...rows.good[1], panels: { ...rows.good[1].panels, ...panels } });
  throws(() => gen.planLivery(bad({ sign: undefined }), vanilla), /panels\.sign is required/, "panels with no sign and no door plate");
  throws(() => gen.planLivery(bad({ at: [] }), vanilla), /at least one panel/, "panels with no positions");
  throws(() => gen.planLivery(bad({ at: [{ name: "A", coords: [0, 1], yaw: 0, scale: 1 }] }), vanilla), /coords must be/, "a panel with two coords");
  throws(() => gen.planLivery(bad({ at: [{ name: "A", coords: [0, 1, 2], yaw: 0, scale: 1 }, { name: "A", coords: [0, 1, 2], yaw: 0, scale: 1 }] }), vanilla), /unique entity name/, "two panels with one name");
  // A panel's tilt leans the plate onto a side that slopes in at the top (the S105 rear quarter, -18).
  if (!/GenericEntity FixtureLetters_L \{[\s\S]*?angles -10 -90 0\n/.test(veh.text)) fail(`${veh.rel}: panel FixtureLetters_L does not carry its tilt (want "angles -10 -90 0")`);
  if (!/GenericEntity FixtureLetters_R \{[\s\S]*?angles 0 90 0\n/.test(veh.text)) fail(`${veh.rel}: panel FixtureLetters_R without tilt is not upright`);
  throws(() => gen.planLivery(bad({ at: [{ name: "A", coords: [0, 1, 2], yaw: 0, scale: 1, tilt: 60 }] }), vanilla), /tilt must be/, "a panel tilted past 45 degrees");
}

// User actions on a variant (#4425): `actions` appends rows to the base's ActionsManagerComponent, in the build's output.
{
  const act = { manager: "C97BE5489221AE18", rows: [{ cls: "LF_FixtureAction", name: "#LF-Fixture_Action", contexts: ["door_l01", "door_l01_int"], priority: 11 }] };
  const veh = gen.planLivery({ ...rows.good[1], actions: act }, vanilla).files.find((f) => f.role === "vehicle");
  if (!/ActionsManagerComponent "\{C97BE5489221AE18\}" \{\n   additionalActions \+ \{\n    LF_FixtureAction "\{[0-9A-F]{16}\}" \{\n     ParentContextList \{\n      "door_l01"\n      "door_l01_int"\n     \}\n     UIInfo UIInfo "\{[0-9A-F]{16}\}" \{\n      Name "#LF-Fixture_Action"\n     \}\n     "Sort Priority" 11\n/.test(veh.text)) fail(`${veh.rel}: the action row is not written under the base's ActionsManagerComponent:\n${veh.text}`);
  if (gen.planLivery(rows.good[1], vanilla).files.find((f) => f.role === "vehicle").text.includes("ActionsManagerComponent")) fail("a row without `actions` wrote an ActionsManagerComponent");
  const bad = (a) => ({ ...rows.good[1], actions: { ...act, ...a } });
  throws(() => gen.planLivery(bad({ manager: "nope" }), vanilla), /actions\.manager must be/, "actions with no manager GUID");
  throws(() => gen.planLivery(bad({ rows: [] }), vanilla), /at least one action/, "actions with no rows");
  throws(() => gen.planLivery(bad({ rows: [{ ...act.rows[0], name: "Run plate" }] }), vanilla), /#Key name/, "an action named in plain words");
  // The real table: every police rank car offers Run plate exactly once, from its core base prefab (#4606), in the
  // `door_l01_int` context, the driver door's inside handle, which is offered from the seat. No vehicle context is named
  // `default`, so the row once listed there was offered nowhere (#6409). A build-appended row would be a second.
  for (const v of ["S105", "S1203"]) {
    const row = table.LIVERIES.find((r) => r.vehicle === v && r.id === "Police");
    if (row?.actions?.rows.some((r) => r.cls === "LF_RunPlateAction")) fail(`the ${v} police row appends LF_RunPlateAction; its base already carries it`);
  }
  for (const rel of ["UAZ469/LF_UAZ469_Police.et", "S105/LF_S105_PoliceBase.et", "S1203/LF_S1203_PoliceBase.et"]) {
    const f = join(ROOT, "addons/LifeFramework/Prefabs/Vehicles/Wheeled", rel);
    if (!existsSync(f)) continue;
    const m = readFileSync(f, "utf8").match(/LF_RunPlateAction "\{[0-9A-F]{16}\}" \{\n\s*ParentContextList \{\n\s*"door_l01_int"\n\s*\}/g) || [];
    if (m.length !== 1) fail(`${rel}: expected one LF_RunPlateAction row in the door_l01_int context, found ${m.length}`);
  }
}

// Every generated file in the pack is exactly what the build writes (#4559): a hand edit to a generated
// prefab (a plate child added by hand, a moved coordinate) is dropped by the next `livery build`, so it
// fails here; put it in the row (`panels`) instead. The UAZ469 door GUIDs come from the fixture vanilla
// files, which match the game's.
for (const r of table.LIVERIES) {
  let plan;
  try { plan = gen.planLivery(r, vanilla); } catch { continue; } // reported by the table check below
  for (const f of plan.files) {
    for (const [rel, text] of [[f.rel, f.text], [f.rel + ".meta", gen.metaText(f)]]) {
      const abs = join(ROOT, rel);
      if (!existsSync(abs)) continue; // not built yet: `livery list` shows it
      const have = readFileSync(abs, "utf8").replace(/\r\n/g, "\n");
      if (have === text) continue;
      const a = have.split("\n"), b = text.split("\n");
      const i = a.findIndex((l, k) => l !== b[k]);
      fail(`${rel}: hand edit the next livery build would drop (line ${i + 1}: has "${a[i]}", build writes "${b[i]}"); move it into the row in tools/livery/rows/ and run tools\\cli livery build ${plan.id}`);
    }
  }
}

// The credit rows go under "## Liveries" in docs/credits.md, once.
const cmd = await import(pathToFileURL(join(ROOT, "tools", "commands", "livery.mjs")).href);
const credits = rows.good.map((r) => gen.planLivery(r, vanilla).credit);
const once = cmd.addCreditRows("# Credits\n\n## Fonts\n\n| a |\n", credits.slice(0, 1));
const twice = cmd.addCreditRows(once, credits);
if (!/## Liveries\n[\s\S]*FixtureBlue/.test(once)) fail("addCreditRows did not open a Liveries section with the row");
if (twice.split("FixtureBlue").length !== 2 || !twice.includes("FixtureWhite")) fail(`addCreditRows repeated or dropped a row:\n${twice}`);
if (cmd.addCreditRows(twice, credits) !== twice) fail("addCreditRows changed a file that already has every row");
const mid = cmd.addCreditRows(cmd.addCreditRows("# C\n\n## Liveries\n\n| x |\n\n## Music\n\n| m |\n", credits.slice(0, 1)), credits);
if (!/## Liveries\n\n\| x \|\n.*FixtureBlue.*\n.*FixtureWhite.*\n\n## Music/.test(mid)) fail(`addCreditRows did not append inside a Liveries section that is not last:\n${mid}`);

// The plate strings go into the pack table once, inside its item list.
const items = gen.planLivery(rows.good[0], vanilla).strings;
const st = "StringTableSource {\n Items {\n    CustomStringTableItem \"{0000000000000001}\" {\n     Id \"A\"\n    }\n }\n}\n";
const st1 = cmd.addStrings(st, items, gen.stringItem);
if (!/Id "A"\n    }\n    CustomStringTableItem "\{[0-9A-F]{16}\}" \{\n     Id "LF-Sign_Livery_UAZ469_FixtureBlue_Title"\n     Target_en_us "POLICE"[\s\S]*\n }\n}\n$/.test(st1)) fail(`addStrings did not add the plate string inside Items:\n${st1}`);
if (cmd.addStrings(st1, items, gen.stringItem) !== st1) fail("addStrings added a string the table already has");

if (failed) { console.log(`livery-selftest: ${failed} failure(s)`); process.exit(1); }
console.log(`livery-selftest: OK (${rows.good.length} fixture rows, ${table.LIVERIES.length} table rows)`);
