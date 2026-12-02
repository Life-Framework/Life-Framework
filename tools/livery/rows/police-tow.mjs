// tools/livery/rows/police-tow.mjs - the police tow truck's livery row (RF-1, #5729). The table reads every
// rows/*.mjs (tools/livery/table.mjs); the format of a row is documented there. The vanilla Ural4320 repair truck
// (the utility truck with the repair box on its bed) in the police white with navy trim; the pack prefab it
// inherits (Prefabs/Vehicles/Police/LF_PoliceTowTruck.et) holds the plates, the lock and the service actions.
// No lettering yet: the police plate rows are a follow-up.
const WHITE = [0.62, 0.62, 0.6];
const NAVY = [0.012, 0.03, 0.09];

export default [
  {
    id: "PoliceTow",
    vehicle: "Ural4320",
    base: "{3E9A6C1D5B7F2084}Prefabs/Vehicles/Police/LF_PoliceTowTruck.et",
    colors: { 1: WHITE, 2: NAVY },
    credit: {
      source: "Derived from Bohemia Interactive `Ural_4320_Body_CIV_Forest.emat` and the `Ural4320_repair` prefab",
      license: "Arma Public License, base-game asset",
      purpose: "Police white-and-navy repaint for the Ural4320 repair truck, the police tow truck",
    },
  },
];
