// Red-proof for validate-turf-pole-rows: a fitted pole with no table row is caught, one with a row is not.
// inputs: imports
import { missingRows, poleIdsOf, rowIdsOf } from "./validate-turf-pole-rows.mjs";

const layer = (id) => `GenericEntity Fit_${id}_turf_turf_pole : "{31CA664AB768752A}Prefabs/Props/Turf/LF_TurfPole.et" {\n components {\n  LF_TurfPoleComponent "{CF699FDE8607C8BB}" {\n   m_sPoleId "${id}"\n  }\n }\n coords 1 2 3\n}\n`;
const table = (ids) => `LF_SitesConfig {\n m_aRules {\n${ids.map((id) => `  LF_SiteRuleDef "{0000000000000001}" {\n   m_sOp "add"\n   m_sHideoutId "${id}"\n   m_iRadius 30\n  }\n`).join("")} }\n}\n`;

const failures = [];
const check = (ok, msg) => {
  if (!ok) failures.push(msg);
};

check(poleIdsOf(layer("tyrone")).join() === "tyrone", "poleIdsOf reads the pole id");
check(poleIdsOf("GenericEntity Fit_x : \"{1}Prefabs/x.et\" {\n coords 1 2 3\n}\n").length === 0, "a layer with no pole has no ids");
check(rowIdsOf(table(["meaux", "tyrone"])).join() === "meaux,tyrone", "rowIdsOf reads the rows");

const layers = [{ file: "Place_meaux_turf.layer", text: layer("meaux") }, { file: "Place_tyrone_turf.layer", text: layer("tyrone") }];
check(missingRows(layers, table(["meaux", "tyrone"])).length === 0, "a table with every row reports nothing");
const miss = missingRows(layers, table(["meaux"]));
check(miss.length === 1 && miss[0].id === "tyrone" && miss[0].file === "Place_tyrone_turf.layer", "a pole with no row is named with its file");

if (failures.length) {
  for (const f of failures) console.log(`FAIL turf-pole-rows-selftest: ${f}`);
  process.exit(1);
}
console.log("turf-pole-rows-selftest: OK");
