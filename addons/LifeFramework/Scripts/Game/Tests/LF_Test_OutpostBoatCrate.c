// red-proof: 2026-11-30 `tools\cli test --no-build --only LF_Test_OutpostBoatCrate` on the unfixed code (before #5577) FAILS "the boat crate sells without a run (got NO_RUN)", "one boat crate sold (expected 1, got 0)" and "the boat crate is gone, the plain crate is left (expected 1, got 2)"; green with the boat-crate mark.

//! outposts/boat-crate (#5577): the boat crate IS the run. A crate the weekly boat contact landed
//! (LF_BoatContact.TickPlace) sells once at the outpost buyer with no convoy run and no gang, at the buyer's
//! row price; a plain contraband crate carried beside it, with no run, is still refused (NO_RUN) and stays
//! with the seller. The test deletes what it spawns.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_OutpostBoatCrate : LF_Test
{
	protected static const string SELLER_UID = "outpost-boat-crate";
	protected static const string OUTPOST_ID = "boat-crate-test";
	protected static const string SPOT_ID = "boat-crate-test-spot";

	protected ref array<IEntity> m_aSeen = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "outposts/boat-crate";
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectCrate(IEntity entity)
	{
		if (entity && !entity.GetParent() && entity.GetPrefabData() && LF_Utils.SamePrefab(entity.GetPrefabData().GetPrefabName(), LF_Contraband.ITEM))
			m_aSeen.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup(IEntity seller, IEntity spot, vector at, string zone, string buyerId, LF_BuyerPurse purseBefore)
	{
		if (seller)
			LF_InventoryUtils.RemoveAmount(seller, LF_Contraband.ITEM, LF_Contraband.CountCarried(seller));

		LF_TestLooseSweep sweep = new LF_TestLooseSweep();
		sweep.Delete(at, 3, LF_Contraband.ITEM);
		if (spot)
			SCR_EntityHelper.DeleteEntityAndChildren(spot);

		LF_Places.Unregister(LF_BoatContact.PLACE_KIND, SPOT_ID);
		LF_BoatContact.ResetStatics();
		LF_BuyerDemandBook.Restore(buyerId, LF_Contraband.ITEM, purseBefore);
		LF_Zones.Unregister(zone);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(null, "");
		LF_MoneyUtils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(seller);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity anchor = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.BREACH_DOOR);
		ctx.NotNull(anchor, "the annex breach door anchors the drop spot");
		if (!anchor)
			return;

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

		string buyerId = LF_OutpostBuyer.BuyerId(OUTPOST_ID);
		LF_BuyerPurse purseBefore = LF_BuyerDemandBook.Snapshot(buyerId, LF_Contraband.ITEM);
		string zone = LF_Outpost.ZONE_PREFIX + OUTPOST_ID;
		vector table = seller.GetOrigin();
		LF_Zones.RegisterCircle(zone, LF_ZoneRule.SAFE, table, 20);

		int now = System.GetUnixTime();
		LF_BuyerDemandRow live = LF_OutpostBuyer.RowFor(OUTPOST_ID);
		LF_BuyerDemandBook.Restore(buyerId, LF_Contraband.ITEM, LF_BuyerPurse.Make(live, live.m_iCap, now));

		// The boat lands its crate at a test spot (Saturday 2026-12-05 19:00 GMT is inside the window).
		vector at = anchor.GetOrigin() + "0 -80 0";
		IEntity spot = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, at, "0 0 0", false);
		ctx.NotNull(spot, "the fixture drop spot spawns");
		if (!spot)
		{
			Cleanup(seller, null, at, zone, buyerId, purseBefore);
			return;
		}

		array<ref LF_BoatContactRow> rows = {};
		rows.Insert(LF_BoatContactRow.Make(SPOT_ID, 6, 19, 0, 120));
		LF_BoatContact.UseRowsForTest(rows);
		LF_Places.Register(LF_BoatContact.PLACE_KIND, SPOT_ID, spot);
		int open = LF_IslandCalendarRules.DayNumber(2026, 12, 5) * 86400 + 19 * 3600;
		ctx.True(LF_BoatContact.TickPlace(SPOT_ID, open + 10), "the boat lands a crate");

		m_aSeen.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(at, 3, CollectCrate);
		ctx.Equal(1, m_aSeen.Count(), "one landed crate lies at the spot");
		if (m_aSeen.Count() != 1)
		{
			Cleanup(seller, spot, at, zone, buyerId, purseBefore);
			return;
		}

		// A plain crate first: no run, no boat, refused and kept.
		ctx.Equal(1, LF_InventoryUtils.AddAmount(seller, LF_Contraband.ITEM, 1, false), "the seller carries a plain crate");
		int sold;
		int paid;
		int cashBefore = LF_MoneyUtils.GetCash(seller);
		ctx.True(LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid) == LF_EOutpostSell.NO_RUN, "a plain crate with no run is refused");
		ctx.Equal(cashBefore, LF_MoneyUtils.GetCash(seller), "the refused plain crate pays nothing");
		ctx.Equal(1, LF_Contraband.CountCarried(seller), "the plain crate stays with the seller");

		// The crew lifts the boat crate (the same entity moves into the inventory).
		IEntity boatCrate = m_aSeen[0];
		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(seller);
		ctx.True(storage && storage.TryInsertItem(boatCrate), "the seller lifts the boat crate");
		ctx.Equal(2, LF_Contraband.CountCarried(seller), "the seller now carries two crates");

		// The boat crate sells with no convoy run, at the buyer's row price.
		LF_EOutpostSell result = LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid);
		ctx.True(result == LF_EOutpostSell.SOLD, string.Format("the boat crate sells without a run (got %1)", typename.EnumToString(LF_EOutpostSell, result)));
		ctx.Equal(1, sold, "one boat crate sold");
		ctx.Equal(live.m_iPrice, paid, "the boat crate fetches the buyer's row price");
		ctx.Equal(cashBefore + live.m_iPrice, LF_MoneyUtils.GetCash(seller), "the seller is paid in cash");
		ctx.Equal(1, LF_Contraband.CountCarried(seller), "the boat crate is gone, the plain crate is left");

		// Once per crate: the plain crate left over is still refused.
		cashBefore = LF_MoneyUtils.GetCash(seller);
		ctx.True(LF_OutpostBuyer.Sell(seller, OUTPOST_ID, table, now, sold, paid) == LF_EOutpostSell.NO_RUN, "the plain crate left over is still refused");
		ctx.Equal(cashBefore, LF_MoneyUtils.GetCash(seller), "the second sale pays nothing");
		ctx.Equal(1, LF_Contraband.CountCarried(seller), "the plain crate still stays with the seller");

		Cleanup(seller, spot, at, zone, buyerId, purseBefore);
	}
}
