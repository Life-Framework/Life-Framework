// tools/validation/action-context-names-selftest.mjs
// inputs: tools/lib/action-context-names.mjs
//
// red-proof: the unnamed-context case below is the #6377 shape (LF_BankVault.et before the fix); orphanActions reports
// it, and the same prefab with `ContextName "default"` reports nothing. Observed 2026-12-02: both asserts hold, and with
// the ContextName check in resolveActions removed the first case passes silently (exit 1 here).
import assert from "node:assert/strict";
import { orphanActions } from "../lib/action-context-names.mjs";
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
console.log("action-context-names-selftest: OK");
