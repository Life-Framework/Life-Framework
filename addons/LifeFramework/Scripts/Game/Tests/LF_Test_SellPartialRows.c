// red-proof: new rows over the #5914 entry (#5728 split). `RedProof()` skips the HALF row's server request. 2026-12-01
// `test --no-build --red LF_Test_SellPartialRows`: RED PROOF OK (red: "4 planks stay with the seller", "no crate of
// planks is left", "the opened crate left the shoulder").
//! The buyer's part-sale rows (#5728): a plank crate of 8 on the shoulder at a buyer of planks. The rows find that
//! crate, quote one plank and half the crate (4) at the trader's own price, refuse a row the server does not know
//! (the client never names a count), and the HALF row sells 4, pays for 4 and leaves 4 loose planks, no crate.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SellPartialRows : LF_Test
{
	protected static const ResourceName PLANK_CRATE = "{FD97763E5E2FA8D9}Prefabs/Items/Haul/LF_PlankCrate.et";
	protected static const ResourceName PLANK = "{45D1B36F99DD2FC3}Prefabs/Resources/WoodCutting/WoodPlank.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "market/sell-partial-rows";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.Equal(1, LF_SellPartialRows.UnitsFor(LF_ESellPartMode.ONE, 8), "the one-piece row takes 1 of 8");
		ctx.Equal(4, LF_SellPartialRows.UnitsFor(LF_ESellPartMode.HALF, 8), "the half row takes 4 of 8");
		ctx.Equal(3, LF_SellPartialRows.UnitsFor(LF_ESellPartMode.HALF, 7), "the half row rounds down");
		ctx.Equal(0, LF_SellPartialRows.UnitsFor(LF_ESellPartMode.HALF, 3), "no half row where it equals the one-piece row");
		ctx.Equal(0, LF_SellPartialRows.UnitsFor(LF_ESellPartMode.ONE, 1), "a one-piece load is the whole-load row's sale");
		ctx.Equal(0, LF_SellPartialRows.UnitsFor(7, 8), "an unknown row sells nothing");

		IEntity traderOwner = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.APPLE_TRADE_CONTAINER);
		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		ctx.NotNull(trader, "fixture: Annex_AppleTradeContainer is a trader");
		if (!trader)
			return;

		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		ctx.NotNull(user, "fixture: the seller spawns");
		if (!user)
			return;

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(user);
		LF_TraderItem row = new LF_TraderItem();
		row.m_ItemPrefab = PLANK;
		row.m_ValuePerItem = 7;
		trader.m_aTradableItems.Insert(row);

		vector home = user.GetOrigin();
		user.SetOrigin(traderOwner.GetOrigin() + "1.5 0.1 0");
		user.Update();
		ctx.True(LF_SellPartialRows.LoadFor(traderOwner, user) == null, "no rows without a load");

		IEntity crate = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, user.GetOrigin() + "0.5 0.4 0");
		ctx.True(crate && LF_ShoulderCarry.Hoist(user, crate), "fixture: a plank crate on the shoulder");
		ctx.Equal(8, LF_HaulSack.PiecesOf(crate), "fixture: the crate holds 8 planks");
		ctx.True(LF_SellPartialRows.LoadFor(traderOwner, user) == crate, "the rows find the carried crate");

		int nowUnix = System.GetUnixTime();
		int worth1 = LF_PerkPrice.AdjustFor(user, PLANK, LF_TraderSale.QuoteUnits(trader, PLANK, 1, nowUnix));
		int worth4 = LF_PerkPrice.AdjustFor(user, PLANK, LF_TraderSale.QuoteUnits(trader, PLANK, 4, nowUnix));
		ctx.True(worth4 > 0, "fixture: 4 planks are worth something");

		IEntity quoted;
		int pieces;
		int onePrice;
		int halfPrice;
		ctx.True(LF_SellPartialRows.Quote(user, traderOwner, quoted, pieces, onePrice, halfPrice), "the rows are quoted");
		ctx.True(quoted == crate, "the quote is for the carried crate");
		ctx.Equal(8, pieces, "the quote counts 8 pieces");
		ctx.Equal(worth1, onePrice, "the one-piece row is priced as 1 plank");
		ctx.Equal(worth4, halfPrice, "the half row is priced as 4 planks");

		int before = LF_InventoryUtils.GetAmount(manager, PLANK);
		int cash = LF_MoneyUtils.GetCash(user);
		ctx.True(LF_SellPartialRows.ServerSell(user, crate, traderOwner, 7) != LF_ETraderSale.SOLD, "an unknown row is refused");
		ctx.Equal(cash, LF_MoneyUtils.GetCash(user), "the refused row pays nothing");
		ctx.True(LF_ShoulderCarry.Carried(user) == crate, "the refused row keeps the crate on the shoulder");

		LF_ETraderSale sold = LF_ETraderSale.NOT_SERVER;
		if (!RedProof())
			sold = LF_SellPartialRows.ServerSell(user, crate, traderOwner, LF_ESellPartMode.HALF);

		ctx.True(sold == LF_ETraderSale.SOLD, "the half row is SOLD");
		ctx.Equal(cash + worth4, LF_MoneyUtils.GetCash(user), "the cash moved by 4 planks, once");
		ctx.Equal(before + 4, LF_InventoryUtils.GetAmount(manager, PLANK), "4 planks stay with the seller");
		ctx.Equal(0, LF_HaulSack.SackUnits(manager, PLANK), "no crate of planks is left");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the opened crate left the shoulder");

		trader.m_aTradableItems.RemoveItem(row);
		LF_InventoryUtils.RemoveAmount(manager, PLANK, LF_InventoryUtils.GetAmount(manager, PLANK));
		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);
		user.SetOrigin(home);
		user.Update();
		LF_TestCharacterFixture.Delete(user);
	}
}
