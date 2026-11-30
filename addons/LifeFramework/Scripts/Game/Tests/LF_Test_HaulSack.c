// red-proof: new entry points (LF_HaulSack, LF_SackFillAction, LF_VehicleUnloadAction) with no failing state before them.
// 2026-11-30 `tools/cli test --no-build --red LF_Test_HaulSack`: RED PROOF OK; RedProof() skips the fill, the sale and the
// take, so "the filled ore sack is on the shoulder", "sell all pays the sack's 10 pieces" and "a sack comes out of the trunk" fail.
//! The haul ladder's start and end (#5397): the iron and coal rocks offer "Fill a sack"; 9 iron ore is refused in words,
//! 10 fill an ore sack that goes on the shoulder and leaves no loose ore. A buyer of iron ore quotes the sack as 10 iron
//! ore (one price owner: the piece's own row) and sell all pays exactly that and takes the sack; a "Sell 1" opens a
//! sack and leaves 9 loose pieces. "Take a sack from the trunk" puts a loaded sack back on the shoulder and an empty
//! trunk refuses; a processor counts a trunk sack as its pieces and opens just enough sacks for the batch.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HaulSack : LF_Test
{
	protected static const ResourceName ORE_SACK = "{AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et";
	protected static const ResourceName COAL_SACK = "{19A40E357E849E1E}Prefabs/Items/Haul/LF_CoalSack.et";
	protected static const ResourceName IRON_ROCK = "{2C571D6F7C05E095}Prefabs/Resources/Mining/IronOre.et";
	protected static const ResourceName COAL_ROCK = "{5A986136ADB1EC2C}Prefabs/Resources/Mining/CoalOre.et";
	protected static const ResourceName NUGGET = "{6853E2E2AE878611}Prefabs/Resources/Mining/IronNugget.et";
	protected static const ResourceName COAL = "{C2AE9B7E62F0369F}Prefabs/Resources/Mining/CoalLump.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "carry/haul-sack";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int amount;
		ctx.True(LF_Utils.SamePrefab(NUGGET, LF_HaulSack.PrefabContent(ORE_SACK, amount)), "an ore sack holds iron ore");
		ctx.Equal(10, amount, "an ore sack holds 10 pieces (the ladder's sack unit)");
		ctx.True(LF_Utils.SamePrefab(COAL, LF_HaulSack.PrefabContent(COAL_SACK, amount)), "a coal sack holds coal");
		ctx.Equal(10, amount, "a coal sack holds 10 pieces");
		// Everything stands beside the fixture's free spot, never at a town coordinate.
		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		vector spot = "0 0 0";
		if (user)
			spot = user.GetOrigin();

		ctx.True(RockFills(ctx, COAL_ROCK, COAL_SACK, spot), "the coal rock fills coal sacks");
		IEntity rock = LF_Utils.SpawnEntityPrefab(IRON_ROCK, spot + "0 0 -6");
		ctx.NotNull(rock, "the iron rock spawns");
		ctx.NotNull(user, "the miner spawns");
		if (rock && user && LF_TestCharacterFixture.WearHaulPack(ctx, user))
		{
			user.SetOrigin(rock.GetOrigin() + "1.2 0 0");
			user.Update();
			Fill(ctx, rock, user);
			Sell(ctx, user);
			Trunk(ctx, user, spot);
		}

		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		LF_TestCharacterFixture.Delete(user);
		SCR_EntityHelper.DeleteEntityAndChildren(rock);
	}

	//------------------------------------------------------------------------------------------------
	protected bool RockFills(LF_TestContext ctx, ResourceName rockPrefab, ResourceName sack, vector spot)
	{
		IEntity rock = LF_Utils.SpawnEntityPrefab(rockPrefab, spot + "0 0 -14");
		LF_SackFillAction action = LF_SackFillAction.Cast(LF_TestActionFinder.Find(rock, LF_SackFillAction));
		bool fills = action && LF_Utils.SamePrefab(sack, action.GetSackPrefab());
		SCR_EntityHelper.DeleteEntityAndChildren(rock);
		return fills;
	}

	//------------------------------------------------------------------------------------------------
	protected void Fill(LF_TestContext ctx, IEntity rock, IEntity user)
	{
		LF_SackFillAction action = LF_SackFillAction.Cast(LF_TestActionFinder.Find(rock, LF_SackFillAction));
		ctx.NotNull(action, "the iron rock offers Fill a sack");
		if (!action)
			return;

		ctx.True(LF_Utils.SamePrefab(ORE_SACK, action.GetSackPrefab()), "the iron rock fills ore sacks");
		ctx.Equal(9, LF_InventoryUtils.AddAmount(user, NUGGET, 9), "fixture: the miner holds 9 iron ore");
		ctx.True(action.CanBeShownScript(user), "the fill shows while the shoulder is free");
		ctx.False(action.CanBePerformedScript(user), "9 iron ore cannot fill a sack");
		ctx.Equal(LF_EHaulSackRefusal.SHORT, LF_HaulSack.ServerFill(user, ORE_SACK), "the server refuses 9 as short");
		ctx.EqualStr("#LF-HaulSack_Short", LF_HaulSack.RefusalKey(LF_EHaulSackRefusal.SHORT), "the short fill has its words");
		ctx.Equal(9, LF_InventoryUtils.GetAmount(user, NUGGET), "a refused fill keeps the 9 pieces");

		ctx.Equal(1, LF_InventoryUtils.AddAmount(user, NUGGET, 1), "fixture: a tenth piece");
		ctx.True(action.CanBePerformedScript(user), "10 iron ore can fill a sack");
		if (!RedProof())
			action.PerformAction(rock, user);

		IEntity sack = LF_ShoulderCarry.Carried(user);
		ctx.True(sack && LF_Utils.SamePrefab(ORE_SACK, LF_Utils.GetPrefabName(sack)), "the filled ore sack is on the shoulder");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(user, NUGGET), "the 10 pieces went into the sack");
		ctx.False(action.CanBeShownScript(user), "no second fill while the shoulder carries the sack");
		ctx.Equal(LF_EHaulSackRefusal.CARRYING, LF_HaulSack.CheckFill(user, ORE_SACK), "a loaded shoulder cannot fill");
	}

	//------------------------------------------------------------------------------------------------
	protected void Sell(LF_TestContext ctx, IEntity user)
	{
		IEntity traderOwner = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.APPLE_TRADE_CONTAINER);
		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		ctx.NotNull(trader, "Annex_AppleTradeContainer is a trader");
		IEntity sack = LF_ShoulderCarry.Carried(user);
		if (!trader || !sack)
			return;

		// The buyer takes iron ore at its own row; nothing prices the sack.
		LF_TraderItem row = new LF_TraderItem();
		row.m_ItemPrefab = NUGGET;
		row.m_ValuePerItem = 3;
		trader.m_aTradableItems.Insert(row);
		vector home = user.GetOrigin();
		user.SetOrigin(traderOwner.GetOrigin() + "1.5 0.1 0");
		user.Update();

		int startCash = LF_MoneyUtils.GetCash(user);
		int worth = LF_TraderSale.QuoteUnits(trader, NUGGET, 10, System.GetUnixTime());
		ctx.True(worth > 0, "fixture: 10 iron ore are worth something here");
		array<string> goods = {};
		array<int> onePrices = {};
		array<int> allPrices = {};
		ctx.True(LF_TraderSale.Quote(user, traderOwner, goods, onePrices, allPrices), "the seller gets a quote");
		ctx.Equal(1, goods.Count(), "the sack quotes as one good");
		if (goods.Count() == 1)
		{
			ctx.True(LF_Utils.SamePrefab(NUGGET, goods[0]), "the quoted good is iron ore, not the sack");
			ctx.Equal(worth, allPrices[0], "the sack quotes as 10 iron ore");
		}

		int paid;
		if (!RedProof())
			paid = LF_TraderSale.SellAll(user, traderOwner, true);

		ctx.Equal(worth, paid, "sell all pays the sack's 10 pieces");
		ctx.Equal(startCash + worth, LF_MoneyUtils.GetCash(user), "the cash moved by that much");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the sold sack left the shoulder");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(user, NUGGET), "and no loose ore was left behind");

		// Sell 1 off a sack opens it: one piece sold, nine stay with the seller.
		IEntity second = LF_Utils.SpawnEntityPrefab(ORE_SACK, user.GetOrigin() + "0.5 0 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, second), "fixture: a second sack on the shoulder");
		ctx.True(LF_TraderSellRows.FirstCarried(user, NUGGET) == second, "the Sell 1 row finds the sack for iron ore");
		LF_ETraderSale one = LF_ETraderSale.NOT_SERVER;
		if (!RedProof())
			one = LF_TraderSale.Sell(user, second, traderOwner, true, 1);

		ctx.True(one == LF_ETraderSale.SOLD, "Sell 1 sells one piece off the sack");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the opened sack is gone");
		ctx.Equal(9, LF_InventoryUtils.GetAmount(user, NUGGET), "nine pieces stay loose with the seller");
		LF_InventoryUtils.RemoveAmount(user, NUGGET, 9);

		trader.m_aTradableItems.RemoveItem(row);
		user.SetOrigin(home);
		user.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void Trunk(LF_TestContext ctx, IEntity user, vector spot)
	{
		float y = GetGame().GetWorld().GetSurfaceY(spot[0] + 10, spot[2]);
		IEntity car = LF_Utils.SpawnEntityPrefab(LF_VehicleCatalog.S105_LOCKED, Vector(spot[0] + 10, y + 0.5, spot[2]));
		ctx.NotNull(car, "the car spawns");
		if (!car)
			return;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		vector mins, maxs;
		car.GetBounds(mins, maxs);
		user.SetOrigin(car.CoordToParent(Vector(maxs[0] + 1, 0, 0)));
		user.Update();
		ctx.NotNull(LF_TestActionFinder.Find(car, LF_VehicleUnloadAction), "the car offers Take a sack from the trunk");
		ctx.Equal(LF_EHaulSackRefusal.TRUNK_EMPTY, LF_HaulSack.CheckTake(user, car), "an empty trunk has no sack to take");

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		IEntity a = LF_Utils.SpawnEntityPrefab(ORE_SACK, car.GetOrigin() + "0 2 0");
		IEntity b = LF_Utils.SpawnEntityPrefab(ORE_SACK, car.GetOrigin() + "0 2 0");
		ctx.True(trunk && a && b && trunk.TryInsertItem(a) && trunk.TryInsertItem(b), "fixture: two ore sacks in the trunk");
		ctx.Equal(2, LF_VehicleLoad.Used(car), "fixture: the trunk holds 2 sacks");

		// A processor counts the trunk's sacks as their pieces and opens only what one 5-piece batch needs.
		LF_ProcessingInput input = new LF_ProcessingInput();
		input.m_InputPrefab = NUGGET;
		input.m_iInputAmount = 5;
		array<ref LF_ProcessingInput> inputs = {input};
		array<int> held = LF_ProcessAction.HeldAmounts(trunk, inputs);
		ctx.True(held.Count() == 1 && held[0] == 20, "a processor counts 2 sacks as 20 iron ore");

		LF_EHaulSackRefusal take = LF_EHaulSackRefusal.FAILED;
		if (!RedProof())
			take = LF_HaulSack.ServerTake(user, car);

		ctx.Equal(LF_EHaulSackRefusal.NONE, take, "a sack comes out of the trunk");
		IEntity carried = LF_ShoulderCarry.Carried(user);
		ctx.True(carried && LF_HaulSack.IsSack(carried), "the taken sack is on the shoulder");
		ctx.Equal(1, LF_VehicleLoad.Used(car), "one sack is left in the trunk");
		ctx.Equal(LF_EHaulSackRefusal.CARRYING, LF_HaulSack.CheckTake(user, car), "a loaded shoulder cannot take another");

		LF_ProcessAction.OpenSacksFor(trunk, inputs);
		ctx.Equal(0, LF_VehicleLoad.Used(car), "the batch opened the trunk's last sack");
		ctx.Equal(10, LF_InventoryUtils.GetAmount(trunk, NUGGET), "its 10 pieces lie loose in the trunk");

		LF_InventoryUtils.RemoveAmount(trunk, NUGGET, 10);
		SCR_EntityHelper.DeleteEntityAndChildren(car);
	}
}
