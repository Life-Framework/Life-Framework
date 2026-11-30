// tools/validation/stash-bound-selftest.mjs - validate-stash-bound (#5528).
// inputs: tools/validation/validate-stash-bound.mjs, tools/lib/stash-bound.mjs, tools/validation/stash-bound-selftest.mjs
//
// Runs the validator over a throwaway layer:
//   - a stash with no m_sHideoutId and no base door fails, naming the stash;
//   - the same stash 3 m from a base door (m_bOrganizationHideout 1) passes;
//   - a base door 40 m away, or a door that is not a base door, does not count;
//   - a stash that sets m_sHideoutId passes with no door at all.
//
// red-proof: 2026-11-30, with findUnboundStashes returning no bad rows the first case printed
// `FAIL a stash with no id and no door fails` and exited 1; restored, all cases pass.
import { spawnSync } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { releaseScratch, scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const here = dirname(fileURLToPath(import.meta.url));
const validator = join(here, "validate-stash-bound.mjs");
const dir = scratchDir("lf-stash-bound-");
const layers = join(dir, "addons", "LF_Test", "Worlds", "W", "W_Layers");
mkdirSync(layers, { recursive: true });
const layer = join(layers, "Place_test.layer");

const stash = (id) => `GenericEntity Test_stash : "{FD1CCD705B12BBCB}Prefabs/Props/Hideouts/LF_HideoutStash.et" {
${id ? ` components {\n  LF_HideoutStashStorageManagerComponent "{E7B14A09000C5EB1}" {\n   m_sHideoutId "${id}"\n  }\n }\n` : ""} coords 100 10 100
}
`;
const door = (x, base) => `GenericEntity Test_door : "{99D61E9EDBDF3CC8}Prefabs/Structures/BuildingParts/Doors/EL_Door_Base.et" {
 components {
  LF_HideoutDoorComponent "{205C142A05C4A6B3}" {
   m_sHideoutId "test_site"
${base ? "   m_bOrganizationHideout 1\n" : ""}  }
 }
 coords ${x} 10 100
}
`;

const run = (text) => {
  writeFileSync(layer, text);
  return spawnSync(process.execPath, [validator], { env: { ...process.env, LF_STASHBOUND_ROOT: dir }, encoding: "utf8" });
};

try {
  let r = run(stash(""));
  check(r.status === 1 && r.stdout.includes("Test_stash"), "a stash with no id and no door fails");
  r = run(stash("") + door(103, true));
  check(r.status === 0, "a stash 3 m from a base door passes");
  r = run(stash("") + door(140, true));
  check(r.status === 1, "a base door 40 m away does not count");
  r = run(stash("") + door(103, false));
  check(r.status === 1, "a door that is not a base door does not count");
  r = run(stash("test_site"));
  check(r.status === 0, "a stash with its own hideout id passes");
} finally {
  releaseScratch(dir);
}

if (failed) process.exit(1);
console.log("stash-bound-selftest: OK");
