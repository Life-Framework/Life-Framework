// tools/validation/town-fit-selftest.mjs
// inputs: tools/town/**, tools/commands/town.mjs
//
// Proves `tools\cli town fit <place> <slot>` (docs/architecture/everon-world.md 3.3, 3.4) in dry mode, on the fixture
// mapping, template, kit and the map fixture's dossier (tools/town/fixtures/fit-*.json, map-dossier.json: an invented
// place, no real coordinate):
//   - the slot's layer text holds one LF_PlaceComponent per promised kind (kind from the template, id `<place>.<slot>`)
//     and every kit row, each at the position `kit apply` gives from the dossier's building, turned to face its entrance;
//   - no coordinate is typed by hand: every `coords` line of the layer is the marker or a kit row, and a
//     coordinate flag is refused;
//   - the claim file names the place, slot, building, layer and kit;
//   - a placed building (D9, a free plot) is written with its destruction switched off (D15); a vanilla building the
//     layer cannot override gets LF_FittedBuildingComponent on its place marker (claim `hooked`), or `needs-hook` with no marker;
//   - a building another claim holds on origin/main, in an open PR (#2021 read) or in a sibling worktree is refused,
//     and so is a slot the mapping leaves out or marks `none`;
//   - --dry writes nothing.
// red-proof: before tools/town/fit.mjs existed this printed "FAIL cannot load tools/town/fit.mjs: ERR_MODULE_NOT_FOUND" (2026-11-16).
// red-proof: with the claim conflicts ignored in planFit() this printed "FAIL a building claimed on origin/main was fitted again" (and the open-PR and same-slot cases) (2026-11-16). --refit: with the origin/main filter in planFit() removed it printed "FAIL --refit refused a slot whose own claim is on origin/main" (2026-11-18).
// red-proof: with the nested blocks dropped from the layer text (renderBlock writing nothing) this printed "FAIL the sign lost its nested Materials block" (2026-11-17).
// red-proof: with componentGuid reading addons only and no kit-source fallback this printed "FAIL a component the prefab lacks did not take its guid from the kit's source" and the vanilla-guid case (2026-11-17).
// red-proof: before verifySteps existed (audit and look steps inline in main, the audit on no world, `look` on a bare x,z) this threw "fitMod.verifySteps is not a function" (2026-11-17).
// red-proof: with claimOfBase() and isIntegrationBranch() not applied in planFit()/worktreeTownClaims() the stacked -suffix and integration-worktree cases printed "FAIL a -suffix branch was refused its base draft's own slot" and "FAIL an integration worktree's claim copy blocked a fit" (2026-11-18, #3101).
// red-proof: with the source-name preference removed from sourceComponent() the prefab-less taxi pad took the drop pad's guid and this printed "FAIL a prefab-less row took the wrong source entity" (2026-11-18, #2318).
// red-proof: before the sameAsMain filter, `town fit saint-philippe supermarket --refit` printed "town-fit fail ... 16 problem(s)" (REFUSE ... already claimed on worktree ...), one per sibling worktree holding main's own claim file (2026-11-19, #3516, observed on the real repo).
// red-proof: 2026-11-23 (#4444) with kitNameOf() returning the template slot's kit only this printed "FAIL kitNameOf ignored the mapping entry's kit", "FAIL a mapping entry's kit was not used" and "FAIL a mapping kit with no file was not refused by name".
// red-proof: 2026-11-30 (#5328) with the `{slot}` substitution removed from planFit() this printed "FAIL a {slot} set value did not become the slot id" (observed below).
// red-proof: 2026-12-01 (#5720) with the `{place}` substitution absent from planFit() this printed "FAIL a {place} set value did not become the place id" (observed below).
// red-proof: 2026-12-02 (#6121 follow-up) with the lost-row refusal in main() and lostRows() switched off this printed "FAIL a hand row the kit lacks was not reported as lost", the `:"` case and "FAIL a refit over a hand row did not refuse with its name (exit 0)"; with the `:"` spacing tolerance removed from layerEntities() it printed "FAIL a layer row was misread ... (unnamed entity at 1 1 1)"; with the hostless branch of checkReport() off it printed "FAIL --check failed a sound hostless plot (... exit 1): ... 0 problem(s)" and three more (observed below).
// red-proof: 2026-12-05 with the isLookViewerWorktree() skip removed from worktreeTownClaims() this printed "FAIL the look viewer's claim copy blocked a fit (refit false)" and "(refit true)" (observed).
// red-proof: with the kit rows' yaw ignored (anchor yaw 0) this printed "FAIL shop row fit-display is not where kit apply puts it" (2026-11-16).
// red-proof: 2026-11-19 (#3666) with the hostless branch of planFit()/planFitSeated() and the map check left out this printed 7 FAILs: "a hostless plot slot did not plan: mapping: slot shop: a plot needs a prefab to place on it", "the hostless claim is undefined", "a hostless plot on a lake was not refused", "a hostless terrain row did not take the probed height".

import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { scratchDir } from "../lib/scratch.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const FIX = join(ROOT, "tools", "town", "fixtures");
let failed = 0;
const fail = (msg) => {
  console.log(`FAIL  ${msg}`);
  failed++;
};
const check = (cond, msg) => {
  if (!cond) fail(msg);
};

let fitMod, kitMod;
try {
  fitMod = await import(pathToFileURL(join(ROOT, "tools", "town", "fit.mjs")).href);
  kitMod = await import(pathToFileURL(join(ROOT, "tools", "town", "kit.mjs")).href);
} catch (e) {
  fail(`cannot load tools/town/fit.mjs: ${e.code ?? e.message}`);
  console.log(`SUMMARY town-fit-selftest fail ${failed}`);
  process.exit(1);
}

