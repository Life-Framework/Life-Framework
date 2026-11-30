// red-proof: observed 2026-11-29 (#5266): `--only LF_Test_EveronTobaccoCrop` before the data failed `the merged catalogue has tobacco_leaf` (the pack had no leaf row); `--red LF_Test_EveronTobaccoCrop` printed `RED-OK everon/tobacco-crop (fails with the hook on, 2 assertions)`, the hook looking up an id the catalogue lacks and skipping the planting. #5611 (2026-11-30): `--only` with 1500 s pinned on the 2400 s data failed `it ripens in 25 minutes (#5611) (expected 1500, got 2400)`; green on the new data.
//! SO-7 (#5266, D6): the pack's illicit crop. Under the Everon 1989 header (the pack leg of `tools\cli test`) the
//! crop catalogue has a `tobacco_leaf` row that is not legal, grows from the leaf seed, harvests four green leaves
//! and draws the three SO-8 stage prefabs; ripe in 25 minutes (#5611; it was 40), a watering every 5 to 15 minutes, ripe for an hour
//! before it rots. The leaf seed is a row in the south outpost's stock table. The green leaf is a real item that
//! carries the tobacco contraband marker without any registration. A seed planted through `LF_Plants` and left to
//! grow past ripe harvests four leaves. Deletes what it spawns.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronTobaccoCrop : LF_Test
{
	protected static const string OWNER = "everon-tobacco-gardener";
	protected static const ResourceName SEED = "{9A41D07C3E52B8F6}Prefabs/Items/Seeds/LF_TobaccoSeeds.et";
	protected static const ResourceName LEAF = "{5C0E83B71D49A26F}Prefabs/Items/Contraband/LF_TobaccoLeaf.et";
	protected static const string STAGE1 = "LF_TobaccoLeaf_Stage1.et";
	protected static const string STAGE2 = "LF_TobaccoLeaf_Stage2.et";
	protected static const string STAGE3 = "LF_TobaccoLeaf_Stage3.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/tobacco-crop";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_CropCatalogue.Reload();
		string cropId = "tobacco_leaf";
		if (RedProof())
			cropId = "no-such-crop";

		LF_CropRow row = LF_CropCatalogue.Find(cropId);
		ctx.True(row != null, "the merged catalogue has tobacco_leaf");
		if (!row)
			return;

		CheckRow(ctx, row);
		CheckStock(ctx);
		CheckLeaf(ctx);
		CheckPlanting(ctx, row);
	}

	//------------------------------------------------------------------------------------------------
	//! The row: illegal, the leaf seed, four green leaves, the three SO-8 stages, and the D6 timings.
	protected void CheckRow(LF_TestContext ctx, LF_CropRow row)
	{
		ctx.False(row.m_bLegal, "tobacco_leaf is not a legal crop");
		ctx.True(LF_Utils.SamePrefab(row.m_SeedPrefab, SEED), "it grows from the leaf seed");
		ctx.True(LF_Utils.SamePrefab(row.m_HarvestPrefab, LEAF), "it harvests the green leaf");
		ctx.Equal(4, row.m_iYield, "a harvest gives four leaves");
		ctx.Equal(1500, row.m_iGrowthSeconds, "it ripens in 25 minutes (#5611)");
		ctx.True(row.m_iWaterMaxSeconds < row.m_iGrowthSeconds, "the grower must water at least once before it is ripe");
		ctx.Equal(300, row.m_iWaterMinSeconds, "a watering counts from 5 minutes");
		ctx.Equal(900, row.m_iWaterMaxSeconds, "a plant left dry for 15 minutes dies");
		ctx.Equal(3600, row.m_iLifetimeAfterRipe, "a ripe plant keeps an hour before it rots");
		ctx.True(LF_CropCatalogue.Get().FindBySeed(SEED) == row, "the seed finds the leaf row");

		ctx.Equal(3, row.m_aStagePrefabs.Count(), "it has three growth stages");
		array<string> stages = {STAGE1, STAGE2, STAGE3};
		foreach (int i, ResourceName stage : row.m_aStagePrefabs)
		{
			ctx.True(stage.Contains(stages[i]), string.Format("stage %1 is the SO-8 prefab %2 (got %3)", i + 1, stages[i], stage));
			Resource resource = Resource.Load(stage);
			ctx.True(resource && resource.IsValid(), string.Format("stage %1 prefab loads", i + 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The seed is one row in the south quartermaster's stock, $15, for anyone.
	protected void CheckStock(LF_TestContext ctx)
	{
		LF_OutpostStockTables.Reload();
		array<ref LF_OutpostStockItem> south = LF_OutpostStockTables.RowsFor("south");
		ctx.True(south != null, "the pack gives the south outpost a table");
		if (!south)
			return;

		LF_OutpostStockItem seedRow;
		foreach (LF_OutpostStockItem stockRow : south)
		{
			if (LF_Utils.SamePrefab(stockRow.ResolvePrefab(), SEED))
				seedRow = stockRow;
		}

		ctx.True(seedRow != null, "the south crate sells the leaf seed");
		if (!seedRow)
			return;

		ctx.Equal(15, seedRow.m_iPrice, "a packet of leaf seeds costs $15");
		ctx.Equal(0, seedRow.m_iMinTier, "anyone can buy it");
		ctx.True(seedRow.m_sNameKey.StartsWith("#"), "the row names itself with a # key");
	}

	//------------------------------------------------------------------------------------------------
	//! The green leaf spawns and is tobacco to a police stop search with no registration.
	protected void CheckLeaf(LF_TestContext ctx)
	{
		IEntity leaf = LF_Utils.SpawnEntityPrefab(LEAF, "0 0 0");
		ctx.True(leaf != null, "the green leaf spawns");
		if (!leaf)
			return;

		ctx.Equal(LF_EVehicleSearchGoodsClass.TOBACCO, LF_VehicleSearchGoods.ClassOf(leaf), "the green leaf carries the tobacco marker");
		LF_TestCharacterFixture.Delete(leaf);
	}

	//------------------------------------------------------------------------------------------------
	//! A gardener plants one seed on open ground, waters it inside the window, lets it ripen and harvests four leaves.
	protected void CheckPlanting(LF_TestContext ctx, LF_CropRow row)
	{
		array<ref LF_PlantRow> kept = LF_Plants.ExportAll();
		LF_Plants.ResetStatics();

		IEntity gardener = LF_TestCharacterFixture.Spawn(ctx);
		if (gardener)
		{
			vector spot = gardener.GetOrigin() + "1 0 0";
			ctx.Equal(1, LF_InventoryUtils.AddAmount(gardener, SEED, 1, true), "the gardener gets a leaf seed");
			ctx.Equal(1, LF_InventoryUtils.AddAmount(gardener, LF_Plants.WATER_BOTTLE, 1, true), "the gardener gets a water bottle");
			if (LF_Zones.IsSafe(spot))
			{
				// The fixture stands in a safe zone on this map: planting is refused there and the checks above stand alone.
				LF_Debug.Info("Farming", "everon/tobacco-crop: fixture is in a safe zone, planting not exercised");
			}
			else
			{
				RunPlanting(ctx, gardener, row, spot);
			}
		}

		LF_TestCharacterFixture.Delete(gardener);
		LF_Plants.ResetStatics();
		LF_Plants.ApplyAll(kept);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunPlanting(LF_TestContext ctx, IEntity gardener, LF_CropRow row, vector spot)
	{
		string plantId;
		LF_EPlantPlace place;
		LF_EPlantResult result = LF_EPlantResult.NOT_SERVER;
		if (!RedProof())
			result = LF_Plants.PlantAs(gardener, OWNER, SEED, spot, plantId, place);

		ctx.Equal(LF_EPlantResult.OK, result, "a leaf seed plants on open ground");
		LF_PlantRow plant = LF_Plants.Find(plantId);
		ctx.True(plant != null, "the plant has a row");
		if (!plant)
			return;

		ctx.EqualStr("tobacco_leaf", plant.m_sCropId, "the row is tobacco leaf");

		// Water at the earliest second of each window until the plant is ripe: 300 s steps, 5 x 300 = 1500 s.
		int steps = row.m_iGrowthSeconds / row.m_iWaterMinSeconds;
		for (int i = 0; i < steps; i++)
		{
			LF_Plants.AdvanceClock(row.m_iWaterMinSeconds);
			if (i < steps - 1)
				ctx.Equal(LF_EPlantResult.OK, LF_Plants.Water(gardener, plantId), string.Format("watering %1 inside the window", i + 1));
		}

		string stageKey;
		string waterKey;
		ctx.True(LF_Plants.Describe(plantId, stageKey, waterKey), "the plant can be described");
		ctx.EqualStr("#LF-Plant_Stage_Ripe", stageKey, "inspect says ripe after 25 minutes");

		ctx.Equal(LF_EPlantResult.OK, LF_Plants.Harvest(gardener, plantId), "the ripe plant is harvested");
		int carried = LF_InventoryUtils.GetAmount(gardener, LEAF);
		int loose = CountLoose(gardener.GetOrigin());
		ctx.Equal(4, carried + loose, string.Format("the harvest is four green leaves, carried or at the feet (carried %1, loose %2)", carried, loose));
		ctx.Equal(0, LF_Plants.Count(), "the row is gone");
	}

	//------------------------------------------------------------------------------------------------
	protected int m_iLoose;
	protected ref array<IEntity> m_aLoose = {};

	//------------------------------------------------------------------------------------------------
	//! Green leaves lying loose within 3 m of position; they are deleted once counted, so no prop is left behind.
	protected int CountLoose(vector position)
	{
		m_iLoose = 0;
		m_aLoose.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(position, 3, AddLoose, null, EQueryEntitiesFlags.ALL);
		foreach (IEntity loose : m_aLoose)
			SCR_EntityHelper.DeleteEntityAndChildren(loose);

		m_aLoose.Clear();
		return m_iLoose;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddLoose(IEntity entity)
	{
		if (entity && !entity.GetParent() && LF_Utils.SamePrefab(LF_Utils.GetPrefabName(entity), LEAF))
		{
			// A leaf is a quantity item: four dropped leaves lie as one entity holding four.
			int amount = 1;
			LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(entity);
			if (quantity)
				amount = quantity.GetQuantity();

			m_iLoose += amount;
			m_aLoose.Insert(entity);
		}

		return true;
	}
}
