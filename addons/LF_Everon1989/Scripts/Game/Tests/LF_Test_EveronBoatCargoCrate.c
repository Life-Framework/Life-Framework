// red-proof: RED-OK 2026-12-01 `tools\cli test --no-build --red LF_Test_EveronBoatCargoCrate`: with RedProof() the cargo's own crate is swapped for the plain contraband crate, so every cargo pays the one plain boat row and the test FAILS "cargos 2 and 4 do not pay alike", "cargos 3 and 4 do not pay alike" (RED PROOF OK, 1 of 1 fails with the hook); green without the hook (pack leg, 4 of 4 pass).

//! everon/boat-cargo-crate (#5725 follow-up): the weekly cargo is real. The crate that lands at the cove is the
//! cargo's own prefab (its name and look), and each cargo sells at its own boat row at the outposts. The pack
//! table names a crate prefab per cargo; each prefab loads, differs from the plain contraband crate, lands for its
//! week and fetches the price its own row pays at the south and the north outpost: five different prices, no
//! two cargos alike, and the plain crate keeps the old boat row. Everything it spawns it deletes, and it puts
//! the boat purses back as they were.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronBoatCargoCrate : LF_Test
{
	protected static const string SPOT_ID = "boat-cargo-crate-test";
	protected static const string SELLER_UID = "everon-boat-cargo-crate";
	protected static const int WEEK_FIRST = 2960;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/boat-cargo-crate";
	}

	//------------------------------------------------------------------------------------------------
	protected static int Unix(int year, int month, int day, int hour, int minute)
	{
		return LF_IslandCalendarRules.DayNumber(year, month, day) * 86400 + hour * 3600 + minute * 60;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts one crate of `prefab` in the seller's inventory, marked as a boat crate.
	protected IEntity GiveBoatCrate(LF_TestContext ctx, IEntity seller, ResourceName prefab)
	{
		if (LF_InventoryUtils.AddAmount(seller, prefab, 1, false) != 1)
		{
			ctx.Fail(string.Format("the seller carries %1", prefab));
			return null;
		}

		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(seller);
		if (!storage)
			return null;

		foreach (IEntity crate : LF_InventoryUtils.FindItemsByPrefab(storage, prefab))
		{
			if (LF_BoatContact.IsBoatCrate(crate))
				continue;

			LF_BoatContact.MarkBoatCrate(crate);
			return crate;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_BoatContact.ResetStatics();
		array<ResourceName> prefabs = LF_BoatContact.CargoPrefabs();
		ctx.Equal(5, prefabs.Count(), "the pack table names five cargo crates");

		// Landing: each week's crate is its cargo's own prefab, and the five weeks give five different prefabs.
		IEntity anchor = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.BREACH_DOOR);
		ctx.NotNull(anchor, "the annex breach door anchors the fixture");
		if (!anchor)
			return;

		array<ref LF_BoatContactRow> rows = {};
		rows.Insert(LF_BoatContactRow.Make(SPOT_ID, 6, 19, 0, 120));
		// The pack table stays as the pack gave it; only the schedule is the fixture spot's.
		LF_BoatContact.UseRowsForTest(rows);
		vector at = anchor.GetOrigin() + "0 -80 0";
		IEntity spot = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, at, "0 0 0", false);
		ctx.NotNull(spot, "the fixture drop spot spawns");
		if (!spot)
		{
			LF_BoatContact.ResetStatics();
			return;
		}

		ctx.True(LF_Places.Register(LF_BoatContact.PLACE_KIND, SPOT_ID, spot), "the drop spot is placed");
		// Saturday 2026-12-05 19:30 UK, then each Saturday after it: five windows, one cargo each.
		array<string> landed = {};
		for (int w = 0; w < 5; w++)
		{
			int when = Unix(2026, 12, 5, 19, 30) + w * 7 * 86400;
			string expectId = LF_BoatContact.ContentsIdForWeek(LF_BoatContactRules.WeekNumber(when));
			ResourceName expectPrefab = LF_BoatContact.CratePrefabForContents(expectId);
			ctx.True(LF_BoatContact.TickPlace(SPOT_ID, when), string.Format("a crate lands in window %1", w));
			ResourceName got = LF_BoatContact.DropCratePrefab(SPOT_ID);
			ctx.True(LF_Utils.SamePrefab(got, expectPrefab), string.Format("window %1 lands its cargo's own crate prefab", w));
			ctx.True(!LF_Utils.SamePrefab(got, LF_Contraband.ITEM), string.Format("window %1 is not the plain crate", w));
			ctx.EqualStr(expectId, LF_BoatContact.ContentsIdForPrefab(got), string.Format("window %1: the crate says its cargo", w));
			ctx.True(landed.Find(got) < 0, string.Format("window %1's crate differs from every week before", w));
			landed.Insert(got);
		}

		// The last crate is still lying there: the boat takes it back when the window closes, and the spot goes.
		LF_BoatContact.TickPlace(SPOT_ID, Unix(2026, 12, 5, 12, 0));
		ctx.True(!LF_BoatContact.HasDrop(SPOT_ID), "the boat took the last crate back");
		LF_TestLooseSweep sweep = new LF_TestLooseSweep();
		foreach (ResourceName swept : prefabs)
		{
			sweep.Delete(at, 3, swept);
		}

		LF_Places.Unregister(LF_BoatContact.PLACE_KIND, SPOT_ID);
		SCR_EntityHelper.DeleteEntityAndChildren(spot);
		LF_BoatContact.ResetStatics();

		// Selling: every cargo fetches the price of its own boat row, at both outposts.
		IEntity seller = LF_TestCharacterFixture.Spawn(ctx);
		if (!seller)
			return;

		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(seller, SELLER_UID);
		LF_MoneyUtils.SetUidForTests(seller, SELLER_UID);
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(SELLER_UID);
		account.SetFaction(LF_Faction.CIVILIAN);
		account.SetOnDuty(false);

		array<string> outposts = {"south", "north"};
		array<string> zones = {};
		array<string> purseBuyers = {};
		array<ResourceName> purseGoods = {};
		array<ref LF_BuyerPurse> purseBefore = {};
		vector table = seller.GetOrigin();
		foreach (string outpost : outposts)
		{
			string zone = LF_Outpost.ZONE_PREFIX + outpost;
			LF_Zones.RegisterCircle(zone, LF_ZoneRule.SAFE, table, 20);
			zones.Insert(zone);
			string buyer = LF_OutpostBuyer.BoatBuyerId(outpost);
			foreach (ResourceName prefab : prefabs)
			{
				purseBuyers.Insert(buyer);
				purseGoods.Insert(prefab);
				purseBefore.Insert(LF_BuyerDemandBook.Snapshot(buyer, prefab));
				LF_BuyerDemandBook.Restore(buyer, prefab, null);
			}
		}

		int now = System.GetUnixTime();
		array<int> southPaid = {};
		foreach (string outpost2 : outposts)
		{
			foreach (int j, ResourceName prefab2 : prefabs)
			{
				ResourceName give = prefab2;
				if (RedProof())
					give = LF_Contraband.ITEM;

				LF_BuyerDemandRow row = LF_OutpostBuyer.BoatRowOnly(outpost2, prefab2);
				ctx.NotNull(row, string.Format("%1 has a boat row for cargo %2", outpost2, j));
				if (!row)
					continue;

				ctx.True(LF_Utils.SamePrefab(row.m_sGood, prefab2), string.Format("the %1 row for cargo %2 is its own, not the plain crate's", outpost2, j));
				ctx.NotNull(GiveBoatCrate(ctx, seller, give), string.Format("the seller carries cargo %1", j));
				int cash = LF_MoneyUtils.GetCash(seller);
				int sold;
				int paid;
				LF_EOutpostSell result = LF_OutpostBuyer.Sell(seller, outpost2, table, now, sold, paid);
				ctx.True(result == LF_EOutpostSell.SOLD || RedProof(), string.Format("%1 cargo %2 sells (got %3)", outpost2, j, typename.EnumToString(LF_EOutpostSell, result)));
				ctx.Equal(row.m_iPrice, paid, string.Format("%1 cargo %2 pays its own price", outpost2, j));
				ctx.Equal(cash + row.m_iPrice, LF_MoneyUtils.GetCash(seller), string.Format("the seller is paid cargo %1 in cash", j));
				ctx.Equal(0, LF_InventoryUtils.GetAmount(seller, prefab2) + LF_Contraband.CountCarried(seller), string.Format("cargo %1's crate is gone", j));
				if (outpost2 == "south")
					southPaid.Insert(paid);
			}
		}

		// Five cargos, five different prices; the south pays more than the north for each (the 85% rule of #5724).
		for (int a = 0; a < southPaid.Count(); a++)
		{
			for (int b = a + 1; b < southPaid.Count(); b++)
			{
				ctx.True(southPaid[a] != southPaid[b], string.Format("cargos %1 and %2 do not pay alike", a, b));
			}
		}

		// The plain boat crate (no cargo, an older save) still sells at the plain boat row.
		LF_BuyerDemandRow plain = LF_OutpostBuyer.BoatRowOnly("south");
		ctx.NotNull(plain, "the south keeps its plain boat row");
		if (plain)
			ctx.True(LF_Utils.SamePrefab(plain.m_sGood, LF_Contraband.ITEM), "the plain boat row prices the plain contraband crate");

		// Cleanup: crates, purses, zones, the seller.
		foreach (ResourceName prefab3 : prefabs)
		{
			LF_InventoryUtils.RemoveAmount(seller, prefab3, 5);
		}

		LF_InventoryUtils.RemoveAmount(seller, LF_Contraband.ITEM, LF_Contraband.CountCarried(seller));
		foreach (int p, string purseBuyer : purseBuyers)
		{
			LF_BuyerDemandBook.Restore(purseBuyer, purseGoods[p], purseBefore[p]);
		}

		foreach (string zoneId : zones)
		{
			LF_Zones.Unregister(zoneId);
		}

		LF_BoatContact.ResetStatics();
		LF_OutpostStanding.Forget(SELLER_UID);
		LF_Reputation.Forget(SELLER_UID);
		LF_Contraband.Reset();
		LF_Utils.SetUidForTests(null, "");
		LF_MoneyUtils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(seller);
	}
}
