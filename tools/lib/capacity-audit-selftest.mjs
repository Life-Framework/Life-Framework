// red-proof for capacity-audit (#5250): the order check goes red on a hand-made row where a car out-carries a van.
// Run: node tools/lib/capacity-audit-selftest.mjs
import assert from "node:assert/strict";
import { itemPhys, mergeComponents, orderViolations, parsePrefab, sacksOf, storages } from "./capacity-audit.mjs";

const row = (cls, name, sacks) => ({ cls, name, prefab: name, sacks });

// Red: a car above a van.
const bad = orderViolations([row("car", "S105", 20), row("van", "UAZ452", 8), row("truck", "Ural", 16)]);
assert.equal(bad.length, 2, "car 20 beats the van (8) and the truck (16)");
assert.match(bad[0], /car S105 .* out-carries van UAZ452/);
assert.equal(orderViolations([row("car", "S105", 9), row("van", "UAZ452", 8)]).length, 1);

// Green: the ladder holds; a helicopter and packs are not compared.
assert.deepEqual(orderViolations([row("car", "S105", 4), row("pickup", "UAZ469", 6), row("van", "UAZ452", 8), row("truck", "Ural", 16), row("helicopter", "UH1H", 99), row("small-pack", "K", 99)]), []);

// Parse + merge: a child overrides one prop of an inherited component by its id and adds nothing else.
const base = `Vehicle {
 components {
  SCR_UniversalInventoryStorageComponent "{5AD4F813E67ECB5D}" {
   MaxCumulativeVolume 100000
   m_fMaxWeight 700
  }
  MeshObject "{511E9C6ADE70F7BD}" {
   Object "x"
  }
 }
}`;
const child = `Vehicle : "{7524FB186D534ACA}Prefabs/Base.et" {
 components {
  SCR_UniversalInventoryStorageComponent "{5AD4F813E67ECB5D}" {
   m_fMaxWeight 90
  }
 }
}`;
const pc = parsePrefab(child);
assert.equal(pc.parent, "Prefabs/Base.et");
const st = storages(mergeComponents([parsePrefab(base), pc]));
assert.deepEqual(st, [{ cls: "SCR_UniversalInventoryStorageComponent", volume: 100000, weight: 90 }]);

// Sacks: the tighter of volume and weight wins; no limit holds nothing.
const sack = itemPhys(["Weight 10\n ItemVolume 100\n"]);
assert.deepEqual(sack, { weight: 10, volume: 100 });
assert.equal(sacksOf(st[0], sack), 9);
assert.equal(sacksOf({ volume: null, weight: null }, sack), 0);

console.log("capacity-audit-selftest ok");
