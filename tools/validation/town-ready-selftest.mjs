// tools/validation/town-ready-selftest.mjs
// inputs: tools/town/ready.mjs, agent-box/proofs/town-reach.mjs, docs/everon/places/saint-philippe/dossier.json
//
// Selftest for tools/town/ready.mjs and agent-box/proofs/town-reach.mjs pure parts (#2207).
// red-proof: 2026-11-17 with verdict() returning [] this printed "FAIL not run counts as not ready: expected 2, got 0" and "a failed check is one problem"; restored, PASS.
import { readFileSync } from "node:fs";
import { switchOffLines, parseReach, verdict } from "../town/ready.mjs";
import { acceptanceMarkers, boardFrontPoint, boardSignPoint, fromOf, lockedBuildings, observerStand, outsideWall, slotTargets, viaOf } from "../../agent-box/proofs/town-reach.mjs";

const fails = [];
const eq = (a, b, what) => { if (JSON.stringify(a) !== JSON.stringify(b)) fails.push(`${what}: expected ${JSON.stringify(b)}, got ${JSON.stringify(a)}`); };

eq(verdict([{ place: "a", check: true, reach: true, switchOff: true }]), [], "a fully green place is ready");
eq(verdict([{ place: "a", check: true, reach: null, switchOff: null }]).length, 2, "not run counts as not ready");
eq(verdict([{ place: "a", check: false, reach: true, switchOff: true }]).length, 1, "a failed check is one problem");
eq(switchOffLines("x\n18:40:40.174 SCRIPT       : [LFDebug:Jail] no JailCell placed on this map: off\ny").length, 1, "the real CheckPlaces line is found");
eq(switchOffLines("[LFDebug:Hideouts] no HideoutDoor or Vault placed on this map: off").length, 1, "a system with two kinds is found");
eq(switchOffLines("[LFDebug:Systems] systems: 70 of 71 on; off: Jail\n[LFDebug:Bank] vault switched off by an admin").length, 0, "other off lines do not count");
eq(parseReach("noise\nTOWNREACH {\"place\":\"p\",\"pass\":true,\"results\":[]}\nPASS").pass, true, "the proof's json line parses");
eq(parseReach("no line"), null, "no line is null");

