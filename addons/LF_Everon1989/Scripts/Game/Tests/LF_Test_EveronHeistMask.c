// red-proof: RED-OK everon/heist-mask (fails with the hook on, 14 assertions), observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EveronHeistMask`: RedProof() looks the row up in the north table, `the south outpost stock sells the heist mask`. Before the prefab existed the plain run failed `the heist mask prefab loads`, `a worn heist mask hides the face` and the stock row. Hook off: green.
//! CN-7 (#5225): the heist mask. Under the Everon 1989 header (the pack leg of `tools\cli test`) the
//! `LF_HeistMask` prefab spawns with a real mesh, is a cloth item for the head-cover slot, its catalogue row
//! hides the face (and not the build) the way `LF_Test_EveronMaskConceals` checks the balaclava, and the south
//! outpost's stock table sells it at its price, which that row alone owns (the catalogue row has no outlet offer; its `m_iPrice` only mirrors the stock price).
//! How the mask looks is judged by `tools\cli look item LF_HeistMask`, not here.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronHeistMask : LF_Test
{
	protected static const ResourceName HEIST_MASK = "{47D9D83FD1A4707D}Prefabs/Items/Clothing/LF_HeistMask.et";
	protected static const ResourceName STOCK_CONF = "{7E21C5A93D40B8F6}Configs/Outposts/LF_OutpostStock_Everon1989.conf";
	protected static const ResourceName KNITTED_HAT = "{B9687B8829272E14}Prefabs/Characters/HeadGear/Hat_Knitted_01/Hat_Knitted_01_brown.et";
	protected static const int HEIST_MASK_PRICE = 90;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/heist-mask";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		CheckPrefab(ctx);
		CheckConceals(ctx);
		CheckSouthStock(ctx);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPrefab(LF_TestContext ctx)
	{
		Resource resource = Resource.Load(HEIST_MASK);
		ctx.True(resource && resource.IsValid(), "the heist mask prefab loads");
		if (!resource || !resource.IsValid())
			return;

		IEntity mask = LF_Utils.SpawnEntityPrefab(HEIST_MASK, "0 0 0");
		ctx.NotNull(mask, "the heist mask spawns");
		if (!mask)
			return;

		ctx.True(mask.GetVObject() != null, "the heist mask has a real mesh (a MeshObject without an .xob is invisible)");
		BaseLoadoutClothComponent cloth = BaseLoadoutClothComponent.Cast(mask.FindComponent(BaseLoadoutClothComponent));
		ctx.True(cloth != null, "the heist mask is a cloth item");
		if (cloth)
			ctx.True(LoadoutHeadCoverArea.Cast(cloth.GetAreaType()) != null, "the heist mask takes the head-cover slot");

		LF_TestCharacterFixture.Delete(mask);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckConceals(LF_TestContext ctx)
	{
		// The leg boots under the pack header; layer the catalogue again so the clothing overlay applies.
		LF_ItemCatalogueConfig.Reload();
		LF_ItemCatalogueConfig config = LF_ItemCatalogueConfig.Get();
		ctx.NotNull(config, "the item catalogue loads under the pack header");
		if (!config)
			return;

		bool face;
		bool build;
		array<ResourceName> masked = {HEIST_MASK};
		LF_ItemCatalogue.Concealment(config, masked, face, build);
		ctx.True(face, "a worn heist mask hides the face");
		ctx.False(build, "and not the build");

		array<ResourceName> hat = {KNITTED_HAT};
		LF_ItemCatalogue.Concealment(config, hat, face, build);
		ctx.False(face, "a knitted hat leaves the face showing");

		LF_CatalogueItem rackItem;
		ctx.True(LF_ItemCatalogue.OfferFor(config, "clothing_rack", HEIST_MASK, rackItem) == null, "the clothing rack does not sell it");

		LF_ItemCatalogueConfig.Reload();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSouthStock(LF_TestContext ctx)
	{
		string outpost = "south";
		if (RedProof())
			outpost = "north";

		Resource resource = Resource.Load(STOCK_CONF);
		ctx.True(resource && resource.IsValid(), "the pack's outpost stock conf loads");
		if (!resource || !resource.IsValid())
			return;

		LF_OutpostStockTableConfig stock = LF_OutpostStockTableConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
		ctx.NotNull(stock, "the stock conf is an outpost stock table config");
		if (!stock || !stock.m_aTables)
			return;

		LF_OutpostStockItem row;
		foreach (LF_OutpostStockTable table : stock.m_aTables)
		{
			if (!table || table.m_sOutpostId != outpost || !table.m_aRows)
				continue;

			foreach (LF_OutpostStockItem candidate : table.m_aRows)
			{
				if (candidate && candidate.m_sId == "heist_mask")
					row = candidate;
			}
		}

		ctx.NotNull(row, "the south outpost stock sells the heist mask");
		if (!row)
			return;

		ctx.True(row.ResolvePrefab() == HEIST_MASK, "the row names the heist mask prefab");
		ctx.Equal(HEIST_MASK_PRICE, row.m_iPrice, "at its price");
	}
}
