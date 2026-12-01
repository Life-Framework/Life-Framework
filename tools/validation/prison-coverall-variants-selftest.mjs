// Proves the numbered prison coveralls agree with each other (#5662): the booking number a prisoner reads is the
// number printed on the chest of the coverall they wear, so every link between the spec's list, the paint layer,
// the texture, the material, the child prefab and the pack conf has to name the same number. The in-game pack test
// (LF_Test_EveronPrisonCoverall) reads the number from the prefab and its file name; this one proves the file name,
// the printed texture and the conf list are one set. No game, no Blender, no Workbench: it runs in CI.
// inputs: tools/assets/prison-coverall/**, addons/LF_Everon1989/Prefabs/Characters/Uniforms/LF/**, addons/LF_Everon1989/Assets/Characters/Uniforms/LF/PrisonCoverall/**, addons/LF_Everon1989/Configs/Police/**
// red-proof: 2026-12-01, one edit per line, each restored after its FAIL was seen:
//   PrisonCoverall_4471.et saying m_iPrintedNumber 4472           -> FAIL 4471: the prefab prints 4472, its name says 4471
//   the pack conf dropping the 4471 variant                      -> FAIL the pack conf lists the variant prefabs
//   spec.json naming 4471 twice                                  -> FAIL variant ids are unique
import { existsSync, readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { readGuid } from "../assets/pipeline/meta.mjs";
import { variantPrefab, variantPrefabPath } from "../assets/prison-coverall/variants.mjs";
import { paint } from "../assets/prison-coverall/paint.mjs";
import { scratchDir } from "../lib/scratch.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const PACK = join(ROOT, "addons", "LF_Everon1989");
const TOOL = join(ROOT, "tools", "assets", "prison-coverall");
const DATA = "Assets/Characters/Uniforms/LF/PrisonCoverall/Data";

export async function main() {
  let failed = 0;
  const ok = (cond, what) => { if (!cond) { failed++; console.log(`FAIL  ${what}`); } };

  const spec = JSON.parse(readFileSync(join(TOOL, "spec.json"), "utf8"));
  const ids = (spec.variants || []).map((v) => v.id);
  ok(ids.length >= 10 && ids.length <= 20, `the spec lists 10 to 20 numbered variants (${ids.length})`);
  ok(new Set(ids).size === ids.length, "variant ids are unique");
  ok(ids.every((id) => /^[1-9][0-9]{3}$/.test(id)), "every booking number is four digits");
  ok((spec.variants || []).every((v) => v.paint === `lettering-${v.id}.png`), "each variant's paint layer is lettering-<number>.png");

  const conf = readFileSync(join(PACK, "Configs", "Police", "LF_PrisonProperty_Everon1989.conf"), "utf8");
  const listed = [...conf.matchAll(/"(\{[0-9A-F]{16}\}Prefabs\/Characters\/Uniforms\/LF\/PrisonCoverall_[0-9]+\.et)"/g)].map((m) => m[1]);
  const base = readFileSync(join(PACK, "Prefabs", "Characters", "Uniforms", "LF", "PrisonCoverall.et"), "utf8");
  ok(!/m_iPrintedNumber/.test(base), "the plain coverall prints no number (the booking stamps it)");

  const scratch = scratchDir("lf-prison-variants-");
  const wantList = [];
  for (const id of ids) {
    const res = variantPrefabPath(id);
    const file = join(PACK, res);
    ok(existsSync(file), `${id}: the variant prefab ${res} exists`);
    if (!existsSync(file)) continue;
    const text = readFileSync(file, "utf8");
    const printed = Number((text.match(/m_iPrintedNumber (\d+)/) || [])[1]);
    ok(printed === Number(id), `${id}: the prefab prints ${printed}, its name says ${id}`);
    const guid = readGuid(file + ".meta");
    ok(!!guid, `${id}: the prefab has a .meta GUID`);
    wantList.push(`{${guid}}${res}`);

    const emat = `${DATA}/PrisonCoverall_Worn_${id}.emat`;
    const ematGuid = readGuid(join(PACK, emat + ".meta"));
    ok(existsSync(join(PACK, emat)) && !!ematGuid, `${id}: the variant material exists`);
    ok(text === variantPrefab(id, `{${ematGuid}}${emat}`), `${id}: the prefab is what variants.mjs writes (its material is the variant's)`);
    const matText = existsSync(join(PACK, emat)) ? readFileSync(join(PACK, emat), "utf8") : "";
    const texture = `${DATA}/PrisonCoverall_Worn_${id}_BCR.edds`;
    const textureGuid = readGuid(join(PACK, texture + ".meta"));
    ok(existsSync(join(PACK, texture)) && !!textureGuid, `${id}: the chest texture exists`);
    ok(matText.includes(`"{${textureGuid}}${texture}"`), `${id}: the material names the ${id} texture and no other`);

    // The paint layer that made the texture still reproduces from paint.mjs, byte for byte.
    const png = join(TOOL, `lettering-${id}.png`);
    ok(existsSync(png), `${id}: lettering-${id}.png exists`);
    if (existsSync(png)) {
      const out = join(scratch, `lettering-${id}.png`);
      paint(id).save(out);
      ok(readFileSync(out).equals(readFileSync(png)), `${id}: lettering-${id}.png is what paint.mjs writes for ${id}`);
    }
  }
  ok(wantList.length === listed.length && wantList.every((r) => listed.includes(r)), `the pack conf lists the variant prefabs (${listed.length} listed, ${wantList.length} expected)`);

  // paint.mjs prints a chest number only when it is given one.
  const plain = join(scratch, "plain.png");
  paint().save(plain);
  ok(readFileSync(plain).equals(readFileSync(join(TOOL, "lettering.png"))), "the base lettering.png has no chest number");
  let threw = "";
  try { paint("12"); } catch (e) { threw = e.message; }
  ok(/four digits/.test(threw), "a booking number must be four digits");

  if (failed) {
    console.log(`prison-coverall-variants-selftest: FAILED (${failed})`);
    return 1;
  }
  console.log("prison-coverall-variants-selftest: OK");
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) process.exit(await main());
