// red-proof: observed 2026-11-29 (#5401): `--red` RED-OK, "five sacks weigh five sacks (10, one is 10)" with RedProof() leaving the stack at one; the unfixed game showed the same bug in play (everon/worn-carry probe: 60 merged sacks in a worn pack weighed 10.65).
//! #5401: a quantity stack weighs what it holds, so a storage's weight cap counts every unit. Before this a stack of
//! 60 sacks weighed one sack and a worn pack took them all. Weightless stacks (money) stay weightless.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_QuantityStackWeight : LF_Test
{
	protected static const ResourceName SANDBAG = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const ResourceName MONEY = "{5439738849229352}Prefabs/Items/Currencies/MoneyStack.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "quantity/stack-weight";
	}

	//------------------------------------------------------------------------------------------------
	protected static float WeightOf(IEntity entity)
	{
		InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(entity);
		if (!item)
			return -1;

		return item.GetTotalWeight();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.True(LF_QuantityComponent.StackWeight(10, 1) == 0, "one unit adds nothing");
		ctx.True(LF_QuantityComponent.StackWeight(10, 5) == 40, "five units add four units' weight");
		ctx.True(LF_QuantityComponent.StackWeight(0, 5000) == 0, "a weightless stack stays weightless");

		IEntity sack = LF_Utils.SpawnEntityPrefab(SANDBAG, "0 0 0");
		IEntity money = LF_Utils.SpawnEntityPrefab(MONEY, "2 0 0");
		ctx.NotNull(sack, "the sack spawns");
		ctx.NotNull(money, "the money spawns");
		if (!sack || !money)
		{
			LF_TestCharacterFixture.Delete(sack);
			LF_TestCharacterFixture.Delete(money);
			return;
		}

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(sack);
		ctx.NotNull(quantity, "the sack stacks");
		float unit = WeightOf(sack);
		ctx.True(unit > 0, "one sack has weight (" + unit + ")");
		if (quantity)
		{
			// RedProof(): leave the stack at one, so the five-sack weight line fails.
			if (!RedProof())
				quantity.SetQuantity(5);
			ctx.True(Math.AbsFloat(WeightOf(sack) - unit * 5) < 0.01, string.Format("five sacks weigh five sacks (%1, one is %2)", WeightOf(sack), unit));

			quantity.SetQuantity(2);
			ctx.True(Math.AbsFloat(WeightOf(sack) - unit * 2) < 0.01, string.Format("back to two, it weighs two (%1)", WeightOf(sack)));
		}

		LF_QuantityComponent cash = LF_Component<LF_QuantityComponent>.Find(money);
		if (cash)
		{
			cash.SetQuantity(50000);
			ctx.True(WeightOf(money) == 0, "fifty thousand in cash still weighs nothing (" + WeightOf(money) + ")");
		}

		LF_TestCharacterFixture.Delete(sack);
		LF_TestCharacterFixture.Delete(money);
	}
}
