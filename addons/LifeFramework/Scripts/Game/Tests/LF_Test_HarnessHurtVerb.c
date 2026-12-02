// red-proof: `test --no-build --red LF_Test_HarnessHurtVerb` (hurt and grant skipped by RedProof): RED PROOF OK, 2026-11-29
//! #5232: the harness `hurt <player> fall` downs a body with no instigator (so no downer is recorded)
//! and `cash <player> <amount>` pays through the wallet. A missing player, an unknown kind and a
//! non-positive amount change nothing.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessHurtVerb : LF_Test
{
	override string GetName()
	{
		return "harness/hurt-and-cash";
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
			RunVerbs(ctx, character, body);
		else
			ctx.Fail("the test character is not a SCR_ChimeraCharacter");

		LF_TestCharacterFixture.Delete(character);
		config.m_bDownedEnabled = wasEnabled;
		LF_Downed.SetTestAllEligible(false);
		LF_Downed.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunVerbs(LF_TestContext ctx, IEntity character, SCR_ChimeraCharacter body)
	{
		// hurt: a missing player and an unknown kind change nothing.
		ctx.EqualStr("error no_such_player", LF_HurtHarness.Apply(null, "fall"), "no player, no hurt");
		ctx.EqualStr("error usage_hurt_playerId_fall", LF_HurtHarness.Apply(character, "burn"), "an unknown kind is refused");
		ctx.False(body.LF_IsDowned(), "the refusals left the body standing");

		string hurt = "";
		if (!RedProof())
			hurt = LF_HurtHarness.Apply(character, "fall");

		ctx.EqualStr("ok hurt fall", hurt, "a fall hurt is accepted");
		ctx.True(body.LF_IsDowned(), "the fall leaves the body downed");
		ctx.EqualStr("", body.LF_GetDownerUid(), "no downer is recorded: the fall had no instigator");

		// cash: a missing player and a bad amount change nothing.
		int before = LF_MoneyUtils.GetCash(character);
		ctx.EqualStr("error no_such_player", LF_CashGrantHarness.Apply(null, 100), "no player, no cash");
		ctx.EqualStr("error bad_amount", LF_CashGrantHarness.Apply(character, -5), "a negative amount is refused");
		ctx.EqualStr("error bad_amount", LF_CashGrantHarness.Apply(character, 0), "a zero amount is refused");
		ctx.Equal(before, LF_MoneyUtils.GetCash(character), "the refusals left the wallet as it was");

		string given = "";
		if (!RedProof())
			given = LF_CashGrantHarness.Apply(character, 250);

		ctx.EqualStr("ok cash 250", given, "the grant is accepted");
		ctx.Equal(before + 250, LF_MoneyUtils.GetCash(character), "the wallet holds the granted amount");
	}
}