const r3 = (n) => Math.round(n * 1000) / 1000;
const dossier = JSON.parse(readFileSync(join(FIX, "map-dossier.json"), "utf8"));
const mapping = JSON.parse(readFileSync(join(FIX, "fit-mapping.json"), "utf8"));
const template = JSON.parse(readFileSync(join(FIX, "fit-template.json"), "utf8"));
const kit = JSON.parse(readFileSync(join(FIX, "fit-kit.json"), "utf8"));
const b03 = dossier.buildings.find((b) => b.id === "b03");

// Every outside read is injected: git and gh answer from tables, nothing touches the network.
const noGit = (cmd, args) => {
  if (cmd === "gh") return { status: 0, stdout: "[]", stderr: "" };
  if (args[0] === "ls-tree" || args[0] === "fetch") return { status: 0, stdout: "", stderr: "" };
  if (args[0] === "worktree") return { status: 0, stdout: "", stderr: "" };
  return { status: 1, stdout: "", stderr: "unexpected call" };
};
const base = { place: "sample-square", slot: "shop", dossier, mapping, template, kits: { "fit-kit": kit }, kitFile: "tools/town/fixtures/fit-kit.json" };
const ctx = (run = noGit) => ({ root: ROOT, run, now: () => new Date("2026-11-16T12:00:00Z") });

// ---- the happy path: a vanilla building
const plan = fitMod.planFit(base, ctx());
check(plan.ok, `a sound slot did not plan: ${(plan.errors || []).join("; ")}`);
const text = plan.layerText ?? "";
check(plan.layerName === "Place_sample-square_shop.layer" || plan.layerName === "Place_sample_square_shop.layer" || /^Place_.*shop\.layer$/.test(plan.layerName || ""), `layer name is ${plan.layerName}`);
const comps = text.match(/LF_PlaceComponent\s+"\{[0-9A-F]{16}\}"/g) || [];
check(comps.length === 1, `the shop layer holds ${comps.length} LF_PlaceComponent, expected 1`);
check(/m_sKind "StoreCounter"/.test(text) && /m_sId "sample-square\.shop"/.test(text), "the place component lacks kind StoreCounter or id sample-square.shop");

// Hand-derived: the entrance is on the south side (z below the centre), the kit's front is -x, so the kit turns by -90.
const YAW = -90;
const expect = kitMod.applyKit(kit, b03.footprint.cx, b03.footprint.cz, YAW, b03.y);
check(Math.abs(plan.anchor.yaw - YAW) < 1e-6 && plan.anchor.x === b03.footprint.cx && plan.anchor.z === b03.footprint.cz, `anchor is ${JSON.stringify(plan.anchor)}`);
for (const row of expect) {
  const name = `Fit_sample_square_shop_${row.id.replace(/\W/g, "_")}`;
  const m = new RegExp(`${name} : "[^"]+" \\{[\\s\\S]*?\\n coords ([^\\n]+)`).exec(text);
  if (!m) {
    fail(`shop row ${row.id} is missing from the layer`);
    continue;
  }
  const got = m[1].trim().split(/\s+/).map(Number);
  if (got.some((n, i) => Math.abs(n - row.coords[i]) > 0.001)) fail(`shop row ${row.id} is not where kit apply puts it (${got.join(" ")} vs ${row.coords.join(" ")})`);
  if (!text.includes(row.prefab)) fail(`row ${row.id} lost its prefab ${row.prefab}`);
}
check(/m_sSignId "fixture:shop"/.test(text), "the sign row lost its m_sSignId override");

// No coordinate is typed: every coords line is the marker or a kit row.
const allowed = new Set([...expect.map((r) => r.coords.join(" ")), plan.anchor.marker.join(" ")]);
for (const m of text.matchAll(/^\s*coords (.+)$/gm)) check(allowed.has(m[1].trim()), `a coords line ${m[1].trim()} is neither the marker nor a kit row`);
const typed = await fitMod.main(["sample-square", "shop", "--x", "1", "--z", "2", "--dry"], { root: ROOT });
check(typed === 2, `a coordinate flag was accepted (exit ${typed})`);

// The scout dossier gives the first floor's height above the building origin: the kit stands on it.
const raised = fitMod.anchorFor({ ...b03, firstFloor: 0.1 }, kit);
check(raised.y === r3(b03.y + 0.1), `the anchor ignored firstFloor (${raised.y})`);

// ---- the claim
const claim = plan.claim;
check(claim && claim.place === "sample-square" && claim.slot === "shop" && claim.building === "b03" && claim.kit === "fit-kit", `claim is ${JSON.stringify(claim)}`);
check(claim && /^addons\/LF_Everon1989\/Worlds\/MainWorld\/MainWorld_Layers\/Place_.*shop\.layer$/.test(claim.layer || ""), `claim layer is ${claim?.layer}`);
check(plan.claimFile === "tools/town/claims/sample-square-shop.json", `claim file is ${plan.claimFile}`);
check(claim?.destruction?.mode === "hooked" && claim.destruction.component === "LF_FittedBuildingComponent", `a vanilla building with a place marker is not hooked (${JSON.stringify(claim?.destruction)})`);
check(/LF_PlaceComponent "\{[0-9A-F]{16}\}" \{[^}]*\}\s*LF_FittedBuildingComponent "\{[0-9A-F]{16}\}" \{\s*\}/.test(text), "the place marker does not carry LF_FittedBuildingComponent beside LF_PlaceComponent");
check((text.match(/LF_FittedBuildingComponent/g) || []).length === 1, "LF_FittedBuildingComponent is not written exactly once");
{
  const bare = { ...base.template, slots: base.template.slots.map((s) => (s.id === "shop" ? { ...s, places: [] } : s)) };
  const noMarker = fitMod.planFit({ ...base, template: bare }, ctx());
  check(noMarker.ok && noMarker.claim?.destruction?.mode === "needs-hook", `a vanilla building with no place marker is not left needs-hook (${JSON.stringify(noMarker.claim?.destruction)})`);
  check(!/LF_FittedBuildingComponent/.test(noMarker.layerText || ""), "a slot with no marker still wrote LF_FittedBuildingComponent");
}

