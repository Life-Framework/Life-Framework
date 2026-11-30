// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_OutpostBoatCrateRow`: RED-OK outposts/boat-crate-row (RedProof leaves the boat row out, so the crate sells at the $230 crate row: "a second boat crate meets a full purse (got SOLD)", "the refused boat crate stays with the seller (expected 1, got 0)"); green with the row.
//! outposts/boat-crate-row (#5211, the lead's boat-crate decision of 2026-11-30): an outpost may price the weekly
//! boat crate on its own row, buyer "outpost:<id>:boat" (the boat crate is the convoy crate's prefab, so a row on
//! the plain buyer id would reprice every convoy crate there). A boat crate sells at that row's price and spends
//! that row's purse, never the convoy crate purse; with the boat purse spent a second boat crate is refused and kept.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_OutpostBoatCrateRow : LF_Test
{
	protected static const string SELLER_UID = "outpost-boat-crate-row";
	protected static const string OUTPOST_ID = "boat-crate-row-test";
	protected static const int BOAT_PRICE = 1500;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "outposts/boat-crate-row";
	}

	//------------------------------------------------------------------------------------------------
	//! Puts one contraband crate in the seller's inventory and marks it as a boat crate.
	protected IEntity GiveBoatCrate(LF_TestContext ctx, IEntity seller)
	{
		int before = LF_Contraband.CountCarried(seller);
		ctx.Equal(1, LF_InventoryUtils.AddAmount(seller, LF_Contraband.ITEM, 1, false), "the seller carries a crate");
		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(seller);
		if (!storage)
			return null;

		foreach (IEntity crate : LF_InventoryUtils.FindItemsByPrefab(storage, LF_Contraband.ITEM))
		{
			if (LF_BoatContact.IsBoatCrate(crate))
				continue;

			LF_BoatContact.MarkBoatCrate(crate);
			ctx.Equal(before + 1, LF_Contraband.CountCarried(seller), "one more crate is carried");
			return crate;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity seller = LF_TestCharacterFixture.Spawn(ctx);
		if (!seller)
			return;

		LF_Contraband.Reset();
		LF_BoatContact.ResetStatics();
		LF_Utils.SetUidForTests(seller, SELLER_UID);
		LF_MoneyUtils.SetUidForTests(seller, SELLER_UID);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(SELLER_UID);
		account.SetFaction(LF_Faction.CIVILIAN);
		account.SetOnDuty(false);

		// The outpost's boat row: one crate a day at $1,500, on its own purse.
		string boatBuyer = LF_OutpostBuyer.BoatBuyerId(OUTPOST_ID);
		string crateBuyer = LF_OutpostBuyer.BuyerId(OUTPOST_ID);
		LF_BuyerDemandConfig config = new LF_BuyerDemandConfig();
		config.m_aRows = {};
		if (!RedProof())
			config.m_aRows.Insert(LF_BuyerDemandRow.Make(boatBuyer, LF_Contraband.ITEM, 1, 0, BOAT_PRICE, "", 1, 24));
		LF_BuyerDemandConfig.UseForTest(config);

		LF_BuyerPurse boatBefore = LF_BuyerDemandBook.Snapshot(boatBuyer, LF_Contraband.ITEM);
		LF_BuyerPurse crateBefore = LF_BuyerDemandBook.Snapshot(crateBuyer, LF_Contraband.ITEM);
		LF_BuyerDemandBook.Restore(boatBuyer, LF_Contraband.ITEM, null);
		LF_BuyerDemandBook.Restore(crateBuyer, LF_Contraband.ITEM, null);

		string zone = LF_Outpost.ZONE_PREFIX + OUTPOST_ID;
		vector table = seller.GetOrigin();
		LF_Zones.RegisterCircle(zone, LF_ZoneRule.SAFE, table, 20);
		int now = System.GetUnixTime();

		ctx.EqualStr(boatBuyer, LF_OutpostBuyer.BoatRowFor(OUTPOST_ID).m_sBuyer, "a boat crate sells at the boat row");
		ctx.True(LF_OutpostBuyer.RowFor(OUTPOST_ID).m_iPrice < BOAT_PRICE, "a convoy crate keeps its own, lower price");

		ctx.NotNull(GiveBoatCrate(ctx, seller), "the seller carries a boat crate");
		int sold;
		int paid;
		int cash = LF_MoneyUtils.GetCash(seller);
		LF_EOutpostSell result = LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid);
		ctx.True(result == LF_EOutpostSell.SOLD, string.Format("the boat crate sells (got %1)", typename.EnumToString(LF_EOutpostSell, result)));
		ctx.Equal(BOAT_PRICE, paid, "the boat crate fetches $1,500");
		ctx.Equal(cash + BOAT_PRICE, LF_MoneyUtils.GetCash(seller), "the seller is paid $1,500 in cash");
		ctx.Equal(0, LF_Contraband.CountCarried(seller), "the boat crate is gone");

		LF_BuyerPurse boatPurse = LF_BuyerDemandBook.Snapshot(boatBuyer, LF_Contraband.ITEM);
		ctx.True(boatPurse && boatPurse.m_iRemaining == 0, "the sale spent the boat purse");
		ctx.True(LF_BuyerDemandBook.Snapshot(crateBuyer, LF_Contraband.ITEM) == null, "the convoy crate purse is untouched");

		// The boat purse is spent: a second boat crate the same day is refused and stays.
		ctx.NotNull(GiveBoatCrate(ctx, seller), "the seller carries a second boat crate");
		cash = LF_MoneyUtils.GetCash(seller);
		result = LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid);
		ctx.True(result == LF_EOutpostSell.BUYER_FULL, string.Format("a second boat crate meets a full purse (got %1)", typename.EnumToString(LF_EOutpostSell, result)));
		ctx.Equal(cash, LF_MoneyUtils.GetCash(seller), "the refused crate pays nothing");
		ctx.Equal(1, LF_Contraband.CountCarried(seller), "the refused boat crate stays with the seller");

		// Cleanup: the crates, the purses, the config, the zone and the seller.
		LF_InventoryUtils.RemoveAmount(seller, LF_Contraband.ITEM, LF_Contraband.CountCarried(seller));
		LF_BuyerDemandBook.Restore(boatBuyer, LF_Contraband.ITEM, boatBefore);
		LF_BuyerDemandBook.Restore(crateBuyer, LF_Contraband.ITEM, crateBefore);
		LF_BuyerDemandConfig.Reload();
		LF_BoatContact.ResetStatics();
		LF_Zones.Unregister(zone);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(null, "");
		LF_MoneyUtils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(seller);
	}
}
