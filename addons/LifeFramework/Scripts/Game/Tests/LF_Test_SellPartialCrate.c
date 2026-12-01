// red-proof: a new entry point (#5728). `RedProof()` skips LF_SellPartial.Sell, so "selling 3 of 8 is SOLD", "the cash
// moved by 3 planks" and "5 planks stay" fail. 2026-12-01 `test --no-build --red LF_Test_SellPartialCrate`: RED PROOF OK
// (red: "5 planks stay with the seller", "the opened crate left the shoulder", "no crate of planks is left").
//! Sell part of a crate (#5728): a plank crate of 8 on the shoulder sells 3 of its planks to a buyer of planks. The
//! seller is paid for exactly 3 at the plank's own price, keeps 5 loose planks, the crate is gone and no plank is
//! duplicated (3 sold + 5 kept = 8) or dropped. Asking for all 8, or none, is no part sale and changes nothing.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SellPartialCrate : LF_Test
{
	protected static const ResourceName PLANK_CRATE = "{FD97763E5E2FA8D9}Prefabs/Items/Haul/LF_PlankCrate.et";
	protected static const ResourceName PLANK = "{45D1B36F99DD2FC3}Prefabs/Resources/WoodCutting/WoodPlank.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "market/sell-partial-crate";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.Equal(3, LF_SellPartial.PartUnits(8, 3), "3 of 8 is a part sale");
		ctx.Equal(0, LF_SellPartial.PartUnits(8, 8), "the whole load is no part sale");
		ctx.Equal(0, LF_SellPartial.PartUnits(8, 0), "nothing asked is no part sale");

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
		IEntity crate = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, user.GetOrigin() + "0.5 0.4 0");
		ctx.True(crate && LF_ShoulderCarry.Hoist(user, crate), "fixture: a plank crate on the shoulder");
		ctx.Equal(8, LF_HaulSack.PiecesOf(crate), "fixture: the crate holds 8 planks");
		int before = LF_InventoryUtils.GetAmount(manager, PLANK);
		int cash = LF_MoneyUtils.GetCash(user);
		int worth3 = LF_TraderSale.QuoteUnits(trader, PLANK, 3, System.GetUnixTime());
		ctx.True(worth3 > 0, "fixture: 3 planks are worth something");

		ctx.True(LF_SellPartial.Sell(user, crate, traderOwner, 8) != LF_ETraderSale.SOLD, "asking for all 8 is no part sale");
		ctx.Equal(cash, LF_MoneyUtils.GetCash(user), "the refused ask pays nothing");
		ctx.True(LF_ShoulderCarry.Carried(user) == crate, "the refused ask keeps the crate on the shoulder");

		LF_ETraderSale sold = LF_ETraderSale.NOT_SERVER;
		if (!RedProof())
			sold = LF_SellPartial.Sell(user, crate, traderOwner, 3);

		ctx.True(sold == LF_ETraderSale.SOLD, "selling 3 of 8 is SOLD");
		ctx.Equal(cash + worth3, LF_MoneyUtils.GetCash(user), "the cash moved by 3 planks, once");
		ctx.Equal(before + 5, LF_InventoryUtils.GetAmount(manager, PLANK), "5 planks stay with the seller");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the opened crate left the shoulder");
		ctx.Equal(0, LF_HaulSack.SackUnits(manager, PLANK), "no crate of planks is left to sell again");
		ctx.Equal(0, LF_HaulSack.GroundUnits(user.GetOrigin(), 4, PLANK), "no plank dropped at the trader");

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