const d = JSON.parse(readFileSync(new URL("../../docs/everon/places/saint-philippe/dossier.json", import.meta.url), "utf8"));
const m = acceptanceMarkers(d);
if (m.offmap.x < 12800) fails.push(`the off-map marker x ${m.offmap.x} is on the map`);
const dd = Math.hypot(m.from.x - m.reach.x, m.from.z - m.reach.z);
if (dd < 50 || dd > 150) fails.push(`the reachable marker is ${dd} m away, expected 50 to 150`);
const t = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2, entrances: [{ side: "front", x: 5, y: 0, z: 6 }] }, { id: "b2", x: 9, y: 0, z: 9 }], freePlots: [] }, { slots: { arrival: { building: "b1" }, shop: { building: "b2" } } });
eq(t.length, 1, "one target besides arrival");
eq(t[0].from, { x: 5, y: 0, z: 6 }, "arrival uses its front entrance");
eq(t[0].to, { x: 9, y: 0, z: 9 }, "an entrance-less building uses its centre");
// red-proof: a scout dossier holds freePlots as { plots: [...] }; the old `(freePlots ?? []).map` threw on it for every village.
const tp = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2 }], freePlots: { count: 1, plots: [{ id: "p1", x: 20, y: 3, z: 30 }] } }, { slots: { arrival: { building: "b1" }, camp: { plot: "p1" } } });
eq(tp.length, 1, "a plot slot is a target when freePlots is { plots: [...] }");
eq(tp[0].to, { x: 20, y: 3, z: 30 }, "a plot slot uses the plot centre");
// red-proof: 2026-12-04 a scout plot with no y (only `ground`) was walked to at y 0, and the Chotain turf walker stalled; with the old `p.y ?? 0` this printed y 0.
const tg = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2 }], freePlots: { count: 1, plots: [{ id: "p1", x: 20, z: 30, ground: { min: 116.8, max: 119.1 } }] } }, { slots: { arrival: { building: "b1" }, turf: { plot: "p1" } } });
eq(tg[0].to, { x: 20, y: 118, z: 30 }, "a plot with only a ground range is walked to at its ground's middle, not y 0");
// red-proof: a village mapping has no arrival slot; the proof threw "no arrival slot" for all four villages, so it now walks from the board.
const tv = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2 }, { id: "b2", x: 9, y: 0, z: 9 }, { id: "b3", x: 4, y: 0, z: 4 }] }, { slots: { hall: { building: "b3" }, board: { building: "b1" }, pub: { building: "b2" }, turf: {} } });
eq(tv.map((x) => x.slot), ["hall", "pub"], "a village walks from its board to every other slot with a point");
eq(tv[0].from, { x: 1, y: 0, z: 2 }, "the board is the origin");
// red-proof: with no observer the village walker moved 0 m (no AI runs far from every player); the proof now stands the player at the board.
eq(observerStand("chotain", tv), "Fit_chotain_board_sign_town_map", "a village's walks are watched from its board");
// red-proof: Levie's board building b01 has no entrance, so the walk started at the house centre, inside it; it now starts at the sign.
const sign = boardSignPoint("GenericEntity Fit_levie_board_Place {\n coords 7468.6 136.9 4757.9\n}\nGenericEntity Fit_levie_board_sign_town_map : \"{EE587A113AF85FC5}Prefabs/Props/Signs/LF_TownBoard.et\" {\n components {\n }\n coords 7484.895 137.178 4752.584\n angleY 180\n}\n");
eq(sign, { x: 7484.895, y: 137.178, z: 4752.584 }, "the board sign's coords, not the Place marker's");
eq(boardSignPoint("GenericEntity Fit_x_board_Place {\n coords 1 2 3\n}\n"), null, "no sign, no point");
const tb = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2 }, { id: "b2", x: 9, y: 0, z: 9 }] }, { slots: { board: { building: "b1" }, pub: { building: "b2" } } }, sign);
eq(tb[0].from, sign, "a board building with no entrance starts at the sign");
const te = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2, entrances: [{ side: "front", x: 5, y: 0, z: 6 }] }, { id: "b2", x: 9, y: 0, z: 9 }] }, { slots: { board: { building: "b1" }, pub: { building: "b2" } } }, sign);
eq(te[0].from, { x: 5, y: 0, z: 6 }, "a board building with an entrance keeps it (Meaux's sign wedges the walker)");
// red-proof: Tyrone's walker spawned at the locked b01's door and walked 5.3 m, closing 0 m, even to the road 10 m away; Gravette's spawned on the
// sign and moved 0.5 m. Before: from was the entrance (Tyrone) or the sign point (Gravette). Now: a reading spot 2.5 m in front of the sign.
const front = boardFrontPoint("GenericEntity Fit_g_board_sign_town_map : \"{EE587A113AF85FC5}Prefabs/Props/Signs/LF_TownBoard.et\" {\n coords 4109.783 34.099 7811.871\n angleY -146\n}\n");
eq(front, { x: 4108.4, y: 34.099, z: 7809.8 }, "the front point is 2.5 m ahead of the sign along its yaw (toward the road)");
eq(boardFrontPoint("GenericEntity Fit_x_board_Place {\n coords 1 2 3\n}\n"), null, "no sign, no front point");
const tl = slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2, entrances: [{ side: "front", x: 5, y: 0, z: 6 }] }, { id: "b2", x: 9, y: 0, z: 9 }] }, { slots: { board: { building: "b1" }, pub: { building: "b2" } } }, front, lockedBuildings({ buildings: [{ building: "b1", purpose: "c" }, { building: "b2", purpose: "b" }] }));
eq(tl[0].from, { x: front.x, y: front.y, z: front.z }, "a board house locked to players starts at the sign front, not its door");
eq([...lockedBuildings({ buildings: [{ building: "b1", purpose: "a" }, { building: "b2", purpose: "b" }, { building: "b3", purpose: "e" }, { building: "b4", purpose: "d" }] })], ["b1", "b3"], "for sale and locked buildings are locked; slot and civic are not");
eq(slotTargets(d, { slots: { arrival: { building: d.buildings[0].id }, b: { building: d.buildings[1].id } } }, sign)[0].from.x !== sign.x, true, "an arrival origin ignores the board sign");
// red-proof: Figari's hall b02 has no entrance, so the walk aimed at the house centre inside it and the walker stalled 5 m short (#6970); with the old centre fallback `to` printed the centre (5239.7, 62.7, 5351.6).
const hallDossier = { buildings: [{ id: "b1", x: 0, y: 0, z: 0, entrances: [{ side: "front", x: 0, y: 0, z: 0 }] }, { id: "b2", x: 10, y: 5, z: 10, footprint: { corners: [[0, 5], [20, 5], [20, 15], [0, 15]] } }] };
const th = slotTargets(hallDossier, { slots: { arrival: { building: "b1" }, hall: { building: "b2" } } });
eq(th[0].to, { x: 0, y: 5, z: 2.5 }, "an entrance-less building is aimed at 2.5 m outside its wall nearest the start, at its own y");
eq(outsideWall([[0, 5], [20, 5], [20, 15], [0, 15]], { x: 10, z: 0 }, 1), { x: 10, y: 1, z: 2.5 }, "a start straight south of the wall: 2.5 m out from its nearest point");
eq(outsideWall(null, { x: 0, z: 0 }, 0), null, "no outline, no outside point (the centre stands)");
eq(slotTargets({ buildings: [{ id: "b1", x: 1, y: 0, z: 2, entrances: [{ side: "front", x: 5, y: 0, z: 6 }] }, { id: "b2", x: 9, y: 0, z: 9 }] }, { slots: { arrival: { building: "b1" }, shop: { building: "b2" } } })[0].to, { x: 9, y: 0, z: 9 }, "no outline keeps the centre");
// red-proof: Figari's turf walk went NW into a pocket of house walls and stalled 17 m into 71 (#6971); without viaOf the walk had no waypoint and printed the stall.
const reachFile = JSON.parse(readFileSync(new URL("../../docs/everon/places/figari/reach.json", import.meta.url), "utf8"));
eq(viaOf(reachFile, "turf").length, 2, "Figari's turf walk goes through two road waypoints");
eq(viaOf({ turf: { via: [{ x: 1, y: 2, z: 3 }, { x: "a" }] } }, "turf"), [{ x: 1, y: 2, z: 3 }], "a waypoint with no number is dropped");
eq(viaOf({}, "hall"), [], "a slot with no entry has no waypoints");
// red-proof: the Saint-Philippe market walk started at the town hall's centre among its stairs and wedged one run in six (#7125); without fromOf the walk had no start of its own.
const spReach = JSON.parse(readFileSync(new URL("../../docs/everon/places/saint-philippe/reach.json", import.meta.url), "utf8"));
eq(fromOf(spReach, "market"), { x: 4436, y: 12.88, z: 10649.8 }, "Saint-Philippe's market walk starts outside the town hall's east door");
eq(fromOf(spReach, "bank"), null, "a slot with no start of its own starts at the arrival building's point");
eq(fromOf(reachFile, "turf"), null, "a place whose entry names only waypoints has no start of its own");
eq(fromOf({ turf: { from: { x: 1, z: 3 } } }, "turf"), null, "a start with no height is dropped");
eq(observerStand("saint-philippe", t), null, "the arrival slot is where the player already stands");
eq(observerStand("x", []), null, "no target, no stand");
eq(observerStand("saint-philippe-districts", [{ origin: "house" }]), "Fit_saint_philippe_districts_house_Place", "a dashed place slug names its layer entity with underscores (#7049)");

for (const f of fails) console.log(`FAIL  ${f}`);
console.log(fails.length ? `SUMMARY town-ready-selftest fail ${fails.length}` : "SUMMARY town-ready-selftest ok");
process.exit(fails.length ? 1 : 0);
