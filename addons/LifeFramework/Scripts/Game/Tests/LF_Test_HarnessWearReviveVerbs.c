// red-proof: RED-OK harness/wear-and-revive (fails with the hook on, 30 assertions), observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_HarnessWearReviveVerbs`: wear and revive skipped by RedProof, e.g. `the revive is accepted (expected 'ok revive', got '')`. Hook off: green.
//! #5211: the harness `wear <part>` puts a carried clothing item on its slot and sends what was there into the
//! pack, `wear list` names the worn pieces, and `revive <player>` stands a downed body back up without a medic.
//! A missing part, a non-clothing item, a missing player and a body that is not downed change nothing.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessWearReviveVerbs : LF_Test
{
	protected static const ResourceName FLAT_CAP = "{67662815EFF734DD}Prefabs/Characters/HeadGear/Hat_FlatCap_01/Hat_FlatCap_01_darkgrey.et";
	protected static const ResourceName KNITTED_HAT = "{B9687B8829272E14}Prefabs/Characters/HeadGear/Hat_Knitted_01/Hat_Knitted_01_brown.et";

	override string GetName()
	{
		return "harness/wear-and-revive";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_MedicConfig config = LF_MedicConfig.Get();
		bool wasEnabled = config.m_bDownedEnabled;
		config.m_bDownedEnabled = true;
		LF_Downed.ResetStatics();
		LF_Downed.SetTestAllEligible(true);

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(character);
		if (body)
		{
			RunWear(ctx, character);
			RunRevive(ctx, character, body);
		}
		else
			ctx.Fail("the test character is not a SCR_ChimeraCharacter");

		LF_TestCharacterFixture.Delete(character);
		config.m_bDownedEnabled = wasEnabled;
		LF_Downed.SetTestAllEligible(false);
		LF_Downed.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWear(LF_TestContext ctx, IEntity character)
	{
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(character);
		ctx.True(manager != null, "the character has an inventory manager");
		if (!manager)
			return;

		// One cap on the head, the other in the pack.
		IEntity worn = LF_Utils.SpawnEntityPrefab(FLAT_CAP, character.GetOrigin());
		IEntity spare = LF_Utils.SpawnEntityPrefab(KNITTED_HAT, character.GetOrigin());
		ctx.True(worn != null && spare != null, "both hats spawn");
		if (!worn || !spare)
			return;

		ctx.True(manager.TryInsertItem(worn, EStoragePurpose.PURPOSE_LOADOUT_PROXY), "the flat cap goes on the head");
		ctx.True(manager.TryInsertItem(spare, EStoragePurpose.PURPOSE_DEPOSIT), "the knitted hat goes in the pack");
		ctx.True(LF_WearHarness.Worn(character).Contains("Hat_FlatCap"), "before the verb the flat cap is worn: " + LF_WearHarness.Worn(character));

		// Refusals change nothing.
		ctx.EqualStr("error no_character", LF_WearHarness.Wear(null, "Hat"), "no body, no wear");
		ctx.EqualStr("error usage_wear_part_or_list", LF_WearHarness.Wear(character, ""), "no part is refused");
		ctx.EqualStr("error no_clothing_carried NoSuchThing", LF_WearHarness.Wear(character, "NoSuchThing"), "a part nothing carried matches is refused");
		ctx.True(LF_WearHarness.Worn(character).Contains("Hat_FlatCap"), "the refusals left the flat cap on");

		string reply = "";
		if (!RedProof())
			reply = LF_WearHarness.Wear(character, "knitted");

		ctx.True(reply.StartsWith("ok wear Hat_Knitted_01_brown.et"), "the wear is accepted: " + reply);
		ctx.True(reply.Contains("replaced=Hat_FlatCap_01_darkgrey.et"), "the reply names the cap it replaced: " + reply);
		string after = LF_WearHarness.Worn(character);
		ctx.True(after.Contains("Hat_Knitted"), "the knitted hat is now worn: " + after);
		ctx.False(after.Contains("Hat_FlatCap"), "the flat cap is off the head: " + after);
		ctx.True(LF_TestCharacterFixture.HasItem(character, FLAT_CAP), "the flat cap is still carried, in the pack");
		ctx.True(LF_WearHarness.Wear(character, "knitted").Contains("already_worn"), "wearing it again says it is already worn");
	}

	//------------------------------------------------------------------------------------------------
	protected void RunRevive(LF_TestContext ctx, IEntity character, SCR_ChimeraCharacter body)
	{
		ctx.EqualStr("error no_such_player", LF_ReviveHarness.Apply(null), "no player, no revive");
		ctx.EqualStr("error not_downed", LF_ReviveHarness.Apply(character), "a standing body is refused");

		ctx.EqualStr("ok hurt fall", LF_HurtHarness.Apply(character, "fall"), "the fall downs the body");
		ctx.True(body.LF_IsDowned(), "the body is downed before the revive");

		string revived = "";
		if (!RedProof())
			revived = LF_ReviveHarness.Apply(character);

		ctx.EqualStr("ok revive", revived, "the revive is accepted");
		ctx.False(body.LF_IsDowned(), "the body is no longer downed");
		ctx.EqualStr("error not_downed", LF_ReviveHarness.Apply(character), "a second revive finds nobody downed");
	}
}
