// red-proof: observed 2026-11-29 (#5256): before the pack children every sold car, pickup and van held the vanilla storage;
// `--only LF_Test_EveronStorageCars` failed each `holds exactly N ore sacks` line (`expected 4, got 39`, `expected 6, got 69`,
// `expected 8, got 74`); with the pack children (car 4, pickup 6, van 8) it passes.
//! #5256 (0.4.0 WW-3): every car, pickup and van the Everon pack sells opens a native storage that holds exactly its
//! ladder rung of ore sacks (`LF_Capacity.conf`: car 4, pickup 6, van 8). Each sold spawn prefab (the price rows and
//! every colour of the colour sets) is spawned, filled with sacks until the storage refuses, and counted.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronStorageCars : LF_Test
{
	protected static const ResourceName SANDBAG = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const int SACK_CAP = 100;

	// The vanilla catalogue prefabs the lot sells, by GUID (the colour set and price row key).
	protected static const string GUID_S105 = "54C3CC22DEBD57BE";
	protected static const string GUID_V2101 = "5E696DD4888CE406";
	protected static const string GUID_T601 = "6303FEB76E4B719A";
	protected static const string GUID_UAZ469 = "C8B16ABCA57679A2";
	protected static const string GUID_S1203 = "543799AC5C52989C";
	protected static const string GUID_UAZ452 = "988A61BA68420AFE";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/storage-cars";
	}

	//------------------------------------------------------------------------------------------------
	//! \return The ladder rung in sacks for the catalogue prefab, 0 when it is not a car, pickup or van.
	protected static int RungOf(ResourceName catalogPrefab)
	{
		string guid = LF_VehiclePriceModel.GuidOf(catalogPrefab);
		if (guid == GUID_S105 || guid == GUID_V2101 || guid == GUID_T601)
			return 4;
		if (guid == GUID_UAZ469)
			return 6;
		if (guid == GUID_S1203 || guid == GUID_UAZ452)
			return 8;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the vehicle, inserts sacks until the native storage refuses, deletes it.
	//! \return How many sacks went in, -1 when the vehicle or its storage did not resolve.
	protected static int SacksThatFit(ResourceName spawnPrefab)
	{
		IEntity car = LF_Utils.SpawnEntityPrefab(spawnPrefab, "140 0 140");
		if (!car)
			return -1;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		SCR_UniversalInventoryStorageComponent cargo = SCR_UniversalInventoryStorageComponent.Cast(car.FindComponent(SCR_UniversalInventoryStorageComponent));
		InventoryStorageManagerComponent carManager = InventoryStorageManagerComponent.Cast(car.FindComponent(InventoryStorageManagerComponent));
		if (!cargo || !carManager)
		{
			LF_TestCharacterFixture.Delete(car);
			return -1;
		}

		int fitted;
		for (int i = 0; i < SACK_CAP; i++)
		{
			IEntity sack = LF_Utils.SpawnEntityPrefab(SANDBAG, car.GetOrigin() + "0 3 0");
			if (!sack)
				break;

			if (!carManager.TryInsertItemInStorage(sack, cargo))
			{
				LF_TestCharacterFixture.Delete(sack);
				break;
			}
			fitted++;
		}

		LF_TestCharacterFixture.Delete(car);
		return fitted;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, ResourceName catalogPrefab, ResourceName spawnPrefab, array<string> done)
	{
		int rung = RungOf(catalogPrefab);
		if (rung == 0 || spawnPrefab.IsEmpty() || done.Find(spawnPrefab) != -1)
			return;

		done.Insert(spawnPrefab);
		int fitted;
		// RedProof(): skip the fill, so nothing fits and the assertion fails.
		if (!RedProof())
			fitted = SacksThatFit(spawnPrefab);
		ctx.Equal(rung, fitted, "the sold " + spawnPrefab + " holds exactly " + rung + " ore sacks");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<string> done = {};
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		ctx.NotNull(prices, "the vehicle prices load");
		if (prices && prices.m_aVehicles)
		{
			foreach (LF_VehiclePriceEntry entry : prices.m_aVehicles)
			{
				if (entry)
					Check(ctx, entry.m_Prefab, entry.m_SpawnPrefab, done);
			}
		}

		LF_VehicleColoursConfig colours = LF_VehicleColoursConfig.Get();
		ctx.NotNull(colours, "the vehicle colours load");
		if (colours && colours.m_aModels)
		{
			foreach (LF_VehicleColourSet model : colours.m_aModels)
			{
				if (!model || !model.m_aColours)
					continue;

				foreach (LF_VehicleColour colour : model.m_aColours)
				{
					if (colour)
						Check(ctx, model.m_Prefab, colour.m_SpawnPrefab, done);
				}
			}
		}

		ctx.True(done.Count() >= 9, "the test saw every sold car, pickup and van (" + done.Count() + ")");
	}
}
