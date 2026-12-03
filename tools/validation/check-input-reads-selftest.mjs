// Proves the economy input mapping: a check that reads pack data declares it, and a header may wrap onto continuation lines.
// inputs: tools/lib/input-reads.mjs, tools/lib/validate-incremental.mjs, tools/validation/economy-*-selftest.mjs
//
// Covers the 2026-12-03 gap (PR #6509 store safe in Place_levie_shop.layer, #6519 Montignac pub: main's validate went red in
// economy-limits-selftest and economy-crime-selftest after a green PR): the economy checks did not list the main-world
// layers or the pack confs their libs read, and a wrapped `inputs:` header lost every line after the first.
//
// red-proof: 2026-12-03 with parseInputs reading only the first header line it printed FAIL "a wrapped header keeps its
// continuation lines (got ["a/*.c"])", "a .ps1 header wraps too" and "economy-crime-selftest re-runs when a main-world layer
// changes"; with the seven economy headers at their old text it printed 6 FAIL lines, among them "economy-limits-selftest re-runs
// when a main-world layer changes"; restored, it prints "check-input-reads-selftest: OK".
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { ECONOMY_OWNER, covers, undeclaredReads, watchedLiterals } from "../lib/input-reads.mjs";
import { globToRegExp, parseInputs } from "../lib/validate-incremental.mjs";
import { releaseScratch, scratchDir } from "../lib/scratch.mjs";

const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };
const here = dirname(fileURLToPath(import.meta.url));
const real = join(here, "..", "..").split("\\").join("/");

// 1. A wrapped header keeps its continuation lines; a header that does not end in a comma stops.
const wrapped = "// x\n// inputs: a/*.c,\n//         b/*.layer, c.md,\n//         d.json\n// red-proof: e.f\n";
expect(JSON.stringify(parseInputs(wrapped)) === '["a/*.c","b/*.layer","c.md","d.json"]', `a wrapped header keeps its continuation lines (got ${JSON.stringify(parseInputs(wrapped))})`);
expect(JSON.stringify(parseInputs("// inputs: a.c, b.c\n// red-proof: x, y,\n")) === '["a.c","b.c"]', "a header ending without a comma does not swallow the next comment");
expect(JSON.stringify(parseInputs("# inputs: a.c,\n# b.c\n")) === '["a.c","b.c"]', "a .ps1 header wraps too");
expect(JSON.stringify(parseInputs("// inputs: a.c,\n\n// not me\n")) === '["a.c"]', "a blank line ends a wrapped header");

// 2. Path literals and glob coverage.
const text = 'const A = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";\nconst B = "addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_X.conf";\nconst C = "addons/LF_Everon1989/Configs/Jobs/x.conf";\nconst D = `addons/${p}/Configs/Market`;\n';
expect(JSON.stringify(watchedLiterals(text)) === JSON.stringify(["addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_X.conf", "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers"]), `watched literals are the layers dir and the Market conf (got ${JSON.stringify(watchedLiterals(text))})`);
expect(covers(["addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer"], "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers"), "a *.layer glob covers the layers folder");
expect(!covers(["addons/LF_Everon1989/Configs/Market/LF_Market_Everon1989.conf"], "addons/LF_Everon1989/Configs/Market"), "one named conf does not cover the whole Market folder");
expect(!covers([], "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers"), "no glob covers nothing");

// 3. A scratch economy check: reported without the glob, clean with it (also when the header wraps).
const root = scratchDir("lf-input-reads-");
try {
  const put = (rel, body) => { mkdirSync(dirname(join(root, rel)), { recursive: true }); writeFileSync(join(root, rel), body); };
  put("tools/lib/economy-x.mjs", 'export const LAYERS = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";\n');
  const check = (header) => `// check\n${header}\nimport "../lib/economy-x.mjs";\n`;
  put("tools/validation/economy-x-selftest.mjs", check("// inputs: tools/lib/economy-x.mjs"));
  const bad = undeclaredReads(root, "tools/validation/economy-x-selftest.mjs");
  expect(bad.length === 1 && bad[0].literal.endsWith("MainWorld_Layers") && bad[0].file === "tools/lib/economy-x.mjs", `a check reading the layers with no glob is reported (got ${JSON.stringify(bad)})`);
  put("tools/validation/economy-x-selftest.mjs", check("// inputs: tools/lib/economy-x.mjs,\n//   addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer"));
  expect(undeclaredReads(root, "tools/validation/economy-x-selftest.mjs").length === 0, "the same check declaring the layers on a wrapped header is clean");
  put("tools/validation/other-selftest.mjs", '// c\n// inputs: tools/lib/other.mjs\nimport "../lib/other.mjs";\n');
  put("tools/lib/other.mjs", 'export const LAYERS = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";\n');
  expect(undeclaredReads(root, "tools/validation/other-selftest.mjs").length === 0, "a non-economy check is not held to the economy rule");
  put("tools/validation/economy-y-selftest.mjs", '// c\n// inputs: always\nimport "../lib/economy-x.mjs";\n');
  expect(undeclaredReads(root, "tools/validation/economy-y-selftest.mjs").length === 0, "an `always` check reads everything it needs");
} finally {
  releaseScratch(root);
}

// 4. The real tree: the economy checks re-run when a layer or a pack conf changes.
const layer = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Place_levie_shop.layer";
for (const name of ["economy-limits-selftest", "economy-crime-selftest", "economy-crime-reserve-selftest", "economy-ladder-selftest"]) {
  const globs = parseInputs(readFileSync(join(real, `tools/validation/${name}.mjs`), "utf8")) ?? [];
  expect(globs.some((g) => globToRegExp(g).test(layer)), `${name} re-runs when a main-world layer changes`);
  expect(globs.some((g) => globToRegExp(g).test("addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Bars_Everon1989.conf")), `${name} re-runs when a pack buyer conf changes`);
}
expect(ECONOMY_OWNER.test("tools/lib/economy-limits.mjs") && !ECONOMY_OWNER.test("tools/lib/scratch.mjs"), "the owner pattern names the economy libs only");

if (fails.length) {
  console.log(fails.join("\n"));
  process.exit(1);
}
console.log("check-input-reads-selftest: OK");
