// tools/validation/action-context-names-selftest.mjs
// inputs: tools/lib/action-context-names.mjs
//
// red-proof: the unnamed-context case below is the #6377 shape (LF_BankVault.et before the fix); orphanActions reports
// it, and the same prefab with `ContextName "default"` reports nothing. Observed 2026-12-02: both asserts hold, and with
// the ContextName check in resolveActions removed the first case passes silently (exit 1 here).
import assert from "node:assert/strict";
import { DOOR_CONTEXT_GUID, nestedDoorOrphans, orphanActions } from "../lib/action-context-names.mjs";
import { ROOT } from "../actions/place-action-contexts.mjs";

const prefab = (ctxName) => `GenericEntity {
 ID "0000000000000001"
 components {
  ActionsManagerComponent "{1111111111111111}" {
   ActionContexts {
    UserActionContext "{2222222222222222}" {
${ctxName ? `     ContextName "${ctxName}"\n` : ""}     Radius 1
    }
   }
   additionalActions {
    LF_TestAction "{3333333333333333}" {
     ParentContextList {
      "default"
     }
    }
   }
  }
 }
}
`;

const unnamed = orphanActions(ROOT, prefab(null));
assert.equal(unnamed.length, 1, "an unnamed context leaves a \"default\" action unbound");
assert.equal(unnamed[0].cls, "LF_TestAction");
assert.equal(orphanActions(ROOT, prefab("default")).length, 0, "a context named default binds it");
assert.equal(orphanActions(ROOT, prefab("SCR_DoorUserAction")).length, 1, "a door-named context does not bind \"default\"");

// #6409: a door leaf overridden inside a building prefab (the police station's cell door) is not on the prefab's chain.
// red-proof: with the nestedDoorOrphans pass removed from findOrphanActions, PoliceStation.et's two breach rows were not
// reported (observed 2026-12-02 before the fix, the validator printed OK with them listing "default").
const building = (parent) => `SCR_DestructibleBuildingEntity : "{0000000000000009}Prefabs/Nowhere/Missing_Base.et" {
 ID "0000000000000001"
 {
  GenericEntity {
   ID "568ABA5656ABBD13"
   components {
    ActionsManagerComponent "{F32B667C3C823800}" {
     ActionContexts {
      UserActionContext "{${DOOR_CONTEXT_GUID}}" {
       Radius 0.65
      }
     }
     additionalActions {
      LF_TestAction "{3333333333333333}" {
       ParentContextList {
        "${parent}"
       }
      }
     }
    }
   }
  }
 }
}
`;
const nested = nestedDoorOrphans(building("default"));
assert.equal(nested.length, 1, "a nested door leaf listing \"default\" is unbound");
assert.equal(nested[0].entity, "child 568ABA5656ABBD13");
assert.equal(nestedDoorOrphans(building("SCR_DoorUserAction")).length, 0, "the door context binds it");
console.log("action-context-names-selftest: OK");
