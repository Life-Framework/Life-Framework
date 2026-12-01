// red-proof: RED-OK quests/greet-jailed, observed 2026-12-01 with `tools/cli test --no-build --red LF_Test_QuestGreetJailed`: "a serving prisoner gets no first-hours toast" fails with the hook on.
//! quests/greet-jailed (#5938 follow-up): the "New in town" greeting toast is held back for a prisoner
//! who is serving a sentence, and comes back when the sentence is gone.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_QuestGreetJailed : LF_Test
{
	protected static const string PRISONER_UID = "lf-test-greet-jailed";

	override string GetName()
	{
		return "quests/greet-jailed";
	}

	override void Run(LF_TestContext ctx)
	{
		ctx.True(LF_QuestTrackerComponent.GreetAllowed(PRISONER_UID), "a free character is greeted");

		if (!RedProof())
			LF_Jail.Apply(LF_JailRecord.Create(PRISONER_UID, 600, true));

		ctx.False(LF_QuestTrackerComponent.GreetAllowed(PRISONER_UID), "a serving prisoner gets no first-hours toast");

		LF_Jail.Apply(LF_JailRecord.Create(PRISONER_UID, 0, false));
		ctx.True(LF_QuestTrackerComponent.GreetAllowed(PRISONER_UID), "a released character is greeted again");
	}
}
