// red-proof: 2026-12-01 (#5724) `toolscli test --no-build --only LF_Test_EveronOutpostBuyerRows` on the pack without the north boat row FAILED "the north boat row has its own purse (expected 'outpost:north:boat', got 'outpost:north')", "a boat crate at the north sells at the north boat row (expected 1275, got 230)"; green with the row (pack leg).
// red-proof: 2026-11-30 `tools\cli test --no-build --only LF_Test_EveronOutpostBuyerRows` on the old outposts conf (no boat row, cartons 6) FAILED "the south buyer has a boat-crate row", "south takes ten cartons a day (expected 10, got 6)", "north takes ten cartons a day (expected 10, got 6)"; green with the new rows (pack leg).
//! The outpost buyer rows of the pack (#5211, the lead's economy decisions of 2026-11-30): under the Everon 1989
//! header the south buyer pays $1,500 for the weekly boat crate on its own purse ("outpost:south:boat"), while a
//! convoy crate at either outpost keeps the built-in crate row (the fence price plus the premium), so the boat
//! price never reprices a convoy run. The north buyer has its own boat row at 85% of the south's, $1,275 (#5724, D19).
//! Both outposts take ten cigarette cartons a day, so a second tobacco crew can sell the same day.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronOutpostBuyerRows : LF_Test
{
	static const ResourceName CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
	static const string SOUTH = "south";
	static const string NORTH = "north";
	static const int BOAT_PRICE = 1500;
	static const int NORTH_BOAT_PRICE = 1275;	// 85% of the south's boat price (D19)
	static const int CARTON_CAP = 10;
	static const int DAY_HOURS = 24;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/outpost-buyer-rows";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The act: read the pack's rows through the buyer's own lookups.
		LF_BuyerDemandRow boat;
		LF_BuyerDemandRow northBoat;
		if (!RedProof())
		{
			boat = LF_OutpostBuyer.BoatRowOnly(SOUTH);
			northBoat = LF_OutpostBuyer.BoatRowFor(NORTH);
		}

		int crate = LF_OutpostBuyer.PriceAboveFence(LF_OutpostBuyer.FencePrice(), LF_OutpostBuyer.DEFAULT_PREMIUM_PCT);

		ctx.NotNull(boat, "the south buyer has a boat-crate row");
		if (boat)
		{
			ctx.EqualStr(LF_OutpostBuyer.BoatBuyerId(SOUTH), boat.m_sBuyer, "the boat row has its own purse");
			ctx.True(LF_Utils.SamePrefab(boat.m_sGood, LF_Contraband.ITEM), "the boat row buys the contraband crate");
			ctx.Equal(BOAT_PRICE, boat.m_iPrice, "the south buyer pays $1,500 for the boat crate");
			ctx.Equal(BOAT_PRICE, LF_OutpostBuyer.BoatRowFor(SOUTH).m_iPrice, "a boat crate at the south sells at the boat row");
		}

		// A convoy crate keeps its own price at both outposts: the boat price is not a convoy price.
		ctx.Equal(crate, LF_OutpostBuyer.RowFor(SOUTH).m_iPrice, "a convoy crate at the south still fetches the crate row");
		ctx.Equal(crate, LF_OutpostBuyer.RowFor(NORTH).m_iPrice, "a convoy crate at the north still fetches the crate row");
		ctx.NotNull(LF_OutpostBuyer.BoatRowOnly(NORTH), "the north buyer has a boat-crate row");
		ctx.NotNull(northBoat, "a boat crate at the north finds a row");
		if (northBoat)
		{
			ctx.EqualStr(LF_OutpostBuyer.BoatBuyerId(NORTH), northBoat.m_sBuyer, "the north boat row has its own purse");
			ctx.Equal(NORTH_BOAT_PRICE, northBoat.m_iPrice, "a boat crate at the north sells at the north boat row");
			ctx.Equal(BOAT_PRICE * 85 / 100, northBoat.m_iPrice, "the north boat row is 85% of the south's");
		}

		// Cartons: ten a day at each outpost.
		CartonCheck(ctx, SOUTH);
		CartonCheck(ctx, NORTH);
	}

	//------------------------------------------------------------------------------------------------
	protected void CartonCheck(LF_TestContext ctx, string outpostId)
	{
		LF_BuyerDemandRow row = LF_OutpostBuyer.GoodsRowFor(outpostId, CARTON);
		ctx.NotNull(row, outpostId + " buys cigarette cartons");
		if (!row)
			return;

		ctx.Equal(CARTON_CAP, row.m_iCap, outpostId + " takes ten cartons a day");
		ctx.Equal(DAY_HOURS, row.m_iPeriodHours, outpostId + " cartons: the cap is daily");
	}
}
