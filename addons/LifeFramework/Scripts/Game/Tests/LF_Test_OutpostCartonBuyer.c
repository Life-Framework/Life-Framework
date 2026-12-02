// red-proof: RED-OK 2026-11-30 `tools\cli test --no-build --red LF_Test_OutpostCartonBuyer`: with RedProof() (tier 1) it FAILS "a tier-2 seller sells without a convoy run", "the purse is empty after six (expected 0, got -1)" and "the seventh stays with the seller (expected 1, got 7)"; green without the hook.

//! outposts/carton-buyer (#5272, SO-10): an outpost buys a good other than the convoy crate (the pack's
//! cigarette carton; here an apple stands in, so the core test names no pack file) with no convoy run,
//! one unit a sale, only from a seller at underworld tier 2 or above, and only while its demand purse
//! (LF_BuyerDemand) has room: 6 a day at $190 in this row, the south outpost's pack row. A failed removal
//! puts the cash and the purse back; the crate path still needs a run. RedProof() sells at tier 1, so
//! the tier-2 sale is refused and every sale assertion fails.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_OutpostCartonBuyer : LF_Test
{
	protected static const string SELLER_UID = "outpost-carton-buyer";
	protected static const string OUTPOST_ID = "carton-test";
	protected static const ResourceName GOOD = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const int PRICE = 190;
	protected static const int CAP = 6;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "outposts/carton-buyer";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Cleanup(IEntity seller, string zone)
	{
		LF_OutpostBuyer.FailRemovalForTests(false);
		LF_LaunderConfig.ClearCrimePaysMarkedForTests();
		LF_InventoryUtils.RemoveAmount(seller, GOOD, LF_InventoryUtils.GetAmount(seller, GOOD));
		LF_InventoryUtils.RemoveAmount(seller, LF_Contraband.ITEM, LF_Contraband.CountCarried(seller));
		LF_BuyerDemandBook.Restore(LF_OutpostBuyer.BuyerId(OUTPOST_ID), GOOD, null);
		LF_BuyerDemandConfig.Reload();
		LF_Zones.Unregister(zone);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(null, "");
		LF_MoneyUtils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(seller);
	}

	//------------------------------------------------------------------------------------------------
	protected static int Remaining()
	{
		LF_BuyerPurse purse = LF_BuyerDemandBook.Snapshot(LF_OutpostBuyer.BuyerId(OUTPOST_ID), GOOD);
		if (!purse)
			return -1;

		return purse.m_iRemaining;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity seller = LF_TestCharacterFixture.Spawn(ctx);
		if (!seller)
			return;

		string buyerId = LF_OutpostBuyer.BuyerId(OUTPOST_ID);
		LF_BuyerDemandConfig config = new LF_BuyerDemandConfig();
		config.m_aRows = {};
		config.m_aRows.Insert(LF_BuyerDemandRow.Make(buyerId, GOOD, CAP, 0, PRICE, "", 1, 24));
		config.Sanitize();
		LF_BuyerDemandConfig.UseForTest(config);
		LF_BuyerDemandBook.Restore(buyerId, GOOD, null);

		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(seller, SELLER_UID);
		LF_MoneyUtils.SetUidForTests(seller, SELLER_UID);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_LaunderConfig.SetCrimePaysMarkedForTests(false);
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(SELLER_UID);
		account.SetFaction(LF_Faction.CIVILIAN);
		account.SetOnDuty(false);

		string zone = LF_Outpost.ZONE_PREFIX + OUTPOST_ID;
		vector table = seller.GetOrigin();
		LF_Zones.RegisterCircle(zone, LF_ZoneRule.SAFE, table, 20);

		ctx.Equal(CAP + 1, LF_InventoryUtils.AddAmount(seller, GOOD, CAP + 1, false), "the seller carries seven of the good");
		ctx.EqualStr(GOOD, LF_OutpostBuyer.CarriedGood(seller, OUTPOST_ID), "the outpost's sell row offers the carried good");
		ctx.True(LF_OutpostBuyer.GoodsRowFor(OUTPOST_ID, LF_Contraband.ITEM) == null, "the crate is never a goods row");

		int now = System.GetUnixTime();
		int sold;
		int paid;
		int cash = LF_MoneyUtils.GetCash(seller);

		// A tier-1 seller is refused: no money, the good stays, the purse untouched.
		ctx.True(LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, 1, now, sold, paid) == LF_EOutpostSell.BELOW_TIER, "a tier-1 seller is refused");
		ctx.Equal(cash, LF_MoneyUtils.GetCash(seller), "the tier-1 seller is paid nothing");
		ctx.Equal(CAP + 1, LF_InventoryUtils.GetAmount(seller, GOOD), "the tier-1 seller keeps the good");
		ctx.Equal(-1, Remaining(), "a refused seller leaves the purse untouched");

		int tier = 2;
		if (RedProof())
			tier = 1;

		// A tier-2 seller sells one at the row's price, once; the purse counts down.
		ctx.True(LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, tier, now, sold, paid) == LF_EOutpostSell.SOLD, "a tier-2 seller sells without a convoy run");
		ctx.Equal(1, sold, "one unit a sale");
		ctx.Equal(PRICE, paid, "the outpost pays the row's price");
		ctx.Equal(cash + PRICE, LF_MoneyUtils.GetCash(seller), "the seller is paid once, in cash");
		ctx.Equal(CAP, LF_InventoryUtils.GetAmount(seller, GOOD), "the sold unit leaves the inventory");
		ctx.Equal(CAP - 1, Remaining(), "the purse counts down by one");

		// A failed removal puts the cash and the purse back; the good stays.
		cash = LF_MoneyUtils.GetCash(seller);
		LF_OutpostBuyer.FailRemovalForTests(true);
		ctx.True(LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, tier, now, sold, paid) == LF_EOutpostSell.NOT_REMOVED, "a failed removal fails the sale");
		LF_OutpostBuyer.FailRemovalForTests(false);
		ctx.Equal(cash, LF_MoneyUtils.GetCash(seller), "a failed removal takes the cash back");
		ctx.Equal(CAP, LF_InventoryUtils.GetAmount(seller, GOOD), "a failed removal keeps the good with the seller");
		ctx.Equal(CAP - 1, Remaining(), "a failed removal puts the purse back");

		// Five more fill the day's demand of six; where crime pays marked notes, so does the outpost.
		LF_LaunderConfig.SetCrimePaysMarkedForTests(true);
		int markedBefore = LF_MarkedCash.Count(seller);
		int more = 0;
		for (int i = 0; i < CAP - 1; i++)
		{
			if (LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, tier, now, sold, paid) == LF_EOutpostSell.SOLD)
				more++;
		}

		LF_LaunderConfig.SetCrimePaysMarkedForTests(false);
		ctx.Equal(CAP - 1, more, "the outpost takes six in the day");
		ctx.Equal(markedBefore + (CAP - 1) * PRICE, LF_MarkedCash.Count(seller), "with marked notes on, the outpost pays in marked notes");
		LF_MarkedCash.Take(seller, LF_MarkedCash.Count(seller) - markedBefore, "test-cleanup");
		ctx.Equal(0, Remaining(), "the purse is empty after six");

		// The seventh in 24 hours is refused with no money moved.
		cash = LF_MoneyUtils.GetCash(seller);
		ctx.True(LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, tier, now, sold, paid) == LF_EOutpostSell.BUYER_FULL, "the seventh in 24 hours is refused");
		ctx.Equal(cash, LF_MoneyUtils.GetCash(seller), "the seventh pays nothing");
		ctx.Equal(1, LF_InventoryUtils.GetAmount(seller, GOOD), "the seventh stays with the seller");

		// An on-duty officer is refused as before.
		account.SetFaction(LF_Faction.POLICE);
		account.SetOnDuty(true);
		ctx.True(LF_OutpostBuyer.SellGood(seller, OUTPOST_ID, GOOD, table, tier, now, sold, paid) == LF_EOutpostSell.REFUSED_OFFICER, "an on-duty officer is refused");
		account.SetOnDuty(false);
		account.SetFaction(LF_Faction.CIVILIAN);

		// The crate path is unchanged: a crate with no convoy run fetches nothing, whatever the tier.
		LF_InventoryUtils.AddAmount(seller, LF_Contraband.ITEM, 1, false);
		ctx.True(LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid) == LF_EOutpostSell.NO_RUN, "the crate still needs a convoy run");
		ctx.Equal(cash, LF_MoneyUtils.GetCash(seller), "the crate with no run pays nothing");

		Cleanup(seller, zone);
	}
}
