// red-proof (sack size): observed 2026-11-30 on the island: before the sacks weighed 10 and took volume 100, `LF_VehicleLoad` logged `load refused: the native storage did not take the load` on the lot T601; `--only` failed the `holds exactly` lines (0 of 4).
// red-proof: observed 2026-11-30 (#5397, coal-run-live on the island): the lot's T601 answered "Load into the trunk" with `#LF-VehicleLoad_NoTrunk`
// because the car, pickup and van price rows named no m_sCapacityClass; with the `RedProof()` hook (every row's class cleared) each row below fails, with the classes set it passes.
//! #5397: the real coal sack (not the sandbag the storage test counts with) fits the sold car, pickup and van up to the rung:
//! its 5000 volume and 20 weight did not fit the pack storage (volume 900), the live coal run read `the native storage did not take the load`.
//! #5397: every car, pickup and van the Everon pack sells has a capacity class on its price row, so "Load into the trunk"
//! finds its rung (`LF_CapacityConfig.RowForPrefab`): car 4 sacks, pickup 6, van 8. The sacks fit physically (pack test
//! `everon/storage-cars`); this is the other half, the rule that lets a player's sack in.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronCarTrunk : LF_Test
{
	protected static const ResourceName COAL_SACK = "{19A40E357E849E1E}Prefabs/Items/Haul/LF_CoalSack.et";
	protected static const string GUID_S105 = "54C3CC22DEBD57BE";
	protected static const string GUID_V2101 = "5E696DD4888CE406";
	protected static const string GUID_T601 = "6303FEB76E4B719A";
	protected static const string GUID_UAZ469 = "C8B16ABCA57679A2";
	protected static const string GUID_S1203 = "543799AC5C52989C";
	protected static const string GUID_UAZ452 = "988A61BA68420AFE";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/car-trunk";
	}

	//------------------------------------------------------------------------------------------------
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
	//! Spawns the vehicle, inserts real coal sacks until its native storage refuses, deletes it. return Sacks that went in, -1 when it did not resolve.
	protected static int SacksThatFit(ResourceName spawnPrefab)
	{
		IEntity car = LF_Utils.SpawnEntityPrefab(spawnPrefab, "140 0 140");
		if (!car)
			return -1;

		SCR_UniversalInventoryStorageComponent cargo = SCR_UniversalInventoryStorageComponent.Cast(car.FindComponent(SCR_UniversalInventoryStorageComponent));
		InventoryStorageManagerComponent carManager = InventoryStorageManagerComponent.Cast(car.FindComponent(InventoryStorageManagerComponent));
		if (!cargo || !carManager)
		{
			LF_TestCharacterFixture.Delete(car);
			return -1;
		}

		int fitted;
		for (int i = 0; i < 40; i++)
		{
			IEntity sack = LF_Utils.SpawnEntityPrefab(COAL_SACK, car.GetOrigin() + "0 3 0");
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
	override void Run(LF_TestContext ctx)
	{
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		ctx.NotNull(prices, "the vehicle prices load");
		if (!prices || !prices.m_aVehicles)
			return;

		if (RedProof())
			prices.ClearLotRulesForTest();

		int checked;
		foreach (LF_VehiclePriceEntry entry : prices.m_aVehicles)
		{
			if (!entry)
				continue;

			int rung = RungOf(entry.m_Prefab);
			if (rung == 0 || entry.m_SpawnPrefab.IsEmpty())
				continue;

			checked++;
			LF_CapacityRow row = LF_CapacityConfig.RowForPrefab(entry.m_SpawnPrefab);
			// RedProof(): the fill is skipped, so nothing fits.
			int fitted;
			if (!RedProof())
				fitted = SacksThatFit(entry.m_SpawnPrefab);
			ctx.Equal(rung, fitted, "the sold " + entry.m_SpawnPrefab + " holds exactly " + rung + " real coal sacks");
			ctx.NotNull(row, "the sold " + entry.m_SpawnPrefab + " has a capacity rung");
			if (row)
				ctx.Equal(rung, row.m_iNativeSacks, "the sold " + entry.m_SpawnPrefab + " takes " + rung + " sacks in its trunk");
		}

		ctx.Equal(6, checked, "the six ladder cars (S105, V2101, T601, UAZ469, S1203, UAZ452) are sold");
	}
}
