// A placed hideout stash belongs to one hideout (#5528).
// inputs: addons/**/*.layer, tools/lib/stash-bound.mjs
//
// A stash row (LF_HideoutStash.et) either sets m_sHideoutId on its LF_HideoutStashStorageManagerComponent,
// or stands within 30 m (LF_HideoutStashStorageManagerComponent.DOOR_REACH_M) of a base door in the same
// layer (an LF_HideoutDoorComponent with m_bOrganizationHideout 1), which it binds to at runtime. A stash
// with neither falls back to the map's primary hideout: the gang leasing its building cannot open it and
// the primary's gang can.
//
// LF_STASHBOUND_ROOT points the scan at another tree (the selftest uses a scratch one).
//
// red-proof: tools/validation/stash-bound-selftest.mjs (a stash with no id and no door near fails; one
// with an id, or 3 m from a base door, passes; a door 40 m away or one that is not a base door does not
// count).
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { findUnboundStashes } from "../lib/stash-bound.mjs";

const root = process.env.LF_STASHBOUND_ROOT || join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const { bad, stashes } = findUnboundStashes(join(root, "addons"));

for (const b of bad) {
  console.log(`FAIL ${b.file}: stash ${b.name} sets no m_sHideoutId and stands ${b.nearest} from any base door in its layer; set m_sHideoutId on its LF_HideoutStashStorageManagerComponent or place it inside its hideout`);
}
if (bad.length) {
  console.log(`validate-stash-bound: FAILED (${bad.length} of ${stashes} stash(es))`);
  process.exit(1);
}
console.log(`validate-stash-bound: OK (${stashes} stash(es) checked)`);
