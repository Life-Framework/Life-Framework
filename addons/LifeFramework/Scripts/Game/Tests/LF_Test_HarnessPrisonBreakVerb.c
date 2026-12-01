// red-proof: the hook skips the escape, the reset and the tune (tools\cli test --no-build --red LF_Test_HarnessPrisonBreakVerb, 2026-11-30: RED-OK, the escape and tune expectations fail with the hook on).
//! The harness verb `prisonbreak escape|end` (#5315 follow-up): `escape` puts the break event in its
//! escape phase with no starter preconditions (so the two jail charges are offered) and places a marker
//! of its own when no extraction point exists (the break would end at once without one); `end` finishes
//! the break and takes the marker away; an unknown action changes nothing.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessPrisonBreakVerb : LF_Test
{
	override string GetName()
	{
		return "harness/prisonbreak-verb";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakConfig.Reload();
		LF_TestPrisonBreakFixture.Cell();

		array<IEntity> places = {};
		LF_Places.FindAll(LF_PrisonBreakExtract.PLACE_KIND, places);
		ctx.Equal(0, places.Count(), "no extraction point is placed before the verb");

		ctx.EqualStr("error usage_prisonbreak_escape_end_tune_jail_crew_reset", LF_PrisonBreakHarness.Apply("fly"), "an unknown action is refused");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "the refusal started no break");
		ctx.EqualStr("ok prisonbreak idle", LF_PrisonBreakHarness.Apply("end"), "ending with no break running says so");

		string result = "";
		if (!RedProof())
			result = LF_PrisonBreakHarness.Apply("escape", "10 0 10");

		ctx.EqualStr("ok prisonbreak escape phase", result, "escape is accepted");
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Phase(), "the event is in its escape phase and stays there (a point is placed)");
		places.Clear();
		LF_Places.FindAll(LF_PrisonBreakExtract.PLACE_KIND, places);
		ctx.Equal(1, places.Count(), "the verb placed one extraction marker");
		ctx.EqualStr("ok prisonbreak already in the escape phase", LF_PrisonBreakHarness.Apply("escape", "10 0 10"), "a second escape changes nothing");

		ctx.EqualStr("ok prisonbreak ended", LF_PrisonBreakHarness.Apply("end"), "end finishes the running break");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "the event is back to none");
		places.Clear();
		LF_Places.FindAll(LF_PrisonBreakExtract.PLACE_KIND, places);
		ctx.Equal(0, places.Count(), "the marker is gone with the break");

		// `reset` (#5747): the break ends and the island cooldown the finish started is forgotten, so the next proof starts clean.
		LF_PrisonBreakHarness.Apply("escape", "10 0 10");
		string resetResult = "";
		if (!RedProof())
			resetResult = LF_PrisonBreakHarness.Apply("reset");

		ctx.EqualStr("ok prisonbreak reset running=1 freed=0", resetResult, "reset ends the running break and frees nobody (no character)");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "reset left no break running");
		ctx.Equal(0, LF_PrisonBreakRules.CooldownSecondsLeft(LF_PrisonBreakConfig.Get(), LF_PrisonBreakEvent.Now()), "reset forgot the island cooldown");
		places.Clear();
		LF_Places.FindAll(LF_PrisonBreakExtract.PLACE_KIND, places);
		ctx.Equal(0, places.Count(), "reset took the marker away");

		// `tune`: the police count and the driver's lead time shorten for the session; `end` puts the real ones back.
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		ctx.NotNull(config, "the break config loads");
		ctx.EqualStr("error unknown_key", LF_PrisonBreakHarness.Apply("tune", "0 0 0", "fly=1"), "an unknown tune key is refused");
		ctx.EqualStr("error usage_tune_key_value", LF_PrisonBreakHarness.Apply("tune", "0 0 0", "officers"), "a tune with no value is refused");
		ctx.EqualStr("error usage_jail_seconds", LF_PrisonBreakHarness.Apply("jail", "0 0 0", "600"), "a jail with no character is refused");
		ctx.EqualStr("error usage_crew_name", LF_PrisonBreakHarness.Apply("crew", "0 0 0", "Crew"), "a crew with no character is refused");
		string tuned = "";
		if (!RedProof())
			tuned = LF_PrisonBreakHarness.Apply("tune", "0 0 0", "officers=0");

		ctx.EqualStr("ok prisonbreak tune officers=0", tuned, "the police count is tuned");
		ctx.Equal(0, config.MinOfficers(), "the config now asks no officers on duty");
		LF_PrisonBreakHarness.Apply("tune", "0 0 0", "lead=20");
		ctx.Equal(20, LF_PrisonBreakExtract.DriverDelaySeconds(), "the driver's lead time is shortened");
		LF_PrisonBreakHarness.Apply("end");
		ctx.Equal(LF_PrisonBreakExtract.DRIVER_DELAY_SECONDS, LF_PrisonBreakExtract.DriverDelaySeconds(), "end puts the real lead time back");
		ctx.Equal(LF_PrisonBreakConfig.DEFAULT_MIN_OFFICERS, LF_PrisonBreakConfig.Get().MinOfficers(), "end loads the real config again");

		LF_TestPrisonBreakFixture.Release(null);
		LF_PrisonBreakHarness.ResetStatics();
		LF_PrisonBreakConfig.Reload();
		LF_PrisonBreakRules.ResetStatics();
	}
}
