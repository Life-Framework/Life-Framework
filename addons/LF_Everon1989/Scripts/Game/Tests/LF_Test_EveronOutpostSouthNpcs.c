// red-proof: observed 2026-11-29 (SO-4, #5254) with `tools\cli test --no-build --red LF_Test_EveronOutpostSouthNpcs`: RedProof() skips every spawn, so Marguerite and both guards fail to spawn (RED-OK everon/outpost-south-npcs; `red: the first south guard spawns`, `red: the second south guard spawns`). Green without the hook: PASS everon/outpost-south-npcs (62 assertions, pack leg).
//! SO-4 (#5254), pack leg: the south outpost's three people. Marguerite (the trader) spawns with the crate's eight Buy
//! rows and the contraband buyer's Sell row, and speaks from her own conversation: a greeting, the refusal the trader's
//! refusal path plays, and "come back tomorrow" for a full purse, each with a recording. The two guards in smuggler
//! clothes carry a handgun and nothing else (no rifle), and their conversation is recorded too. Each prefab loads and
//! carries an RplComponent. Everything spawned is deleted.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronOutpostSouthNpcs : LF_Test
{
	static const ResourceName MARGUERITE = "{F0F580962234F5F1}Prefabs/Characters/Outposts/LF_OutpostSouth_Marguerite.et";
	static const ResourceName GUARD1 = "{54380F91CF486C67}Prefabs/Characters/Outposts/LF_OutpostSouth_Guard1.et";
	static const ResourceName GUARD2 = "{BF695EB58FB0B882}Prefabs/Characters/Outposts/LF_OutpostSouth_Guard2.et";
	//! Buy rows on the quartermaster prefab Marguerite inherits (same count as LF_Test_EveronOutpostNpcs.BUY_ROWS).
	static const int BUY_ROWS = 8;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/outpost-south-npcs";
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountActions(IEntity npc, typename actionType)
	{
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(npc.FindComponent(ActionsManagerComponent));
		if (!manager)
			return 0;

		array<BaseUserAction> actions = {};
		manager.GetActionsList(actions);
		int count;
		foreach (BaseUserAction action : actions)
		{
			if (action.IsInherited(actionType))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Every weapon in the NPC's weapon slots.
	protected static void WeaponsOf(IEntity npc, notnull array<IEntity> weapons)
	{
		CharacterControllerComponent controller = CharacterControllerComponent.Cast(npc.FindComponent(CharacterControllerComponent));
		BaseWeaponManagerComponent manager;
		if (controller)
			manager = controller.GetWeaponManagerComponent();

		if (!manager)
			return;

		array<WeaponSlotComponent> slots = {};
		manager.GetWeaponsSlots(slots);
		foreach (WeaponSlotComponent slot : slots)
		{
			IEntity weapon = slot.GetWeaponEntity();
			if (weapon)
				weapons.Insert(weapon);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every non-text-only line of the NPC's conversation has an event, a length and a mouth envelope, and the
	//! audio project resolves.
	protected void CheckVoice(LF_TestContext ctx, string label, IEntity npc, string dialogueId)
	{
		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		ctx.NotNull(config, label + " has a playable conversation");
		if (!config)
			return;

		ctx.EqualStr(dialogueId, config.m_sId, label + " speaks from " + dialogueId);
		Resource project = Resource.Load(config.m_sSoundProject);
		ctx.True(project && project.IsValid(), label + ": the audio project resolves");
		ctx.True(config.m_aLines && config.m_aLines.Count() > 0, label + " has lines");
		if (!config.m_aLines)
			return;

		foreach (LF_DialogueLine line : config.m_aLines)
		{
			if (!line)
				continue;

			ctx.False(line.IsTextOnly(), label + "/" + line.m_sId + " is voiced");
			ctx.True(line.m_fSeconds > 0.5 && !line.m_sMouth.IsEmpty() && !line.m_sEvent.IsEmpty(), label + "/" + line.m_sId + " has a recording, a length and a mouth envelope");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Spawn(LF_TestContext ctx, string label, ResourceName prefab)
	{
		// The act: the prefab as the pack ships it. Red proof: nothing spawns.
		IEntity npc;
		if (!RedProof())
			npc = LF_Utils.SpawnEntityPrefab(prefab, "0 -50 0");

		ctx.NotNull(npc, label + " spawns");
		if (npc)
			ctx.NotNull(npc.FindComponent(RplComponent), label + " carries an RplComponent");

		return npc;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckMarguerite(LF_TestContext ctx)
	{
		IEntity npc = Spawn(ctx, "Marguerite", MARGUERITE);
		if (!npc)
			return;

		ctx.Equal(BUY_ROWS, CountActions(npc, LF_OutpostStockBuyAction), "Marguerite has the crate's Buy rows");
		ctx.Equal(1, CountActions(npc, LF_OutpostBuyerSellAction), "Marguerite has the contraband Sell row");
		ctx.NotNull(LF_Component<LF_OutpostStockComponent>.Find(npc), "Marguerite holds the crate stock");

		array<IEntity> weapons = {};
		WeaponsOf(npc, weapons);
		ctx.Equal(0, weapons.Count(), "Marguerite carries no weapon");

		CheckVoice(ctx, "Marguerite", npc, "outpost_south_marguerite");
		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		if (config)
		{
			ctx.NotNull(LF_DialogueFlow.FindLine(config, "greet"), "Marguerite has her greeting");
			ctx.NotNull(LF_DialogueFlow.FindLine(config, "full"), "Marguerite has her come-back-tomorrow line");
			ctx.True(LF_OutpostVoice.RefusalLineOf(npc) != null, "Marguerite has a voiced refusal for an on-duty officer");
		}

		LF_TestCharacterFixture.Delete(npc);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckGuard(LF_TestContext ctx, string label, ResourceName prefab)
	{
		IEntity npc = Spawn(ctx, label, prefab);
		if (!npc)
			return;

		array<IEntity> weapons = {};
		WeaponsOf(npc, weapons);
		ctx.True(weapons.Count() > 0, label + " carries a weapon");
		foreach (IEntity weapon : weapons)
		{
			WeaponComponent component = WeaponComponent.Cast(weapon.FindComponent(WeaponComponent));
			ctx.True(component != null && component.GetWeaponType() == EWeaponType.WT_HANDGUN, label + "'s weapon is a handgun");
		}

		ctx.Equal(0, CountActions(npc, LF_OutpostStockBuyAction), label + " sells nothing");
		CheckVoice(ctx, label, npc, "outpost_guard");
		LF_TestCharacterFixture.Delete(npc);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.NotNull(LF_MissionHeader.GetCurrent(), "the pack leg runs under an LF mission header");

		CheckMarguerite(ctx);
		CheckGuard(ctx, "the first south guard", GUARD1);
		CheckGuard(ctx, "the second south guard", GUARD2);
	}
}
