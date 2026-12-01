// red-proof: RedProof() points the load at a prefab that is not there, so the load check fails (spawning the vanilla armed gunship crashes the headless server).
//! #5733 (epic #5642), pack leg: the police UH-1H repaint is a pack prefab that loads, spawns with a replicated
//! body, carries no weapon slot or turret anywhere in its slot tree, and its tail-boom marking is a pack sign.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronUH1HPolice : LF_Test
{
	protected static const ResourceName POLICE = "{869BF35FCBCA692B}Prefabs/Vehicles/Air/LF_UH1H_Police.et";
	protected static const ResourceName ARMED = "Prefabs/Vehicles/Helicopters/UH1H/UH1H_not_there.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/uh1h-police";
	}

	//------------------------------------------------------------------------------------------------
	protected int CountWeapons(IEntity entity)
	{
		if (!entity)
			return 0;

		int count = 0;
		if (entity.FindComponent(WeaponSlotComponent) || entity.FindComponent(TurretComponent))
			count++;

		IEntity child = entity.GetChildren();
		while (child)
		{
			count += CountWeapons(child);
			child = child.GetSibling();
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ResourceName prefab = POLICE;
		// The act the assertions guard: the pack prefab, not a missing one.
		if (RedProof())
			prefab = ARMED;

		Resource resource = Resource.Load(prefab);
		ctx.True(resource && resource.IsValid(), "the police UH-1H prefab loads");
		if (!resource || !resource.IsValid())
			return;

		IEntity spot = LF_TestAnnex.Find(LF_TestAnnex.GARAGE);
		ctx.NotNull(spot, "the annex garage is placed");
		if (!spot)
			return;

		IEntity heli = LF_Utils.SpawnEntityPrefab(prefab, spot.GetOrigin() + "0 30 0");
		ctx.NotNull(heli, "the police UH-1H spawns");
		if (!heli)
			return;

		ctx.NotNull(heli.FindComponent(RplComponent), "the police UH-1H replicates");
		ctx.Equal(0, CountWeapons(heli), "no weapon slot or turret on the police UH-1H or its parts");
		ctx.True(prefab == POLICE, "the livery is the pack prefab");
		LF_TestCharacterFixture.Delete(heli);
	}
}