// ---- D9, a placed building: the layer carries it, indestructible
const bar = fitMod.planFit({ ...base, slot: "bar", buildingPrefab: "{0123456789ABCDEF}Prefabs/Structures/Sample/Pub_Sample.et", destructionGuid: "{58F896B4CD371A8B}" }, ctx());
check(bar.ok, `a plot slot did not plan: ${(bar.errors || []).join("; ")}`);
check(/Pub_Sample\.et" \{/.test(bar.layerText || "") && /SCR_DestructionMultiPhaseComponent "\{[0-9A-F]{16}\}" \{\s*Enabled 0/.test(bar.layerText || ""), "a placed building is not written with its destruction off");
check((bar.layerText.match(/LF_PlaceComponent/g) || []).length === 2, "the bar slot promises CafeTable and Radio: two place components");
const noPrefab = fitMod.planFit({ ...base, slot: "bar" }, ctx());
check(!noPrefab.ok && /building-prefab/.test((noPrefab.errors || []).join(" ")), "a plot slot without its resolved prefab was not refused");

// ---- refusals
const held = (where) => (cmd, args) => {
  const claimJson = JSON.stringify({ schema: 1, place: "sample-square", slot: "elsewhere", building: "b03", layer: "x.layer", kit: "k" });
  if (where === "main") {
    if (cmd === "git" && args[0] === "ls-tree") return { status: 0, stdout: "tools/town/claims/sample-square-elsewhere.json\n", stderr: "" };
    if (cmd === "git" && args[0] === "show") return { status: 0, stdout: claimJson, stderr: "" };
  }
  if (where === "pr" && cmd === "gh") {
    if (args[0] === "pr") return { status: 0, stdout: JSON.stringify([{ number: 4242, headRefName: "ws/town-draft-sample-square-elsewhere", headRefOid: "abc", files: [{ path: "tools/town/claims/sample-square-elsewhere.json" }] }]), stderr: "" };
    if (args[0] === "api") return { status: 0, stdout: claimJson, stderr: "" };
  }
  if (where === "tree" && cmd === "git" && args[0] === "worktree") return { status: 0, stdout: "worktree /nowhere/ws-elsewhere\nbranch refs/heads/ws/elsewhere\n\n", stderr: "" };
  return noGit(cmd, args);
};
for (const where of ["main", "pr"]) {
  const r = fitMod.planFit(base, ctx(held(where)));
  check(!r.ok && /already claimed/.test((r.errors || []).join(" ")), `a building claimed on origin/main was fitted again`.replace("origin/main", where === "main" ? "origin/main" : "an open PR"));
}
const none = fitMod.planFit({ ...base, mapping: { ...mapping, slots: { ...mapping.slots, shop: { none: true, reason: "x" } } } }, ctx());
check(!none.ok, "a `none` slot was fitted");
const absent = fitMod.planFit({ ...base, slot: "garage" }, ctx());
check(!absent.ok, "a slot the mapping lacks was fitted");
const self = fitMod.planFit(base, ctx((cmd, args) => (cmd === "git" && args[0] === "ls-tree" ? { status: 0, stdout: "tools/town/claims/sample-square-shop.json\n", stderr: "" } : cmd === "git" && args[0] === "show" ? { status: 0, stdout: JSON.stringify({ schema: 1, place: "sample-square", slot: "shop", building: "b03" }), stderr: "" } : noGit(cmd, args))));
check(!self.ok, "a slot already fitted on origin/main was fitted again");

// ---- --refit: a slot claimed on origin/main is re-fitted; one held by another branch or another slot is still refused
const ownOnMain = (cmd, args) => (cmd === "git" && args[0] === "ls-tree" ? { status: 0, stdout: "tools/town/claims/sample-square-shop.json\n", stderr: "" } : cmd === "git" && args[0] === "show" ? { status: 0, stdout: JSON.stringify({ schema: 1, place: "sample-square", slot: "shop", building: "b03" }), stderr: "" } : noGit(cmd, args));
const refit = fitMod.planFit({ ...base, refit: true }, ctx(ownOnMain));
check(refit.ok, `--refit refused a slot whose own claim is on origin/main: ${(refit.errors || []).join("; ")}`);
const ownPr = (cmd, args) => {
  if (cmd === "gh" && args[0] === "pr") return { status: 0, stdout: JSON.stringify([{ number: 4243, headRefName: "ws/town-draft-sample-square-shop-2", headRefOid: "abc", files: [{ path: "tools/town/claims/sample-square-shop.json" }] }]), stderr: "" };
  if (cmd === "gh" && args[0] === "api") return { status: 0, stdout: JSON.stringify({ schema: 1, place: "sample-square", slot: "shop", building: "b03" }), stderr: "" };
  return noGit(cmd, args);
};
const refitPr = fitMod.planFit({ ...base, refit: true }, ctx(ownPr));
check(!refitPr.ok && /already claimed/.test((refitPr.errors || []).join(" ")), "--refit fitted a slot another open PR claims");
for (const where of ["main", "pr"]) {
  const r = fitMod.planFit({ ...base, refit: true }, ctx(held(where)));
  check(!r.ok && /already claimed/.test((r.errors || []).join(" ")), `--refit fitted a building another slot claims on ${where === "main" ? "origin/main" : "an open PR"}`);
}

// ---- nested blocks and component GUIDs of a kit row's overrides (a sign rendered white, an alarm box lost its component)
{
  const nested = JSON.parse(readFileSync(join(FIX, "fit-nested-kit.json"), "utf8"));
  // The vanilla sign's prefab is in the game's paks, not addons/: `readGame` stands in for them and carries its own MeshObject guid.
  const game = (rel) => (rel === "Prefabs/Structures/Fixture/Vanilla_Sign.et" ? 'GenericEntity : "{AAAAAAAAAAAAAA99}Prefabs/Structures/Fixture/Vanilla_Base.et" {\n components {\n  MeshObject "{D0D0D0D0D0D0D0D0}" {\n  }\n }\n}\n' : null);
  const np = fitMod.planFit({ ...base, kits: { "fit-kit": nested } }, { ...ctx(), readGame: game });
  check(np.ok, `a kit with nested blocks did not plan: ${(np.errors || []).join("; ")}`);
  const t = np.layerText ?? "";
  const ent = (id) => {
    const at = t.indexOf(`Fit_sample_square_shop_${id} :`);
    return at < 0 ? "" : t.slice(at, t.indexOf("\n}", at) + 2);
  };
  const sign = ent("nx_sign");
  check(/MeshObject "\{AAAAAAAAAAAAAA01\}" \{\s*Materials \{\s*MaterialAssignClass "\{0000AAAA00000001\}" \{\s*SourceMaterial "Plate"\s*AssignedMaterial "\{FC236CB65AE3141F\}Assets\/Fixture\/Red\.emat"\s*\}\s*\}\s*\}/.test(sign), `the sign lost its nested Materials block:\n${sign}`);
  const alarm = ent("nx_alarm");
  check(/LF_AlarmMountComponent "\{BBBBBBBBBBBBBB02\}" \{\s*m_fReach 7/.test(alarm), `a component the prefab lacks did not take its guid from the kit's source:\n${alarm}`);
  const van = ent("nx_vanilla");
  check(/MeshObject "\{D0D0D0D0D0D0D0D0\}"/.test(van) && !/EEEEEEEEEEEEEE05/.test(van), `an inherited guid from the game's paks did not win over the source's:\n${van}`);
  check(/AssignedMaterial "\{FC236CB65AE3141F\}Assets\/Fixture\/Blue\.emat"/.test(van), "the vanilla sign lost its Materials block");
  check(!(np.warnings || []).some((w) => /no guid|names the blocks/.test(w)), `a resolvable override warned: ${(np.warnings || []).join("; ")}`);
  check((t.match(/MeshObject "/g) || []).length === 2 && (t.match(/LF_AlarmMountComponent "/g) || []).length === 1, "an override was written twice or a second component was added");
  // Without the game paks the vanilla sign has no inherited guid: the source's guid stands in, with its blocks.
  const offline = fitMod.planFit({ ...base, kits: { "fit-kit": nested } }, ctx());
  check(/MeshObject "\{EEEEEEEEEEEEEE05\}"/.test(offline.layerText ?? ""), "with no game paks the kit's source guid was not used");
}

// ---- a prefab-less row takes the component of the source entity that carries its own name (#2318: the taxi pad got the drop pad's action)
{
  const src = scratchDir("lf-fit-src-");
  try {
    const ent = (n, guid) => ` ${n} {\n  components {\n   ActionsManagerComponent "{${guid}}" {\n    additionalActions {\n    }\n   }\n  }\n  coords 0 0 0\n }\n`;
    writeFileSync(join(src, "Jobs.layer"), `$grp GenericEntity {\n${ent("Pad_A", "AAAAAAAAAAAAAAA1")}${ent("Pad_B", "BBBBBBBBBBBBBBB2")}}\n`);
    const got = fitMod.sourceComponent({ source: { file: "Jobs.layer" } }, { name: "Pad_B", prefab: null }, { component: "ActionsManagerComponent", set: {}, blocks: ["additionalActions"] }, src);
    check(got?.guid === "BBBBBBBBBBBBBBB2", `a prefab-less row took the wrong source entity: ${JSON.stringify(got)}`);
  } finally {
    rmSync(src, { recursive: true, force: true });
  }
}

// ---- the verify steps: the audit is scoped to the slot's layer and its world; `look place:` replaces a bare x,z; nothing pins a machine
{
  const steps = fitMod.verifySteps("sample-square", "shop", "Place_sample-square_shop.layer");
  const audit = steps.find(([n]) => n === "audit")?.[1] ?? [];
  check(audit.includes("--world") && audit[audit.indexOf("--world") + 1] === "MainWorld" && audit[audit.indexOf("--layer") + 1] === "Place_sample-square_shop.layer", `the audit is not scoped to the slot's layer on MainWorld: ${audit.join(" ")}`);
  check(audit.includes("--hard-layer"), "the slot's layer is not the hard layer of its audit");
  const looks = steps.filter(([n]) => n.startsWith("look")).map(([, a]) => a);
  check(looks.length === 2 && looks.every((a) => a[1] === "place:sample-square/shop"), `look does not use place:<place>/<slot>: ${JSON.stringify(looks)}`);
  check(looks.some((a) => a.join(" ").endsWith("--interior auto")), "the interior look lacks --interior auto");
  check(!steps.some(([, a]) => a.some((x) => x === "--local" || x === "--machine" || x === "--remote")), "a verify step pins a machine");
  check(fitMod.verifySteps("p", "s", "L.layer", { "no-audit": true, "no-look": true }).length === 0, "--no-audit --no-look still ran a step");
}

// ---- a stacked follow-up branch (ws/town-draft-<place>-<slot>-<word>) is not blocked by the draft it builds on, only by others (#3101)
{
  const { claimOfBase, isIntegrationBranch } = fitMod;
  const claim = (where, slot = "cafe") => ({ place: "saint-philippe", slot, where });
  const stacked = { branch: "ws/town-draft-saint-philippe-cafe-shop", place: "saint-philippe", slot: "cafe" };
  check(claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)"), stacked), "the base draft's open PR claim blocked its stacked follow-up");
  check(claimOfBase(claim("worktree Life-Framework-ws-town-draft-saint-philippe-cafe"), stacked), "the base draft's worktree claim blocked its stacked follow-up");
  check(!claimOfBase(claim("open PR #3099 (ws/town-draft-saint-philippe-cafe-other)"), stacked), "an unrelated PR's claim on the slot was let through");
  check(!claimOfBase(claim("origin/main"), stacked), "a claim on origin/main was let through (that is --refit's job)");
  check(!claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)", "bank"), stacked), "another slot's claim was let through");
  check(!claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)"), { ...stacked, branch: "ws/town-draft-saint-philippe-cafe" }), "the draft's own branch counted as stacked on itself");
  check(isIntegrationBranch("ws/island-integration") && isIntegrationBranch("ws/island-integration-2") && !isIntegrationBranch("ws/town-draft-saint-philippe-cafe") && !isIntegrationBranch(undefined), "isIntegrationBranch answers wrong");

  // planFit end to end: the open base draft's PR claim holds the same building and slot.
  const baseClaim = { schema: 1, place: "sample-square", slot: "shop", building: "b03", layer: "x.layer", kit: "k" };
  const basePr = (cmd, args) => {
    if (cmd === "gh" && args[0] === "pr") return { status: 0, stdout: JSON.stringify([{ number: 3016, headRefName: "ws/town-draft-sample-square-shop", headRefOid: "abc", files: [{ path: "tools/town/claims/sample-square-shop.json" }] }]), stderr: "" };
    if (cmd === "gh" && args[0] === "api") return { status: 0, stdout: JSON.stringify(baseClaim), stderr: "" };
    return noGit(cmd, args);
  };
  const plain = fitMod.planFit({ ...base, branch: "ws/town-draft-sample-square-bar" }, ctx(basePr));
  check(!plain.ok && /already claimed/.test((plain.errors || []).join(" ")), "a branch that is not stacked on the draft fitted a slot an open PR holds");
  const suffixed = fitMod.planFit({ ...base, branch: "ws/town-draft-sample-square-shop-extra" }, ctx(basePr));
  check(suffixed.ok, `a -suffix branch was refused its base draft's own slot: ${(suffixed.errors || []).join("; ")}`);
  const otherPr = (cmd, args) => (cmd === "gh" && args[0] === "pr" ? { status: 0, stdout: JSON.stringify([{ number: 3017, headRefName: "ws/town-draft-sample-square-shop-rival", headRefOid: "abc", files: [{ path: "tools/town/claims/sample-square-shop.json" }] }]), stderr: "" } : basePr(cmd, args));
  const rival = fitMod.planFit({ ...base, branch: "ws/town-draft-sample-square-shop-extra" }, ctx(otherPr));
  check(!rival.ok && /already claimed/.test((rival.errors || []).join(" ")), "a -suffix branch fitted a slot a rival's PR holds");

  // an integration worktree's copy of the claim is no claim; a real sibling worktree's still is
  const claimDir = scratchDir("lf-fit-wt-");
  try {
    const mk = (name, branch) => {
      const dir = join(claimDir, name, "tools", "town", "claims");
      mkdirSync(dir, { recursive: true });
      writeFileSync(join(dir, "sample-square-shop.json"), JSON.stringify(baseClaim));
      return `worktree ${join(claimDir, name)}\nbranch refs/heads/${branch}\n`;
    };
    const porcelain = (...blocks) => (cmd, args) => (cmd === "git" && args[0] === "worktree" ? { status: 0, stdout: blocks.join("\n") + "\n", stderr: "" } : noGit(cmd, args));
    const viaIntegration = fitMod.planFit(base, ctx(porcelain(mk("integ", "ws/island-integration"))));
    check(viaIntegration.ok, `an integration worktree's claim copy blocked a fit: ${(viaIntegration.errors || []).join("; ")}`);
    // the shared look viewer holds a copy of the claim after every `look place:<town>/<slot>`: not a rival, with or without --refit
    check(fitMod.isLookViewerWorktree("D:\\LF\\worktrees\\Life-Framework-look-viewer") && fitMod.isLookViewerWorktree("/x/Life-Framework-look-viewer/") && !fitMod.isLookViewerWorktree("/x/Life-Framework-ws-look-viewer-claims") && !fitMod.isLookViewerWorktree(undefined), "isLookViewerWorktree answers wrong");
    for (const refitFlag of [false, true]) {
      const viaViewer = fitMod.planFit({ ...base, refit: refitFlag }, ctx(porcelain(mk("Life-Framework-look-viewer", "ws/town-draft-sample-square-shop"))));
      check(viaViewer.ok, `the look viewer's claim copy blocked a fit (refit ${refitFlag}): ${(viaViewer.errors || []).join("; ")}`);
    }
    const viaSibling = fitMod.planFit(base, ctx(porcelain(mk("sib", "ws/town-draft-sample-square-shop-rival"))));
    check(!viaSibling.ok && /already claimed/.test((viaSibling.errors || []).join(" ")), "a real sibling worktree's claim no longer blocks a fit");
  } finally {
    rmSync(claimDir, { recursive: true, force: true });
  }
}

// ---- dry writes nothing
const out = scratchDir("lf-fit-");
try {
  const code = await fitMod.main(["sample-square", "shop", "--dry", "--no-fetch", "--dossier", join(FIX, "map-dossier.json"), "--mapping", join(FIX, "fit-mapping.json"), "--template-file", join(FIX, "fit-template.json"), "--kits-dir", FIX, "--out-dir", out], { root: ROOT, run: noGit });
  check(code === 0, `fit --dry exited ${code}`);
  check(readdirSync(out).length === 0, "fit --dry wrote files");
} finally {
  rmSync(out, { recursive: true, force: true });
}

// A stacked follow-up branch (ws/town-draft-<place>-<slot>-<word>) is not blocked by the draft it builds on, only by others.
{
  const { claimOfBase } = fitMod;
  const claim = (where, slot = "cafe") => ({ place: "saint-philippe", slot, where });
  const stacked = { branch: "ws/town-draft-saint-philippe-cafe-shop", place: "saint-philippe", slot: "cafe" };
  check(claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)"), stacked), "the base draft's open PR claim blocked its stacked follow-up");
  check(claimOfBase(claim("worktree Life-Framework-ws-town-draft-saint-philippe-cafe"), stacked), "the base draft's worktree claim blocked its stacked follow-up");
  check(!claimOfBase(claim("open PR #3099 (ws/town-draft-saint-philippe-cafe-other)"), stacked), "an unrelated PR's claim on the slot was let through");
  check(!claimOfBase(claim("origin/main"), stacked), "a claim on origin/main was let through (that is --refit's job)");
  check(!claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)", "bank"), { ...stacked, slot: "bank" }), "a branch with no '-<word>' tail counted as stacked");
  check(!claimOfBase(claim("open PR #3016 (ws/town-draft-saint-philippe-cafe)"), { ...stacked, branch: "ws/town-draft-saint-philippe-cafe" }), "the draft's own branch counted as stacked on itself");
}

// A sibling worktree's untouched copy of main's claim file is not a rival under --refit (#3516); an edited copy still is.
{
  const { claimBody } = fitMod;
  const main = { place: "saint-philippe", slot: "supermarket", rows: 4, where: "origin/main", file: "tools/town/claims/saint-philippe-supermarket.json" };
  const copy = { rows: 4, slot: "supermarket", place: "saint-philippe", where: "worktree Life-Framework-ws-other", file: "tools/town/claims/saint-philippe-supermarket.json" };
  check(claimBody(main) === claimBody(copy), "a worktree's copy of main's claim, keys in another order, did not compare equal");
  check(claimBody(main) !== claimBody({ ...copy, rows: 5 }), "a worktree's edited claim compared equal to main's");
}

// A worktree cut from an older main holds an older version of main's claim file: its blob is in main's history for that file (#3566).
// red-proof: 2026-11-19, `town fit saint-philippe police --refit` printed "town-fit fail ... 96 problem(s)", one REFUSE per sibling worktree whose claim had 56 rows where main's has 57.
{
  const fakeExec = (cmd, args) => {
    if (args[0] === "log") return { status: 0, stdout: "c2\nc1\n" };
    if (args[0] === "rev-parse") return { status: 0, stdout: args[1].startsWith("c2") ? "blobNew\n" : "blobOld\n" };
    return { status: 1, stdout: "" };
  };
  const blobs = fitMod.mainClaimBlobs(fakeExec, "tools/town/claims/x.json");
  check(blobs.has("blobOld") && blobs.has("blobNew") && !blobs.has("blobEdited"), "main's claim-file history was not read as a set of blobs");
  check(fitMod.mainClaimBlobs(() => ({ status: 1, stdout: "" }), "x").size === 0, "a failed git log did not give an empty set");
  // red-proof: 2026-12-04, `town fit saint-philippe general-store --refit` printed 13 REFUSE lines: a plain `git log -- <file>` hid the claim blob a merge brought in.
  let logArgs = [];
  fitMod.mainClaimBlobs((cmd, args) => { if (args[0] === "log") logArgs = args; return { status: 1, stdout: "" }; }, "x");
  check(logArgs.includes("--full-history"), "the claim-file history was read without --full-history, so side-branch versions were missed");
}

// ---- a hostless plot (#3666): a lake, a pond or a field has no building; the kit stands on a dossier plot's open ground
{
  const p1 = dossier.freePlots.plots.find((p) => p.id === "p1");
  const hostless = { ...mapping, slots: { ...mapping.slots, shop: { plot: "p1", hostless: true, why: ["fixture"] } } };
  const hp = fitMod.planFit({ ...base, mapping: hostless }, ctx());
  check(hp.ok, `a hostless plot slot did not plan: ${(hp.errors || []).join("; ")}`);
  check(hp.claim?.plot === "p1" && hp.claim.hostless === true && !hp.claim.building && hp.claim.destruction?.mode === "none", `the hostless claim is ${JSON.stringify(hp.claim)}`);
  check(!/LF_FittedBuildingComponent|SCR_DestructionMultiPhaseComponent/.test(hp.layerText || ""), "a hostless slot wrote a building hook or a building");
  check(hp.anchor?.x === p1.x && hp.anchor?.z === p1.z && hp.anchor?.yaw === 0, `the hostless anchor is ${JSON.stringify(hp.anchor)}: it must be the plot's own centre, unturned`);
  check(/m_sKind "StoreCounter"/.test(hp.layerText || ""), "a hostless slot lost its place marker");
  // On a lake: refused. Off it: planned.
  const wetDossier = { ...dossier, water: { bodies: [{ id: "w1", name: "Lake_Fixture", outline: [[p1.x - 10, p1.z - 10], [p1.x + 10, p1.z - 10], [p1.x + 10, p1.z + 10], [p1.x - 10, p1.z + 10]] }] } };
  const wet = fitMod.planFit({ ...base, dossier: wetDossier, mapping: hostless }, ctx());
  check(!wet.ok && /lies on the water w1/.test((wet.errors || []).join(" ")), "a hostless plot on a lake was not refused");
  // The same plot needs no prefab in the mapping check; an ordinary plot entry still does.
  const mapMod = await import(pathToFileURL(join(ROOT, "tools", "town", "map.mjs")).href);
  const probs = mapMod.checkMapping(hostless, dossier, template);
  check(!probs.some((p) => /needs a prefab/.test(p)), `a hostless plot was asked for a prefab: ${probs.join("; ")}`);
  const noPre = mapMod.checkMapping({ ...mapping, slots: { ...mapping.slots, shop: { plot: "p1", why: ["fixture"] } } }, dossier, template);
  check(noPre.some((p) => /needs a prefab/.test(p)), "a plain plot entry with no prefab was accepted");
  // An open-ground row rests on the probed terrain, with no host shell to seat on.
  const tk = JSON.parse(JSON.stringify(kit));
  tk.rows[0].mount = "terrain";
  const seated = await fitMod.planFitSeated({ ...base, kits: { "fit-kit": tk }, mapping: hostless }, { ...ctx(), shell: { shell: async () => null }, terrain: { at: () => 77.5 } });
  check(seated.ok && seated.terrainPoints.length === 1 && seated.rows[0].coords[1] === 77.5, `a hostless terrain row did not take the probed height (${JSON.stringify(seated.rows?.[0]?.coords)})`);
}

// ---- `{slot}` in a kit row's set value is the slot's id (BB-13 #5328: the extraction marker's place id is the slot id)
{
  const tk = JSON.parse(JSON.stringify(kit));
  tk.rows[0].config = [...(tk.rows[0].config ?? []), { component: "LF_PlaceComponent", guid: "5C17B3A1E4D8F20A", set: { m_sId: '"{slot}"' }, blocks: [] }];
  const sp = fitMod.planFit({ ...base, kits: { "fit-kit": tk } }, ctx());
  check(sp.ok && /m_sId "shop"/.test(sp.layerText || "") && !/\{slot\}/.test(sp.layerText || ""), `a {slot} set value did not become the slot id (${(sp.errors || []).join("; ")})`);
}

// ---- `{place}` in a set value is the place id (#5720: the supply-drop pallet's id is `<place>_<slot>`, one kit for lighthouse, highstone, ...)
{
  const tk = JSON.parse(JSON.stringify(kit));
  tk.rows[0].config = [...(tk.rows[0].config ?? []), { component: "LF_PlaceComponent", guid: "5C17B3A1E4D8F20A", set: { m_sId: '"{place}_{slot}"' }, blocks: [] }];
  const sp = fitMod.planFit({ ...base, kits: { "fit-kit": tk } }, ctx());
  check(sp.ok && /m_sId "sample-square_shop"/.test(sp.layerText || "") && !/\{place\}/.test(sp.layerText || ""), `a {place} set value did not become the place id (${(sp.errors || []).join("; ")})`);
}

// ---- a per-host kit: the mapping entry's `kit` replaces the template's (#4444, the Levie bar's house is not Chotain's)
{
  const mapMod = await import(pathToFileURL(join(ROOT, "tools", "town", "map.mjs")).href);
  const variant = { ...kit, kit: "fit-kit-variant" };
  const withKit = { ...mapping, slots: { ...mapping.slots, shop: { ...mapping.slots.shop, kit: "fit-kit-variant" } } };
  check(fitMod.kitNameOf({ id: "shop", kit: "fit-kit" }, withKit.slots.shop) === "fit-kit-variant" && fitMod.kitNameOf({ id: "shop", kit: "fit-kit" }, mapping.slots.shop) === "fit-kit", "kitNameOf ignored the mapping entry's kit, or changed an entry with none");
  const pv = fitMod.planFit({ ...base, mapping: withKit, kits: { "fit-kit": kit, "fit-kit-variant": variant } }, ctx());
  check(pv.ok && pv.claim.kit === "fit-kit-variant", `a mapping entry's kit was not used (${(pv.errors || []).join("; ")} / claim kit ${pv.claim?.kit})`);
  const miss = fitMod.planFit({ ...base, mapping: withKit, kits: { "fit-kit": kit } }, ctx());
  check(!miss.ok && (miss.errors || []).some((e) => /kit 'fit-kit-variant'/.test(e)), "a mapping kit with no file was not refused by name");
  check(!mapMod.checkMapping(withKit, dossier, template).some((p) => /"kit"/.test(p)), "a plain mapping kit name was refused");
  const badKit = { ...mapping, slots: { ...mapping.slots, shop: { ...mapping.slots.shop, kit: "../x" } } };
  check(mapMod.checkMapping(badKit, dossier, template).some((p) => /"kit" must be a plain kit name/.test(p)), "a kit name with a path was accepted");
}

// ---- a rewrite never deletes a layer row in silence (#6121: a refit lost the mine's whistles, bed and siren)
{
  const { lostRows, layerEntities } = fitMod;
  const now = 'GenericEntity Fit_p_s_Place {\n coords 0 0 0\n}\nGenericEntity Fit_p_s_lamp : "{AAAAAAAAAAAAAAA1}Prefabs/Lamp.et" {\n coords 1 2 3\n}\nGenericEntity Fit_p_s_bench : "{BBBBBBBBBBBBBBB2}Prefabs/Bench.et" {\n coords 4 5 6\n}\n';
  const old = `${now}GenericEntity Fit_p_s_whistle : "{CCCCCCCCCCCCCCC3}Prefabs/Emitter.et" {\n components {\n  X "{DDDDDDDDDDDDDDD4}" {\n   m_f 1\n  }\n }\n coords 7 8 9\n}\nGenericEntity Fit_p_s_Place_Radio {\n coords 0 0 0\n}\nGenericEntity Mapper_p_s_M1 : "{BBBBBBBBBBBBBBB2}Prefabs/Bench.et" {\n coords 4 5 6.01\n}\nGenericEntity Fit_p_s_sign :"{EEEEEEEEEEEEEEE5}Prefabs/Sign.et" {\n coords 1 1 1\n}\n`;
  const names = layerEntities(old).map((e) => e.name);
  check(names.includes("Fit_p_s_sign") && names.length === 7 && !names.some((n) => /unnamed/.test(n)), `a layer row was misread (a \`:"\` with no space is still named): ${names.join(", ")}`);
  const lost = lostRows(old, now, { place: "p", slotId: "s" });
  check(lost.some((r) => r.id === "whistle"), "a hand row the kit lacks was not reported as lost");
  check(lost.some((r) => r.id === "sign"), "a hand row written `Name :\"{GUID}...\"` was not reported as lost");
  check(!lost.some((r) => r.id === "Place_Radio"), "a place marker the fit makes was reported as a lost row");
  check(!lost.some((r) => r.name === "Mapper_p_s_M1"), "a Mapper prop the kit now holds on the same spot was reported as lost");
  check(lostRows(old, now, { place: "p", slotId: "s", drop: ["whistle", "sign"] }).length === 0, "--drop-rows did not let named rows go");
  check(lostRows(now, now, { place: "p", slotId: "s" }).length === 0, "an unchanged layer reported lost rows");

  // end to end: a fit over a layer with a hand row refuses and leaves the file alone; --drop-rows writes it
  const dir = scratchDir("lf-fit-lost-");
  try {
    const args = ["sample-square", "shop", "--no-fetch", "--no-audit", "--no-look", "--dossier", join(FIX, "map-dossier.json"), "--mapping", join(FIX, "fit-mapping.json"), "--template-file", join(FIX, "fit-template.json"), "--kits-dir", FIX, "--out-dir", dir];
    const planned = fitMod.planFit(base, ctx());
    const layerFile = join(dir, planned.layerName);
    const hand = 'GenericEntity Fit_sample_square_shop_siren : "{7CEDFBCC105CECFF}Prefabs/Atmosphere/LF_SirenShift.et" {\n coords 1 2 3\n}\n';
    writeFileSync(layerFile, planned.layerText + hand);
    const quiet = console.log;
    const said = [];
    console.log = (...a) => said.push(a.join(" "));
    let code, code2;
    try {
      code = await fitMod.main([...args, "--refit"], { root: ROOT, run: noGit, shell: { shell: async () => null } });
      code2 = await fitMod.main([...args, "--refit", "--drop-rows", "siren"], { root: ROOT, run: noGit, shell: { shell: async () => null } });
    } finally {
      console.log = quiet;
    }
    check(code === 1 && said.some((l) => /REFUSE .*Fit_sample_square_shop_siren.*Move it into the kit as row "siren"/.test(l)), `a refit over a hand row did not refuse with its name (exit ${code}): ${said.filter((l) => /REFUSE|SUMMARY/.test(l)).join(" | ")}`);
    check(code2 === 0 && !readFileSync(layerFile, "utf8").includes("_siren"), `--drop-rows siren did not write the layer without it (exit ${code2})`);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

// ---- `--check` on a hostless plot judges the rows on the probed ground (#6121: it failed with "0 problem(s)" on every one)
{
  const dir = scratchDir("lf-fit-hostless-check-");
  try {
    const hostless = { ...mapping, slots: { ...mapping.slots, shop: { plot: "p1", hostless: true, why: ["fixture"] } } };
    const mapFile = join(dir, "mapping.json");
    writeFileSync(mapFile, JSON.stringify(hostless));
    const args = ["sample-square", "shop", "--check", "--dossier", join(FIX, "map-dossier.json"), "--mapping", mapFile, "--template-file", join(FIX, "fit-template.json"), "--kits-dir", FIX, "--out-dir", dir];
    const hp = fitMod.planFit({ ...base, mapping: hostless }, ctx());
    const quiet = console.log;
    const said = [];
    console.log = (...a) => said.push(a.join(" "));
    let bare, onDisk, moved, hand;
    try {
      bare = await fitMod.main(args, { root: ROOT, run: noGit, shell: { shell: async () => null } });
      writeFileSync(join(dir, hp.layerName), `${hp.layerText}GenericEntity Fit_sample_square_shop_whistle : "{A8568D2A6C46B864}Prefabs/Atmosphere/LF_AmbientEmitter.et" {\n coords 1 2 3\n}\n`);
      hand = await fitMod.main(args, { root: ROOT, run: noGit, shell: { shell: async () => null } });
      writeFileSync(join(dir, hp.layerName), hp.layerText);
      onDisk = await fitMod.main(args, { root: ROOT, run: noGit, shell: { shell: async () => null } });
      writeFileSync(join(dir, hp.layerName), hp.layerText.replace(/^( coords )([\d.-]+)/m, (m, a, x) => `${a}${Number(x) + 3}`));
      moved = await fitMod.main(args, { root: ROOT, run: noGit, shell: { shell: async () => null } });
    } finally {
      console.log = quiet;
    }
    check(bare === 0 && onDisk === 0, `--check failed a sound hostless plot (no layer: exit ${bare}, layer on disk: exit ${onDisk}): ${said.filter((l) => /REFUSE|SUMMARY/.test(l)).join(" | ")}`);
    check(said.some((l) => /^SUMMARY town-fit check ok sample-square\.shop: hostless/.test(l)), "--check on a hostless plot did not say it judged the rows on the ground");
    check(hand === 1 && said.some((l) => /^REFUSE .*Fit_sample_square_shop_whistle/.test(l)), `--check passed a layer with a row the kit lacks (exit ${hand})`);
    check(moved === 0 && said.some((l) => /hostless, \d+ row\(s\), [1-9]\d* to correct/.test(l)), "--check on a hostless plot did not report a row moved on disk as a correction");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

console.log(failed ? `SUMMARY town-fit-selftest fail ${failed}` : "SUMMARY town-fit-selftest ok");
process.exit(failed ? 1 : 0);
