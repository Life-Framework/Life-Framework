// red-proof: observed 2026-12-02 (#5967 finding): `tools/cli test --no-build --no-cache --only LF_Test_EveronTrunkBottles` on the unfixed pack
// fails every "takes N loose <bottle>" line (Sputnik 1 beer, 6 water, 0 moonshine; UAZ-469 1/9/1; S1203 1/10/1: a 550 volume beer and a 900 volume moonshine
// against a trunk volume of 900, 1100 and 1300); with the volume 1000 per weight kg (car 50000, pickup 70000, van 90000) it passes.
//! The sold car, pickup and van trunk takes loose bottles up to its weight rung (the weight cap is the ladder, `LF_Capacity.conf`).
//! The pack children once capped the VOLUME at the sack count plus 500 (car 900), so a 550-volume beer and a 900-volume moonshine
//! filled the trunk after one or none (found by the supply-week proof: only the van held a batch). One Sputnik T601, UAZ-469 and
//! S1203 stand for the three rungs; each takes beer, water and moonshine until its minimum, and the sacks still stop at the rung
//! (`everon/storage-cars`).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronTrunkBottles : LF_Test
{
	protected static const ResourceName BEER = "{4CBB1F9A04D15772}Prefabs/Items/Drinks/BeerBottle.et";
	protected static const ResourceName WATER = "{A231A5F8D479B5DC}Prefabs/Items/Drinks/WaterBottle.et";
	protected static const ResourceName MOONSHINE = "{5280F09CEB005042}Prefabs/Items/Drinks/Moonshine.et";

	protected static const string GUID_T601 = "6303FEB76E4B719A";
	protected static const string GUID_UAZ469 = "C8B16ABCA57679A2";
	protected static const string GUID_S1203 = "543799AC5C52989C";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/trunk-bottles";
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many bottles the rung must take: a third of its weight cap in 0.9 kg moonshine bottles, rounded down.
	protected static int NeedOf(ResourceName catalogPrefab)
	{
		string guid = LF_VehiclePriceModel.GuidOf(catalogPrefab);
		if (guid == GUID_T601)
			return 30;
		if (guid == GUID_UAZ469)
			return 40;
		if (guid == GUID_S1203)
			return 50;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the vehicle and inserts \p bottle until \p need are in or the storage refuses, deletes it.
	//! \return Bottles that went in, -1 when the vehicle or its storage did not resolve.
	protected static int BottlesThatFit(ResourceName spawnPrefab, ResourceName bottle, int need)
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
		for (int i = 0; i < need; i++)
		{
			IEntity item = LF_Utils.SpawnEntityPrefab(bottle, car.GetOrigin() + "0 3 0");
			if (!item)
				break;

			if (!carManager.TryInsertItemInStorage(item, cargo))
			{
				LF_TestCharacterFixture.Delete(item);
				break;
			}
			fitted++;
		}

		// The bottles are children of the car: deleting it deletes them.
		LF_TestCharacterFixture.Delete(car);
		return fitted;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBottle(LF_TestContext ctx, ResourceName spawnPrefab, ResourceName bottle, string label, int need)
	{
		int fitted;
		// RedProof(): skip the fill, so nothing fits and the assertion fails.
		if (!RedProof())
			fitted = BottlesThatFit(spawnPrefab, bottle, need);
		ctx.Equal(need, fitted, "the sold " + spawnPrefab + " takes " + need + " loose " + label);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		ctx.NotNull(prices, "the vehicle prices load");
		if (!prices || !prices.m_aVehicles)
			return;

		int checked;
		foreach (LF_VehiclePriceEntry entry : prices.m_aVehicles)
		{
			if (!entry)
				continue;

			int need = NeedOf(entry.m_Prefab);
			if (need == 0 || entry.m_SpawnPrefab.IsEmpty())
				continue;

			checked++;
			CheckBottle(ctx, entry.m_SpawnPrefab, BEER, "beer", need);
			CheckBottle(ctx, entry.m_SpawnPrefab, WATER, "water", need);
			CheckBottle(ctx, entry.m_SpawnPrefab, MOONSHINE, "moonshine", need);
		}

		ctx.Equal(3, checked, "the Sputnik, the UAZ-469 and the S1203 are sold");
	}
}
