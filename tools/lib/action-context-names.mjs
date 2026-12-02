// tools/lib/action-context-names.mjs
//
// An action is offered only through a UserActionContext whose ContextName is in the action's ParentContextList. A context
// with no ContextName anywhere on its prefab chain has an empty name, so an action that lists "default" beside it is
// bound to nothing: the engine offers it nowhere (#6377: the reserve vault, the substation switch and the bank vault read
// `ctxs none` on the island). This module resolves each entity's contexts and actions through its ancestry (merged by
// GUID, as the engine does) and lists the actions whose parent names match no context.
//
// A chain with a parent that cannot be read (a base-game prefab on a machine with no pak reader, such as CI) is skipped
// unless every context and action it needs is declared in the addon itself.

import { braceBlock, directComponents, entitySpans, parentOf, readResource, walk } from "../actions/place-action-contexts.mjs";
import { join, relative } from "node:path";
import { readFileSync } from "node:fs";

// Top-level `Name "{GUID}" { ... }` entries of a block body (the text between its braces).
function entries(body) {
  const out = [];
  const re = /([A-Za-z_][A-Za-z0-9_]*)\s*"\{([0-9A-Fa-f]{16})\}"\s*\{/g;
  let depth = 0;
  let i = 1; // skip the block's own opening brace
  while (i < body.length - 1) {
    const ch = body[i];
    if (ch === "{") {
      depth++;
      i++;
      continue;
    }
    if (ch === "}") {
      depth--;
      i++;
      continue;
    }
    if (depth === 0) {
      re.lastIndex = i;
      const m = re.exec(body);
      if (m && m.index === i) {
        const open = m.index + m[0].lastIndexOf("{");
        const block = braceBlock(body, open);
        if (!block) break;
        out.push({ cls: m[1], guid: m[2].toUpperCase(), body: body.slice(block.start, block.end) });
        i = block.end;
        continue;
      }
    }
    i++;
  }
  return out;
}

// The block that follows `<name> {` or `<name> + {` at the top level of body, or null.
function namedBlock(body, name) {
  const re = new RegExp(`(?:^|[\\s{])${name}\\s*\\+?\\s*\\{`, "g");
  let m;
  while ((m = re.exec(body))) {
    let depth = 0;
    for (let i = 1; i < m.index; i++) {
      if (body[i] === "{") depth++;
      else if (body[i] === "}") depth--;
    }
    if (depth !== 0) continue;
    const open = m.index + m[0].lastIndexOf("{");
    const block = braceBlock(body, open);
    if (block) return body.slice(block.start, block.end);
  }
  return null;
}

// The ActionsManagerComponent's own contexts and actions in one entity's components block.
export function parseActions(components) {
  const contexts = new Map(); // guid -> { name | undefined }
  const actions = new Map(); // guid -> { cls, parents | undefined }
  if (!components) return { contexts, actions };
  for (const component of entries(components)) {
    if (!/ActionsManagerComponent$/.test(component.cls)) continue;
    const ctxBlock = namedBlock(component.body, "ActionContexts");
    if (ctxBlock) {
      for (const ctx of entries(ctxBlock)) {
        const name = ctx.body.match(/\bContextName\s+"([^"]*)"/);
        contexts.set(ctx.guid, { name: name ? name[1] : undefined });
      }
    }
    const actBlock = namedBlock(component.body, "additionalActions");
    if (actBlock) {
      for (const act of entries(actBlock)) {
        const list = namedBlock(act.body, "ParentContextList");
        const parents = list ? [...list.matchAll(/"([^"]*)"/g)].map((p) => p[1]) : undefined;
        actions.set(act.guid, { cls: act.cls, parents });
      }
    }
  }
  return { contexts, actions };
}

// The vanilla door context (Prefabs/Structures/BuildingParts/Doors/Door_Base.et): its GUID is the one a door override
// reuses, its name is "SCR_DoorUserAction", and it is the only context on the vanilla door chain. Known without the pak.
export const DOOR_CONTEXT_GUID = "50888D37F529F720";
export const DOOR_CONTEXT_NAME = "SCR_DoorUserAction";

