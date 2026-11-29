// red-proof: `tools\cli test --no-build --red LF_Test_HarnessPrisonBreakVerb` (2026-11-29): RED PROOF OK, the hook skips the escape: "the verb placed one extraction marker (expected 1, got 0)", "the event is in its escape phase (expected 2, got 0)". The unhooked run passes.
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

		ctx.EqualStr("error usage_prisonbreak_escape_end", LF_PrisonBreakHarness.Apply("fly"), "an unknown action is refused");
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

		LF_TestPrisonBreakFixture.Release(null);
		LF_PrisonBreakHarness.ResetStatics();
		LF_PrisonBreakConfig.Reload();
		LF_PrisonBreakRules.ResetStatics();
	}
}
