// red-proof (whole-load row, #5397): `RedProof()` skips LF_TraderSale.SellRow, so "the row sells the whole load into full
// pockets" fails; the unfixed row sold 1 unit off the load (Sell(..., 1)), which the same full pockets refuse.
// 2026-11-30 `test --no-build --red LF_Test_GoodsCrate`: RED PROOF OK (all 1 listed test(s) fail with the hook on).
// red-proof: the crate fill is a new entry point (RedProof() skips the pack and the sale, so "the packed crate is on the
// shoulder" and "sell all pays the crate's 10 bars" fail); the overflow half is a bug fix whose asserts fail on the
// unfixed LF_HaulSack.Open, which deleted the sack and dropped the pieces at the feet. 2026-11-30 `test --no-build --red
// LF_Test_GoodsCrate`: RED PROOF OK (red: "the crate sells and feeds as iron bars", "no bar is left on the ground").
//! Goods crates (#5397): a crate holds a station's product in ladder units (iron bars 10, planks 8, apple juice 10).
//! The furnace, the sawmill and the juicer offer "Pack a crate"; the furnace counts the bars lying at its feet, so 9
//! are refused in words and 10 pack a crate onto the shoulder and leave none on the ground. A buyer of iron bars takes
//! the crate as its 10 bars at the bar's own row. A sack opened into full pockets (a feed, a "Sell 1") stays closed:
//! nothing drops, the seller keeps the cash they had and the sack stays on the shoulder.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_GoodsCrate : LF_Test
{
	protected static const ResourceName BAR_CRATE = "{714A78DDE4D2E0C2}Prefabs/Items/Haul/LF_IronBarCrate.et";
	protected static const ResourceName PLANK_CRATE = "{FD97763E5E2FA8D9}Prefabs/Items/Haul/LF_PlankCrate.et";
	protected static const ResourceName JUICE_CRATE = "{A5006012B5EE7C78}Prefabs/Items/Haul/LF_JuiceCrate.et";
	protected static const ResourceName FURNACE = "{B63FA2F04B5A5B00}Prefabs/Processor/Furnace.et";
	protected static const ResourceName SAWMILL = "{61418A72BA63D059}Prefabs/Processor/Sawmill.et";
	protected static const ResourceName JUICER = "{1DD3BF6A1A249CDE}Prefabs/Processor/AppleJuicer.et";
	protected static const ResourceName BAR = "{BCD1E8CD7F975074}Prefabs/Resources/Mining/IronBar.et";
	protected static const ResourceName PLANK = "{45D1B36F99DD2FC3}Prefabs/Resources/WoodCutting/WoodPlank.et";
	protected static const ResourceName JUICE = "{1DBD99E6347DE1AD}Prefabs/Items/Drinks/AppleJuice.et";
	protected static const ResourceName ORE_SACK = "{AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et";
	protected static const ResourceName NUGGET = "{6853E2E2AE878611}Prefabs/Resources/Mining/IronNugget.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "carry/goods-crate";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Holds(ctx, BAR_CRATE, BAR, 10, "an iron bar crate");
		Holds(ctx, PLANK_CRATE, PLANK, 8, "a plank crate");
		Holds(ctx, JUICE_CRATE, JUICE, 10, "a juice crate");

		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		ctx.NotNull(user, "the worker spawns");
		if (!user)
			return;

		// Everything stands beside the fixture's free spot, never at a town coordinate.
		vector spot = user.GetOrigin();
		ctx.True(StationPacks(SAWMILL, PLANK_CRATE, spot), "the sawmill packs plank crates");
		ctx.True(StationPacks(JUICER, JUICE_CRATE, spot), "the juicer packs juice crates");

		IEntity furnace = LF_Utils.SpawnEntityPrefab(FURNACE, spot + "0 0 -8");
		ctx.NotNull(furnace, "the furnace spawns");
		if (furnace)
		{
			user.SetOrigin(furnace.GetOrigin() + "1.2 0 0");
			user.Update();
			Pack(ctx, furnace, user);
			Sell(ctx, user);
		}

		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		user.SetOrigin(spot);
		user.Update();
		Overflow(ctx, user);

		carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		WholeRow(ctx, user, spot);

		carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		LF_TestCharacterFixture.Delete(user);
		SCR_EntityHelper.DeleteEntityAndChildren(furnace);
	}

	//------------------------------------------------------------------------------------------------
	protected void Holds(LF_TestContext ctx, ResourceName crate, ResourceName good, int units, string what)
	{
		int amount;
		ctx.True(LF_Utils.SamePrefab(good, LF_HaulSack.PrefabContent(crate, amount)), what + " holds its good");
		ctx.Equal(units, amount, what + " holds " + units.ToString());
		ctx.True(LF_HaulSack.IsCratePrefab(crate), what + " is a crate (kind crate, so it rides the trunk rung)");
	}

	//------------------------------------------------------------------------------------------------
	protected bool StationPacks(ResourceName stationPrefab, ResourceName crate, vector spot)
	{
		IEntity station = LF_Utils.SpawnEntityPrefab(stationPrefab, spot + "0 0 -16");
		LF_SackFillAction action = LF_SackFillAction.Cast(LF_TestActionFinder.Find(station, LF_SackFillAction));
		bool packs = action && LF_Utils.SamePrefab(crate, action.GetSackPrefab()) && action.GetGroundRadius() > 0;
		SCR_EntityHelper.DeleteEntityAndChildren(station);
		return packs;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropBars(IEntity furnace, int count)
	{
		for (int i = 0; i < count; i++)
		{
			// What the furnace's own process does with each bar it drops.
			LF_ProcessDrop.Mark(LF_Utils.SpawnEntityPrefab(BAR, furnace.GetOrigin() + Vector(-0.6 + 0.12 * i, 0.3, 1.6)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Deletes every free bar near \p furnace (a failed pack must not leave them in the world).
	protected void SweepBars(IEntity furnace)
	{
		array<IEntity> found = {};
		LF_HaulGroundQuery query = new LF_HaulGroundQuery();
		query.Find(furnace.GetOrigin(), 6, BAR, found);
		foreach (IEntity e : found)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(e);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Pack(LF_TestContext ctx, IEntity furnace, IEntity user)
	{
		LF_SackFillAction action = LF_SackFillAction.Cast(LF_TestActionFinder.Find(furnace, LF_SackFillAction));
		ctx.NotNull(action, "the furnace offers Pack a crate");
		if (!action)
			return;

		ctx.True(LF_Utils.SamePrefab(BAR_CRATE, action.GetSackPrefab()), "the furnace packs iron bar crates");
		float radius = action.GetGroundRadius();
		// A bar the furnace did not drop (a store shelf's stock, a placed prop) is never taken.
		IEntity stock = LF_Utils.SpawnEntityPrefab(BAR, furnace.GetOrigin() + "0.6 0.3 1.6");
		EntityID stockId = EntityID.INVALID;
		if (stock)
			stockId = stock.GetID();
		ctx.Equal(0, LF_HaulSack.GroundUnits(furnace.GetOrigin(), radius, BAR), "the server counts no bar the furnace did not drop");
		DropBars(furnace, 9);
		ctx.Equal(9, LF_HaulSack.GroundUnits(furnace.GetOrigin(), radius, BAR), "fixture: 9 bars lie at the furnace");
		ctx.True(action.CanBeShownScript(user), "the pack shows while the shoulder is free");
		ctx.False(action.CanBePerformedScript(user), "9 bars cannot pack a crate");
		ctx.Equal(LF_EHaulSackRefusal.SHORT, LF_HaulSack.ServerFill(user, BAR_CRATE, furnace, radius), "the server refuses 9 as short");
		ctx.EqualStr("#LF-HaulSack_ShortCrate", LF_HaulSack.RefusalKey(LF_EHaulSackRefusal.SHORT, true), "a short crate has its own words");
		ctx.Equal(9, LF_HaulSack.GroundUnits(furnace.GetOrigin(), radius, BAR), "a refused pack leaves the 9 bars");

		DropBars(furnace, 1);
		ctx.True(action.CanBePerformedScript(user), "10 bars at the furnace can pack a crate");
		vector at = user.GetOrigin();
		user.SetOrigin(furnace.GetOrigin() + Vector(radius + LF_HaulSack.FILL_REACH_M + 3, 0, 0));
		user.Update();
		ctx.Equal(LF_EHaulSackRefusal.TOO_FAR, LF_HaulSack.ServerFill(user, BAR_CRATE, furnace, radius), "the server refuses a packer away from the furnace");
		user.SetOrigin(at);
		user.Update();
		if (!RedProof())
			action.PerformAction(furnace, user);

		IEntity crate = LF_ShoulderCarry.Carried(user);
		ctx.True(crate && LF_Utils.SamePrefab(BAR_CRATE, LF_Utils.GetPrefabName(crate)), "the packed crate is on the shoulder");
		ctx.Equal(10, LF_HaulSack.PiecesOf(crate), "the crate holds 10 bars");
		ctx.True(LF_Utils.SamePrefab(BAR, LF_HaulSack.GoodOf(crate)), "the crate sells and feeds as iron bars");
		ctx.Equal(0, LF_HaulSack.GroundUnits(furnace.GetOrigin(), radius, BAR), "no bar is left on the ground");
		ctx.True(LF_VehicleLoad.IsChainGood(crate), "the crate is a chain good for the trunk");
		ctx.True(stockId != EntityID.INVALID && GetGame().GetWorld().FindEntityByID(stockId) != null, "the bar the furnace did not drop is still there");
		// The truck bed keeps only the kind and gives back an empty crate, so it does not take a filled one.
		ctx.Equal(-1, LF_CargoBed.KindIndexOf(crate), "a truck bed does not take a filled crate");
		IEntity empty = LF_Utils.SpawnEntityPrefab("{70C382293F129701}Prefabs/Items/Haul/LF_GoodsCrate.et", furnace.GetOrigin() + "0 0.3 -2");
		ctx.True(LF_CargoBed.KindIndexOf(empty) >= 0, "the bed still takes the plain goods crate");
		SCR_EntityHelper.DeleteEntityAndChildren(empty);
		SweepBars(furnace);
		IEntity left = GetGame().GetWorld().FindEntityByID(stockId);
		if (left)
			SCR_EntityHelper.DeleteEntityAndChildren(left);
	}

	//------------------------------------------------------------------------------------------------
	protected LF_TraderItem AddRow(LF_TraderManagerComponent trader, ResourceName good, int value)
	{
		LF_TraderItem row = new LF_TraderItem();
		row.m_ItemPrefab = good;
		row.m_ValuePerItem = value;
		trader.m_aTradableItems.Insert(row);
		return row;
	}

	//------------------------------------------------------------------------------------------------
	protected void Sell(LF_TestContext ctx, IEntity user)
	{
		IEntity traderOwner = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.APPLE_TRADE_CONTAINER);
		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		ctx.NotNull(trader, "Annex_AppleTradeContainer is a trader");
		IEntity crate = LF_ShoulderCarry.Carried(user);
		if (!trader || !crate)
			return;

		// The buyer takes iron bars at their own row; nothing prices the crate.
		LF_TraderItem row = AddRow(trader, BAR, 7);
		vector home = user.GetOrigin();
		user.SetOrigin(traderOwner.GetOrigin() + "1.5 0.1 0");
		user.Update();

		int startCash = LF_MoneyUtils.GetCash(user);
		int worth = LF_TraderSale.QuoteUnits(trader, BAR, 10, System.GetUnixTime());
		ctx.True(worth > 0, "fixture: 10 iron bars are worth something here");
		// The bar row on a carried crate reads "Sell the whole crate" and sells it whole, priced as its 10 bars.
		ctx.True(LF_TraderSellRows.LoadOf(user, BAR) == crate, "the iron bar row finds the crate to sell whole");
		ctx.EqualStr("#LF-Trader_LoadCrate", LF_TraderSellRows.LoadNounKey(crate), "a goods crate reads as a crate");
		ctx.Equal(0, LF_TraderSale.RowUnits(crate), "the row takes the whole crate");
		array<string> goods = {};
		array<int> onePrices = {};
		array<int> allPrices = {};
		array<int> loadPrices = {};
		ctx.True(LF_TraderSale.Quote(user, traderOwner, goods, onePrices, allPrices, loadPrices), "the seller gets a quote");
		ctx.True(loadPrices.Count() == 1 && loadPrices[0] == worth, "the whole crate is quoted at its 10 bars");
		int paid;
		if (!RedProof())
			paid = LF_TraderSale.SellAll(user, traderOwner, true);

		ctx.Equal(worth, paid, "sell all pays the crate's 10 bars");
		ctx.Equal(startCash + worth, LF_MoneyUtils.GetCash(user), "the cash moved by that much");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the sold crate left the shoulder");

		trader.m_aTradableItems.RemoveItem(row);
		user.SetOrigin(home);
		user.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void Overflow(LF_TestContext ctx, IEntity user)
	{
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(user);
		ctx.NotNull(manager, "the worker has an inventory");
		if (!manager)
			return;

		// Pockets full of iron ore: the fixture adds until the inventory refuses.
		LF_InventoryUtils.AddAmount(manager, NUGGET, 400, false);
		int held = LF_InventoryUtils.GetAmount(manager, NUGGET);
		ctx.True(held > 0, "fixture: the pockets hold iron ore");
		ctx.Equal(0, LF_InventoryUtils.AddAmount(manager, NUGGET, 1, false), "fixture: the pockets are full");

		IEntity sack = LF_Utils.SpawnEntityPrefab(ORE_SACK, user.GetOrigin() + "0.5 0.4 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, sack), "fixture: an ore sack on the shoulder");

		ctx.Equal(-1, LF_HaulSack.Open(manager, sack), "a sack does not open into full pockets");
		IEntity still = LF_ShoulderCarry.Carried(user);
		ctx.True(still && LF_HaulSack.PiecesOf(still) == 10, "the closed sack stays on the shoulder with its 10 pieces");
		ctx.Equal(held, LF_InventoryUtils.GetAmount(manager, NUGGET), "the pockets hold what they held");
		ctx.Equal(0, LF_HaulSack.GroundUnits(user.GetOrigin(), 4, NUGGET), "nothing dropped at the feet");
		ctx.EqualStr("#LF-HaulSack_NoRoom", LF_HaulSack.RefusalKey(LF_EHaulSackRefusal.NO_ROOM), "the refusal has its words");

		ctx.Equal(0, LF_HaulSack.OpenFor(manager, NUGGET, held + 5), "a feed opens no sack into full pockets");
		ctx.True(LF_ShoulderCarry.Carried(user) != null, "the sack is still closed after the feed");

		// A "Sell 1" off the sack would leave 9 loose pieces that do not fit: the sale is undone, not dropped.
		IEntity traderOwner = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.APPLE_TRADE_CONTAINER);
		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		if (trader)
		{
			LF_TraderItem row = AddRow(trader, NUGGET, 3);
			vector home = user.GetOrigin();
			user.SetOrigin(traderOwner.GetOrigin() + "1.5 0.1 0");
			user.Update();
			int cash = LF_MoneyUtils.GetCash(user);
			IEntity carried = LF_ShoulderCarry.Carried(user);
			LF_ETraderSale one = LF_TraderSale.Sell(user, carried, traderOwner, true, 1);
			ctx.True(one != LF_ETraderSale.SOLD, "Sell 1 off a sack into full pockets is refused");
			ctx.Equal(cash, LF_MoneyUtils.GetCash(user), "the refused sale pays nothing");
			ctx.True(LF_ShoulderCarry.Carried(user) != null, "the sack is still on the shoulder");
			ctx.Equal(0, LF_HaulSack.GroundUnits(user.GetOrigin(), 4, NUGGET), "nothing dropped at the trader");
			trader.m_aTradableItems.RemoveItem(row);
			user.SetOrigin(home);
			user.Update();
		}

		LF_InventoryUtils.RemoveAmount(manager, NUGGET, held);
	}

	//------------------------------------------------------------------------------------------------
	//! The first row a player picks on a carried load works: with the pockets full (of bars, so no loose ore is carried and
	//! the iron ore row is the load's), the row reads and sells the whole sack at its 10 pieces' price, no second money path.
	protected void WholeRow(LF_TestContext ctx, IEntity user, vector spot)
	{
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(user);
		IEntity traderOwner = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.APPLE_TRADE_CONTAINER);
		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		ctx.True(manager != null && trader != null, "fixture: an inventory and a trader");
		if (!manager || !trader)
			return;

		LF_InventoryUtils.AddAmount(manager, BAR, 400, false);
		int held = LF_InventoryUtils.GetAmount(manager, BAR);
		ctx.True(held > 0, "fixture: the pockets hold iron bars");
		ctx.Equal(0, LF_InventoryUtils.AddAmount(manager, NUGGET, 1, false), "fixture: no room left for one more piece");
		IEntity sack = LF_Utils.SpawnEntityPrefab(ORE_SACK, user.GetOrigin() + "0.5 0.4 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, sack), "fixture: an ore sack on the shoulder");

		LF_TraderItem row = AddRow(trader, NUGGET, 3);
		vector home = user.GetOrigin();
		user.SetOrigin(traderOwner.GetOrigin() + "1.5 0.1 0");
		user.Update();
		int cash = LF_MoneyUtils.GetCash(user);

		// Sell 1 off this sack would leave 9 pieces that do not fit; the row sells the whole load instead.
		ctx.Equal(1, LF_TraderSale.RowUnits(null), "a row off a missing item takes one unit");
		ctx.Equal(0, LF_TraderSale.RowUnits(sack), "a row off a sack takes the whole load");
		ctx.True(LF_TraderSellRows.LoadOf(user, NUGGET) == sack, "the iron ore row finds the load to sell whole");
		ctx.EqualStr("#LF-Trader_LoadSack", LF_TraderSellRows.LoadNounKey(sack), "an ore sack reads as a sack");
		array<string> goods = {};
		array<int> onePrices = {};
		array<int> allPrices = {};
		array<int> loadPrices = {};
		ctx.True(LF_TraderSale.Quote(user, traderOwner, goods, onePrices, allPrices, loadPrices), "the seller gets a quote");
		int worth = LF_TraderSale.QuoteUnits(trader, NUGGET, 10, System.GetUnixTime());
		ctx.True(worth > 0, "fixture: the whole sack is worth something");
		ctx.True(loadPrices.Count() == 1 && loadPrices[0] == worth, "the quote prices the whole load at its pieces' price");
		LF_ETraderSale whole = LF_ETraderSale.NOT_SERVER;
		if (!RedProof())
			whole = LF_TraderSale.SellRow(user, sack, traderOwner);

		ctx.True(whole == LF_ETraderSale.SOLD, "the row sells the whole load into full pockets");
		ctx.Equal(cash + worth, LF_MoneyUtils.GetCash(user), "the cash moved by the load's price, once");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the sold sack left the shoulder");
		ctx.Equal(held, LF_InventoryUtils.GetAmount(manager, BAR), "the pockets hold what they held");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(manager, NUGGET), "no loose ore was left behind");
		ctx.Equal(0, LF_HaulSack.GroundUnits(user.GetOrigin(), 4, NUGGET), "nothing dropped at the trader");

		trader.m_aTradableItems.RemoveItem(row);
		LF_InventoryUtils.RemoveAmount(manager, BAR, held);
		user.SetOrigin(home);
		user.Update();
	}
}
