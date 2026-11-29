// red-proof: with the offer lookup skipped (RedProof) the Highstone counter lists no pickaxe and the assertions fail; `test --no-build --red LF_Test_EveronHighstoneSupply` must print RED PROOF OK.
//! everon/highstone-supply (#5199): under the Everon 1989 header (the pack leg), the counter at the Highstone mine
//! (outlet miners_supply_mine) sells the three pickaxe tiers and nothing else, with the same job and rank gates as the
//! hardware store's miners' till. The price is the catalogue item's own: the counter has no price of its own.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronHighstoneSupply : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/highstone-supply";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ItemCatalogueConfig catalogue = LF_ItemCatalogueConfig.Get();
		ctx.NotNull(catalogue, "the catalogue loads");
		if (!catalogue)
			return;

		array<LF_OutletOffer> mine = {};
		array<LF_OutletOffer> town = {};
		if (!RedProof())
		{
			LF_ItemCatalogue.Offers(catalogue, "miners_supply_mine", mine);
			LF_ItemCatalogue.Offers(catalogue, "miners_supply", town);
		}

		ctx.Equal(3, mine.Count(), "the Highstone counter sells three things, the pickaxe tiers");
		array<string> tiers = {"tool_pickaxe_worn", "tool_pickaxe_standard", "tool_pickaxe_fine"};
		foreach (string id : tiers)
		{
			LF_OutletOffer here = FindOffer(mine, id);
			LF_OutletOffer there = FindOffer(town, id);
			ctx.NotNull(here, "the Highstone counter sells " + id);
			ctx.NotNull(there, "the hardware store still sells " + id);
			if (!here || !there)
				continue;

			ctx.EqualStr(there.m_sJob, here.m_sJob, id + " has the same job gate in town and at the mine");
			ctx.Equal(there.m_iMinRank, here.m_iMinRank, id + " has the same rank gate in town and at the mine");
			LF_CatalogueItem item = LF_ItemCatalogue.Item(catalogue, id);
			ctx.NotNull(item, id + " is a live catalogue item (its price is the item's own)");
			if (item)
				ctx.True(item.m_iPrice > 0, id + " has a price");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected LF_OutletOffer FindOffer(array<LF_OutletOffer> offers, string item)
	{
		foreach (LF_OutletOffer offer : offers)
		{
			if (offer && offer.m_sItem == item)
				return offer;
		}

		return null;
	}
}
