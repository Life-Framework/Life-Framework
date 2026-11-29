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

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(character);

		// A save restores a stack whole, even one heavier than its storage allows (a save from before stacks
		// weighed their quantity): it goes in as one unit and takes its quantity after the insert.
		LF_StorageSnapshotRecord record = new LF_StorageSnapshotRecord();
		record.m_aItems = {};
		// Two stacks: the hands (no weight cap) can take one, so the second needs the fix.
		for (int r = 0; r < 2; r++)
		{
			LF_StorageItemRecord row = new LF_StorageItemRecord();
			row.m_sPrefab = SANDBAG;
			row.m_iQuantity = 30;
			row.m_iStorage = 999;
			record.m_aItems.Insert(row);
		}
		LF_StorageSnapshot.Apply(character, record);
		ctx.Equal(60, LF_InventoryUtils.GetAmount(manager, SANDBAG), "two saved stacks of 30 sacks come back whole");
		DeleteCarried(manager);

		// A grant (a mine, a shop) fills the pockets only to their weight cap; the rest lands at the feet.
		int given = LF_InventoryUtils.AddAmount(manager, SANDBAG, 30, true);
		int carried = LF_InventoryUtils.GetAmount(manager, SANDBAG);
		ctx.Equal(30, given, "the grant hands out all 30");
		ctx.True(carried >= 1 && carried < 30, "the pockets keep only what their weight cap allows (" + carried + " of 30)");
		DeleteCarried(manager);
		DeleteLoose(character.GetOrigin());

		// A slot with no weight cap of its own (the hand slot, where a first grant often lands) still grows its stack.
		ResourceName moonshine = "{5280F09CEB005042}Prefabs/Items/Drinks/Moonshine.et";
		LF_InventoryUtils.AddAmount(manager, moonshine, 3);
		ctx.Equal(3, LF_InventoryUtils.GetAmount(manager, moonshine), "a grant of three bottles is carried whole");
		array<IEntity> bottles = LF_InventoryUtils.FindItemsByPrefab(manager, moonshine);
		foreach (IEntity bottle : bottles)
			LF_TestCharacterFixture.Delete(bottle);

		LF_TestCharacterFixture.Delete(character);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteCarried(InventoryStorageManagerComponent manager)
	{
		array<IEntity> carried = LF_InventoryUtils.FindItemsByPrefab(manager, SANDBAG);
		foreach (IEntity entity : carried)
			LF_TestCharacterFixture.Delete(entity);
	}

	//------------------------------------------------------------------------------------------------
	protected static ref array<IEntity> s_aLoose;

	//------------------------------------------------------------------------------------------------
	protected static bool CollectLoose(IEntity entity)
	{
		if (LF_Utils.SamePrefab(LF_Utils.GetPrefabName(entity), SANDBAG) && !entity.GetParent())
			s_aLoose.Insert(entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteLoose(vector at)
	{
		s_aLoose = {};
		GetGame().GetWorld().QueryEntitiesBySphere(at, 3, CollectLoose);
		foreach (IEntity entity : s_aLoose)
			LF_TestCharacterFixture.Delete(entity);
		s_aLoose = null;
	}
}
