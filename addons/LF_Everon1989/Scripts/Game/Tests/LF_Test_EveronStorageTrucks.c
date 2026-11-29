// red-proof: observed 2026-11-29 (#5262): before the pack children the sold Ural, M923A1 and civil UH-1H held the vanilla storage;
// `--only LF_Test_EveronStorageTrucks` failed each `holds exactly N ore sacks` line (`expected 16, got 449` M923A1, `got 499` Ural,
// `expected 4, got 199` UH-1H); with the overrides (truck 16, helicopter 4) it passes.
//! #5262 (0.4.0 WW-4): the trucks the Everon truck yard sells and the civil helicopter the hangar sells open a native storage
//! that holds exactly their ladder rung of ore sacks (`LF_Capacity.conf`: truck 16, helicopter 4). Each price row of the
//! `truck` and `helicopter` classes is spawned by its spawn prefab (the row the lot spawns), filled with sacks until the
//! storage refuses, and counted. The trucks keep their 12-unit cargo bed beside the native storage.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronStorageTrucks : LF_Test
{
	protected static const ResourceName SANDBAG = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const int SACK_CAP = 600;
	protected static const int TRUCK_RUNG = 16;
	protected static const int HELI_RUNG = 4;
	protected static const int BED_UNITS = 12;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/storage-trucks";
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the vehicle, inserts sacks until the native storage refuses, deletes it.
	//! \param[out] bedUnits The cargo bed's capacity, 0 when the vehicle has none.
	//! \return How many sacks went in, -1 when the vehicle or its storage did not resolve.
	protected static int SacksThatFit(ResourceName spawnPrefab, out int bedUnits)
	{
		bedUnits = 0;
		IEntity vehicle = LF_Utils.SpawnEntityPrefab(spawnPrefab, "140 0 140");
		if (!vehicle)
			return -1;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(vehicle);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		LF_CargoBedComponent bed = LF_Component<LF_CargoBedComponent>.Find(vehicle);
		if (bed)
			bedUnits = bed.GetCapacity();

		SCR_UniversalInventoryStorageComponent cargo = SCR_UniversalInventoryStorageComponent.Cast(vehicle.FindComponent(SCR_UniversalInventoryStorageComponent));
		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(vehicle.FindComponent(InventoryStorageManagerComponent));
		if (!cargo || !manager)
		{
			LF_TestCharacterFixture.Delete(vehicle);
			return -1;
		}

		int fitted;
		for (int i = 0; i < SACK_CAP; i++)
		{
			IEntity sack = LF_Utils.SpawnEntityPrefab(SANDBAG, vehicle.GetOrigin() + "0 4 0");
			if (!sack)
				break;

			if (!manager.TryInsertItemInStorage(sack, cargo))
			{
				LF_TestCharacterFixture.Delete(sack);
				break;
			}
			fitted++;
		}

		LF_TestCharacterFixture.Delete(vehicle);
		return fitted;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, string capacityClass, ResourceName spawnPrefab, array<string> done)
	{
		int rung;
		int bedWanted;
		if (capacityClass == "truck")
		{
			rung = TRUCK_RUNG;
			bedWanted = BED_UNITS;
		}
		else if (capacityClass == "helicopter")
			rung = HELI_RUNG;
		else
			return;

		if (spawnPrefab.IsEmpty() || done.Find(spawnPrefab) != -1)
			return;

		done.Insert(spawnPrefab);
		int bedUnits;
		int fitted;
		// RedProof(): skip the fill, so nothing fits and the assertion fails.
		if (!RedProof())
			fitted = SacksThatFit(spawnPrefab, bedUnits);
		else
			bedUnits = -1;

		ctx.Equal(rung, fitted, "the sold " + spawnPrefab + " holds exactly " + rung + " ore sacks");
		ctx.Equal(bedWanted, bedUnits, "the sold " + spawnPrefab + " keeps its cargo bed of " + bedWanted + " units");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<string> done = {};
		LF_VehiclePricesConfig.Reload();
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		ctx.NotNull(prices, "the vehicle prices load");
		if (prices && prices.m_aVehicles)
		{
			foreach (LF_VehiclePriceEntry entry : prices.m_aVehicles)
			{
				if (entry)
					Check(ctx, entry.m_sCapacityClass, entry.m_SpawnPrefab, done);
			}
		}

		ctx.Equal(3, done.Count(), "the test saw the Ural, the M923A1 and the civil UH-1H (" + done.Count() + ")");
	}
}
