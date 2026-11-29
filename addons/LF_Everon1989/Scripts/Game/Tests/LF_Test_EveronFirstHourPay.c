// red-proof: 2026-11-29 `tools\cli test --no-build --only LF_Test_EveronFirstHourPay` on the unfixed pack rows fails `apples pay $360 to $400 an hour (got $250)` and `fishing pays $360 to $400 an hour net of $90 tackle (got $300 gross, $210 net)`; green after the rows moved.
//! #5236 (D12): a new player picking apples or fishing in the first hour earns about $380 an hour, above the police
//! entry rung and under the $480 medic floor. Reads the merged pack rows: the F2 "What to do next" pay of the apples
//! and fishing rows, the Seed & Feed rod and bait (the first hour's tackle, taken off the fishing hour, each priced
//! at or above what a shop pays back), and the market's apple buyer row (its ceiling under every shop's apple price,
//! so there is no buy-and-resell loop). Lumber, mining and the postal van stay above both rows.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronFirstHourPay : LF_Test
{
	protected static const ResourceName ROD = "{0327968D17D249FD}Prefabs/Items/Fishing/LF_FishingRod.et";
	protected static const ResourceName BAIT = "{53E0B27FA119A866}Prefabs/Items/Fishing/LF_BaitTin.et";
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const string TACKLE_STOCK = "seed_feed";
	protected static const int BAND_MIN = 360;
	protected static const int BAND_MAX = 400;
	protected static const int MEDIC_FLOOR = 480;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/first-hour-pay";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ActivityTable.ResetStatics();
		LF_ActivityConfig activities = LF_ActivityTable.Get();
		ctx.NotNull(activities, "the activity table loads");
		LF_ShopStockConfig stocks = LF_ShopStockConfig.Get();
		ctx.NotNull(stocks, "the shop stock table loads");
		if (!activities || !stocks)
			return;

		LF_ActivityDef apples = activities.Find("apples");
		LF_ActivityDef fishing = activities.Find("fishing");
		ctx.NotNull(apples, "the apples row is in the pack table");
		ctx.NotNull(fishing, "the fishing row is in the pack table");
		if (!apples || !fishing)
			return;

		int tackle = TacklePrice(ctx, stocks);
		int fishingNet = fishing.m_iPayPerHour - tackle;

		ctx.True(apples.m_iPayPerHour >= BAND_MIN && apples.m_iPayPerHour <= BAND_MAX, string.Format("apples pay $%1 to $%2 an hour (got $%3)", BAND_MIN, BAND_MAX, apples.m_iPayPerHour));
		ctx.True(fishingNet >= BAND_MIN && fishingNet <= BAND_MAX, string.Format("fishing pays $%1 to $%2 an hour net of $%3 tackle (got $%4 gross, $%5 net)", BAND_MIN, BAND_MAX, tackle, fishing.m_iPayPerHour, fishingNet));
		ctx.True(apples.m_iPayPerHour < MEDIC_FLOOR, string.Format("apples stay under the $%1 medic floor (got $%2)", MEDIC_FLOOR, apples.m_iPayPerHour));
		ctx.True(fishing.m_iPayPerHour < MEDIC_FLOOR, string.Format("fishing stays under the $%1 medic floor (got $%2)", MEDIC_FLOOR, fishing.m_iPayPerHour));

		// The ladder above the first hour: lumber, mining and the postal van still out-earn both rows.
		array<string> above = {"lumber", "mining", "postal"};
		foreach (string id : above)
		{
			LF_ActivityDef row = activities.Find(id);
			ctx.NotNull(row, "the " + id + " row is in the pack table");
			if (!row)
				continue;

			ctx.True(row.m_iPayPerHour > apples.m_iPayPerHour, string.Format("%1 ($%2) pays above apples ($%3)", id, row.m_iPayPerHour, apples.m_iPayPerHour));
			ctx.True(row.m_iPayPerHour > fishing.m_iPayPerHour, string.Format("%1 ($%2) pays above fishing ($%3)", id, row.m_iPayPerHour, fishing.m_iPayPerHour));
		}

		CheckAppleBuyer(ctx, stocks);
	}

	//------------------------------------------------------------------------------------------------
	//! The rod plus one bait tin at Seed & Feed; each sells for at least what a shop pays back (no money loop).
	protected int TacklePrice(LF_TestContext ctx, LF_ShopStockConfig stocks)
	{
		LF_ShopStock stock = stocks.Find(TACKLE_STOCK);
		ctx.NotNull(stock, "Seed & Feed has a stock under the pack header");
		if (!stock)
			return 0;

		LF_ShopManagerComponent manager = LF_ShopManagerComponent.GetInstance();
		int total = 0;
		array<ResourceName> tackle = {ROD, BAIT};
		foreach (ResourceName prefab : tackle)
		{
			LF_ShopStockItem row = stock.FindItem(prefab);
			ctx.NotNull(row, string.Format("Seed & Feed sells %1", prefab));
			if (!row)
				continue;

			ctx.True(row.m_iPrice > 0, string.Format("%1 has a price (got %2)", prefab, row.m_iPrice));
			total += row.m_iPrice;
			if (manager && manager.GetItem(prefab))
			{
				int buyPrice = 0;
				int sellPrice = 0;
				bool hidden = true;
				manager.GetPrices(prefab, buyPrice, sellPrice, hidden);
				ctx.True(row.m_iPrice >= sellPrice, string.Format("%1 sells for %2 and a shop buys it back for %3: no profit loop", prefab, row.m_iPrice, sellPrice));
			}
		}

		return total;
	}

	//------------------------------------------------------------------------------------------------
	//! The market's apple row: its ceiling stays under every shop's apple (no buy-and-resell loop).
	protected void CheckAppleBuyer(LF_TestContext ctx, LF_ShopStockConfig stocks)
	{
		LF_MarketConfig.Reload();
		LF_MarketGoodDef curve = LF_MarketBook.Curved(APPLE);
		ctx.NotNull(curve, "the market buys apples on a curve");
		if (!curve)
			return;

		if (!stocks.m_aStocks)
			return;

		foreach (LF_ShopStock stock : stocks.m_aStocks)
		{
			LF_ShopStockItem row = stock.FindItem(APPLE);
			if (row)
				ctx.True(row.m_iPrice > curve.m_iCeiling, string.Format("%1 sells apples for %2, above the market's %3 ceiling", stock.m_sId, row.m_iPrice, curve.m_iCeiling));
		}
	}
}
