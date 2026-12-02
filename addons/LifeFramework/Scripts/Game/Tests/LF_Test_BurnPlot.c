// red-proof: `RedProof()` skips the burn: both leaf plants stay, so the "two leaf plants are gone" check fails; observed in the batched `--red` run recorded in the PR.
//! police/burn-plot (#5275): an on-duty officer at an illegal plot burns every illegal plant within 4 m:
//! two leaf plants go and a cabbage beside them stays, a leaf plant out of the 4 m stays, nothing is
//! harvested; a civilian is refused and the action is not offered; the search classes 3 leaf units as B
//! (A up to 2, B up to 10, C above).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_BurnPlot : LF_Test
{
	protected static const ResourceName SEED = "{F77BE55D8D3AEBA3}Prefabs/Items/Seeds/CabbageSeeds.et";
	protected static const ResourceName CABBAGE = "{9FEBBF75B1D525EE}Prefabs/Items/Food/Cabbage.et";
	protected static const ResourceName VISUAL = "{B8FD99C47D856E7F}Prefabs/Vegetation/Crops/FarmPlot_CabbageVisual.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/burn-plot";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PlantRow> kept = LF_Plants.ExportAll();
		LF_Plants.ResetStatics();
		LF_Plants.SetCatalogue(TestCatalogue());

		IEntity officer = LF_TestCharacterFixture.Spawn(ctx);
		if (officer)
			Check(ctx, officer);

		LF_TestCharacterFixture.Delete(officer);
		LF_Plants.ResetStatics();
		LF_Plants.ApplyAll(kept);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_CropRow Crop(string cropId, bool legal)
	{
		LF_CropRow row = new LF_CropRow();
		row.m_sCropId = cropId;
		row.m_SeedPrefab = SEED;
		row.m_HarvestPrefab = CABBAGE;
		row.m_iGrowthSeconds = 600;
		row.m_iWaterMinSeconds = 60;
		row.m_iWaterMaxSeconds = 240;
		row.m_iLifetimeAfterRipe = 1800;
		row.m_iYield = 3;
		row.m_bLegal = legal;
		row.m_aStagePrefabs = {VISUAL, VISUAL};
		return row;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_CropCatalogue TestCatalogue()
	{
		LF_CropCatalogue catalogue = new LF_CropCatalogue();
		catalogue.m_aCrops = {Crop("burn-test-cabbage", true), Crop("burn-test-leaf", false)};
		return catalogue;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PlantRow Row(string plantId, string cropId, vector position)
	{
		LF_PlantRow row = new LF_PlantRow();
		row.m_sPlantId = plantId;
		row.m_sCropId = cropId;
		row.m_vPosition = position;
		row.m_sOwnerKey = "burn-plot-grower";
		return row;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, IEntity officer)
	{
		vector at = officer.GetOrigin();
		array<ref LF_PlantRow> rows = {
			Row("burn-leaf-1", "burn-test-leaf", at + "1 0 0"),
			Row("burn-leaf-2", "burn-test-leaf", at + "0 0 2"),
			Row("burn-cabbage", "burn-test-cabbage", at + "-1 0 0"),
			Row("burn-leaf-far", "burn-test-leaf", at + "30 0 0")
		};
		ctx.Equal(4, LF_Plants.ApplyAll(rows), "two leaf plants, a cabbage and a far leaf plant stand");

		// A civilian never sees the action and the server refuses it.
		ctx.False(LF_BurnPlotAction.Offered(false, true), "a civilian is not offered Burn the plot");
		ctx.False(LF_BurnPlotAction.Offered(true, false), "an officer away from a plant is not offered it");
		ctx.True(LF_BurnPlotAction.Offered(true, true), "an on-duty officer at a plant is offered it");
		ctx.Equal(0, LF_BurnPlotAction.ServeAs(officer, "burn-leaf-1", false), "a civilian's request burns nothing");
		ctx.Equal(4, LF_Plants.Count(), "every plant is still there");

		// A legal crop is never burned, even when asked for by id.
		ctx.Equal(0, LF_BurnPlotAction.ServeAs(officer, "burn-cabbage", true), "a legal crop cannot be burned");
		ctx.Equal(4, LF_Plants.Count(), "the cabbage and the rest are untouched");

		int burned = 0;
		if (!RedProof())
			burned = LF_BurnPlotAction.ServeAs(officer, "burn-leaf-1", true);

		ctx.Equal(2, burned, "the officer burns two illegal plants");
		ctx.True(LF_Plants.Find("burn-leaf-1") == null, "the first leaf plant is gone");
		ctx.True(LF_Plants.Find("burn-leaf-2") == null, "the second leaf plant is gone");
		ctx.True(LF_Plants.Find("burn-cabbage") != null, "the cabbage stays");
		ctx.True(LF_Plants.Find("burn-leaf-far") != null, "a leaf plant beyond 4 m stays");
		ctx.Equal(2, LF_Plants.Count(), "the cabbage and the far leaf plant are left");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(officer, CABBAGE), "burning gives no harvest");

		// The search classes the load on the charge sheet: A up to 2, B up to 10, C above.
		ctx.True(LF_GoodsClass.FromUnits(3) == LF_EGoodsClass.B, "3 leaves are class B");
		array<int> totals = {0, 3, 0, 0, 0};
		ctx.True(LF_BurnPlotAction.ClassOfTotals(totals) == LF_EGoodsClass.B, "a search that finds 3 leaves classes the load as B");
		totals = {0, 2, 0, 0, 0};
		ctx.True(LF_BurnPlotAction.ClassOfTotals(totals) == LF_EGoodsClass.A, "2 units are class A");
		totals = {0, 8, 0, 0, 3};
		ctx.True(LF_BurnPlotAction.ClassOfTotals(totals) == LF_EGoodsClass.C, "11 units are class C");
		totals = {5, 0, 0, 0, 0};
		ctx.True(LF_BurnPlotAction.ClassOfTotals(totals) == LF_EGoodsClass.NONE, "legal goods are no contraband load");
	}
}
