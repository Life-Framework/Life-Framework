// An economy check must declare the pack data its libs read (incremental validate skips it otherwise).
// inputs: tools/validation/*.mjs, tools/lib/*.mjs, tools/commands/economy.mjs
//
// 2026-12-03: PR #6509 added a robbable store safe to the Levie shop layer and #6519 changed the Montignac pub; both
// passed GitHub's validate and turned main red in economy-limits-selftest and economy-crime-selftest, because the first
// never listed the main-world layers it counts store safes in and the second's wrapped `inputs:` header lost its
// continuation lines. tools/lib/input-reads.mjs reads the path literals in the economy libs a check imports (the
// MainWorld layers, the pack Market and Crime confs, the town kits) and this fails each one no declared glob covers.
// Fix by adding the glob to the check's `// inputs:` header (a line ending in "," continues on the next comment line).
//
// red-proof: tools/validation/check-input-reads-selftest.mjs plants a check that counts the main-world layers and
// declares none (it must fail), then the same check declaring the layers (it must pass); on 2026-12-03 this validator
// printed 57 FAIL lines for the unfixed headers of the seven economy selftests (aged, crime, crime-reserve, ladder, limits,
// mining, perks), among them "economy-limits-selftest.mjs: reads the main-world layer folder", and OK
// once their headers listed the data.
import { readdirSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { undeclaredReads } from "../lib/input-reads.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..").split("\\").join("/");
const checks = readdirSync(join(root, "tools/validation")).filter((f) => f.endsWith(".mjs"));
const cache = new Map();
let failed = 0;
for (const f of checks) {
  const rel = `tools/validation/${f}`;
  const seen = new Set();
  for (const { file, literal } of undeclaredReads(root, rel, cache)) {
    if (seen.has(literal)) continue;
    seen.add(literal);
    failed++;
    console.log(`FAIL ${rel}: reads ${literal} (${file}) but no "inputs:" glob covers it; list it in the header`);
  }
}
if (failed) {
  console.log(`validate-check-input-reads: ${failed} undeclared read(s)`);
  process.exit(1);
}
console.log(`validate-check-input-reads: OK (${checks.length} checks)`);