// Contexts and actions of an entity text through its whole chain. `complete` is false when a parent could not be read.
export function resolveActions(root, text, seen = new Set()) {
  const parent = parentOf(text);
  let inherited = { contexts: new Map(), actions: new Map(), complete: true };
  if (parent && !seen.has(parent)) {
    seen.add(parent);
    // A base-game parent on a machine with no pak reader (CI) throws: an unreadable parent, not a failure.
    let body = null;
    try {
      body = readResource(root, parent);
    } catch {
      body = null;
    }
    if (body) inherited = resolveActions(root, body, seen);
    else inherited = { contexts: new Map(), actions: new Map(), complete: false };
  }
  const own = parseActions(directComponents(text)?.body ?? "");
  const contexts = new Map(inherited.contexts);
  for (const [guid, ctx] of own.contexts) {
    const base = contexts.get(guid);
    contexts.set(guid, { name: ctx.name !== undefined ? ctx.name : base?.name });
  }
  const actions = new Map();
  for (const [guid, act] of inherited.actions) actions.set(guid, { ...act, own: false });
  for (const [guid, act] of own.actions) {
    const base = actions.get(guid);
    actions.set(guid, { cls: act.cls, parents: act.parents !== undefined ? act.parents : base?.parents, own: true });
  }
  return { contexts, actions, complete: inherited.complete };
}

// The actions declared in this file whose ParentContextList names no context on the entity.
export function orphanActions(root, text) {
  const { contexts, actions, complete } = resolveActions(root, text);
  const names = new Set([...contexts.values()].map((c) => c.name ?? ""));
  const unnamedNew = [...contexts.values()].some((c) => c.name === undefined);
  const out = [];
  for (const [guid, act] of actions) {
    if (!act.own || !act.parents || !act.parents.length) continue;
    if (act.parents.some((p) => names.has(p))) continue;
    // An unread parent may name the context: only an addon-complete chain is judged.
    if (!complete) continue;
    out.push({ guid, cls: act.cls, parents: act.parents, contexts: [...names], unnamedNew });
  }
  return out;
}

export function findOrphanActions(root) {
  const found = [];
  for (const addon of ["LifeFramework", "LF_Everon1989"]) {
    const dir = join(root, "addons", addon);
    let files = [];
    try {
      files = walk(dir);
    } catch {
      continue;
    }
    for (const abs of files) {
      const isLayer = abs.endsWith(".layer");
      const text = readFileSync(abs, "utf8");
      if (!/additionalActions/.test(text)) continue;
      const path = relative(root, abs).replace(/\\/g, "/");
      for (const span of entitySpans(text, isLayer)) {
        for (const orphan of orphanActions(root, span.text)) {
          const name = isLayer ? (span.text.match(/^\s*\S+\s+(\S+)/) || [])[1] : null;
          found.push({ path, entity: name, ...orphan });
        }
      }
      if (!isLayer) for (const orphan of nestedDoorOrphans(text)) found.push({ path, ...orphan });
    }
  }
  return found;
}

// Door leaves overridden inside a prefab (a building's child `GenericEntity { ID "..." components { ... } }`, such as the
// police station's cell door) are not on the prefab's own chain, so resolveActions never sees them. A child manager that
// overrides the vanilla door context is a door leaf: its contexts are that one plus any it names itself.
export function nestedDoorOrphans(text) {
  const out = [];
  const own = directComponents(text);
  const re = /ActionsManagerComponent\s*"\{[0-9A-Fa-f]{16}\}"\s*\{/g;
  let m;
  while ((m = re.exec(text))) {
    if (own && m.index >= own.start && m.index < own.end) continue;
    const block = braceBlock(text, m.index + m[0].lastIndexOf("{"));
    if (!block) continue;
    const { contexts, actions } = parseActions(`{\n${text.slice(m.index, block.end)}\n}`);
    if (!contexts.has(DOOR_CONTEXT_GUID)) continue;
    const names = new Set([DOOR_CONTEXT_NAME]);
    for (const ctx of contexts.values()) if (ctx.name !== undefined) names.add(ctx.name);
    const id = [...text.slice(0, m.index).matchAll(/\bID\s+"([0-9A-Fa-f]{16})"/g)].pop()?.[1];
    for (const [guid, act] of actions) {
      if (!act.parents || !act.parents.length || act.parents.some((p) => names.has(p))) continue;
      out.push({ entity: `child ${id ?? "?"}`, guid, cls: act.cls, parents: act.parents, contexts: [...names], unnamedNew: false });
    }
  }
  return out;
}
