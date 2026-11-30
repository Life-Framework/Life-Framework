// red-proof: Observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_CrewRobLookout`: `RED-OK crime/crew-rob-lookout (fails with the hook on, 17 assertions)`, `red: a crew of 2 names itself (expected '#LF-CrewRob_Suspects2', got '')`. Before LF_CrewRobLookout.c existed the same test did not compile (`Cannot convert` / unknown class). Hook off; green.
//! Crew robbery lookout and alarm feel (#5220, CN-2 of #5213): the dispatch line names the crew
//! size, the lookout warning fires once per approach, and it is routed to the radio for a lookout
//! whose gang radio sits on the gang's band and to a toast for one without.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_CrewRobLookout : LF_Test
{
	override string GetName()
	{
		return "crime/crew-rob-lookout";
	}

	override void Run(LF_TestContext ctx)
	{
		// The dispatch line carries the crew count.
		string two = "";
		if (!RedProof())
			two = LF_CrewRobLookout.CrewOffenceKey(2);
		ctx.EqualStr("#LF-CrewRob_Suspects2", two, "a crew of 2 names itself");
		ctx.EqualStr("#LF-CrewRob_Suspects3", LF_CrewRobLookout.CrewOffenceKey(3), "a crew of 3 names itself");
		ctx.EqualStr("#LF-CrewRob_Suspects4", LF_CrewRobLookout.CrewOffenceKey(4), "a crew of 4 names itself");
		ctx.EqualStr("#LF-CrewRob_SuspectsMany", LF_CrewRobLookout.CrewOffenceKey(9), "a big crew reads as a large crew");
		ctx.EqualStr("", LF_CrewRobLookout.CrewOffenceKey(1), "a lone robber has no crew line");

		// The warning is an edge: it fires on arrival, not while the officer stays, and again on a return.
		ctx.False(LF_CrewRob.WarnLookouts(false, false), "no officer, no warning");
		ctx.True(LF_CrewRob.WarnLookouts(true, false), "an officer arrives: warn");
		ctx.False(LF_CrewRob.WarnLookouts(true, true), "the officer stays: no second warning");
		ctx.False(LF_CrewRob.WarnLookouts(false, true), "the officer leaves: no warning");
		ctx.True(LF_CrewRob.WarnLookouts(true, false), "the officer comes back: warn again");

		// The route: a gang radio on the gang's band hears it as a radio call; anyone else gets a toast.
		ctx.EqualStr("radio", LF_CrewRobLookout.Route(true), "a lookout on the gang band gets the radio call");
		ctx.EqualStr("toast", LF_CrewRobLookout.Route(false), "a lookout with no gang radio gets the toast");

		// What counts as on the gang's band: the band's frequency and key, nothing else.
		LF_GangRadioBand band = new LF_GangRadioBand();
		band.m_sOrgId = "lookout-test-org";
		band.m_iFrequency = 44400;
		band.m_sKey = "lookout-test-key";
		ctx.True(LF_CrewRobLookout.OnBand(44400, "lookout-test-key", band), "the band's frequency and key match");
		ctx.False(LF_CrewRobLookout.OnBand(44600, "lookout-test-key", band), "another frequency is not the band");
		ctx.False(LF_CrewRobLookout.OnBand(44400, "someone-elses-key", band), "another key is not the band");
		ctx.False(LF_CrewRobLookout.OnBand(44400, "lookout-test-key", null), "a gang with no band has nothing to be on");
	}
}
