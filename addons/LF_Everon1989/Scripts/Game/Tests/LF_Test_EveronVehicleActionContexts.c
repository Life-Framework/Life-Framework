// red-proof: observed 2026-12-02 with `tools\cli test --no-build --only LF_Test_EveronVehicleActionContexts` on the prefabs
// before #6409: FAIL everon/vehicle-action-contexts, 9 lines such as "- LF_PoliceTowHookAction is offered in a context of
// {3E9A6C1D5B7F2084}Prefabs/Vehicles/Police/LF_PoliceTowTruck.et"; green with the rows on their contexts.
//! The pack's fleet vehicles: unflip, the repair kit, run plate and the tow truck's hook rows hang under a context the
//! vehicle really has (#6409; the core list is LF_Test_VehicleActionContexts).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronVehicleActionContexts : LF_Test
{
	override string GetName()
	{
		return "everon/vehicle-action-contexts";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ResourceName> prefabs = {
			"{6645B582BBD5F2CD}Prefabs/Vehicles/Medic/LF_S1203_AmbulanceFleet.et",
			"{CD9E4E997EA1DFEF}Prefabs/Vehicles/Medic/LF_UAZ452_AmbulanceFleet.et",
			"{3E9A6C1D5B7F2084}Prefabs/Vehicles/Police/LF_PoliceTowTruck.et"
		};
		foreach (ResourceName prefab : prefabs)
		{
			LF_Test_VehicleActionContexts.CheckPrefab(ctx, prefab);
		}
	}
}
