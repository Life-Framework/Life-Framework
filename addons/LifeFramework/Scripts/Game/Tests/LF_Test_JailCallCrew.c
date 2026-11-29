// red-proof: first run (2026-11-29) before LF_JailCallCrew.c existed: the test did not compile.
// `tools\cli test --no-build --red LF_Test_JailCallCrew`: the RedProof() hook skips the call of the
// jailed member, so "an organisation of three pages exactly the free member" fails.

//------------------------------------------------------------------------------------------------
//! "Call my crew" (#5309, BB-2): a jailed caller in an organisation of three (one free, one also
//! jailed) pages exactly the free member; a caller with no organisation gets the no-answer line and no
//! page; a second call inside 300 s is refused; a caller outside the cell volume is refused; a break
//! already in prep answers "Help is already coming".
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_JailCallCrew : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/jail-call-crew";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_JailCallCrew.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_Jail.SetCellOrigin("48 0 64");

		// The cell volume and the phone.
		ctx.True(LF_JailCallCrew.InCell("48 0 66", "48 0 64", "48 0 67"), "at the phone inside the cell");
		ctx.False(LF_JailCallCrew.InCell("48 0 90", "48 0 64", "48 0 91"), "at a phone far from the cell");
		ctx.False(LF_JailCallCrew.InCell("48 0 66", "48 0 64", "48 0 80"), "inside the cell but away from the phone");
		ctx.Equal(0, LF_JailCallCrew.CooldownLeft(T0, 0), "never called: no cooldown");
		ctx.Equal(100, LF_JailCallCrew.CooldownLeft(T0 + 200, T0), "200 s after a call: 100 s left");
		ctx.Equal(0, LF_JailCallCrew.CooldownLeft(T0 + 300, T0), "300 s after a call: free again");

		string callerUid = "jcc-caller";
		string freeUid = "jcc-free";
		string jailedUid = "jcc-jailed";
		string loneUid = "jcc-lone";
		LF_PlayerAccountManager.GetOrCreate(callerUid);
		LF_PlayerAccountManager.GetOrCreate(freeUid);
		LF_PlayerAccountManager.GetOrCreate(jailedUid);
		LF_PlayerAccountManager.GetOrCreate(loneUid);

		LF_Organization org = LF_OrganizationManager.Create(callerUid, "Call Crew Test");
		ctx.NotNull(org, "the caller founds an organisation");
		if (!org)
			return;

		LF_OrganizationManager.JoinDirect(org.GetId(), freeUid, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), jailedUid, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(callerUid, 900, 1, null), "the caller serves");
		ctx.True(LF_Jail.Imprison(jailedUid, 900, 1, null), "a second member serves");
		ctx.True(LF_Jail.Imprison(loneUid, 900, 1, null), "a prisoner with no organisation serves");

		array<string> online = {callerUid, freeUid, jailedUid, loneUid};
		LF_JailCallCrew.SetOnlineForTests(online);
		int pages;

		// A caller outside the cell volume is refused and nothing goes out.
		ctx.EqualStr(LF_JailCallCrew.RESULT_NOT_IN_CELL, LF_JailCallCrew.Call(callerUid, "Caller", false, T0, pages), "outside the cell: refused");
		ctx.Equal(0, LF_JailCallCrew.PagedForTests().Count(), "outside the cell: no page");

		// A caller who is not serving is refused.
		ctx.EqualStr(LF_JailCallCrew.RESULT_NOT_SERVING, LF_JailCallCrew.Call(freeUid, "Free", true, T0, pages), "a free member cannot use the cell phone");

		// An organisation of three: exactly one page, to the free member.
		string result = "red";
		if (!RedProof())
			result = LF_JailCallCrew.Call(callerUid, "Caller", true, T0, pages);
		ctx.EqualStr(LF_JailCallCrew.RESULT_SENT, result, "the call goes out");
		ctx.Equal(1, pages, "exactly one page");
		ctx.Equal(1, LF_JailCallCrew.PagedForTests().Count(), "one page was written");
		if (LF_JailCallCrew.PagedForTests().Count() == 1)
			ctx.EqualStr(freeUid, LF_JailCallCrew.PagedForTests()[0], "the page went to the free member");

		// A second call inside 300 s is refused.
		ctx.EqualStr(LF_JailCallCrew.RESULT_COOLDOWN, LF_JailCallCrew.Call(callerUid, "Caller", true, T0 + 299, pages), "a second call inside 300 s is refused");
		ctx.Equal(1, LF_JailCallCrew.PagedForTests().Count(), "the refused call paged nobody");

		// A caller with no organisation: no answer, no page.
		ctx.EqualStr(LF_JailCallCrew.RESULT_NO_ANSWER, LF_JailCallCrew.Call(loneUid, "Lone", true, T0, pages), "no organisation: nobody picks up");
		ctx.Equal(0, pages, "no organisation: no pages");
		ctx.Equal(1, LF_JailCallCrew.PagedForTests().Count(), "no organisation: still one page in all");
		ctx.EqualStr("#LF-JailCall_NoAnswer", LF_JailCallCrew.LineKey(LF_JailCallCrew.RESULT_NO_ANSWER), "the no-answer line");

		// A break already in prep: help is already coming.
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		LF_PrisonBreakConfig.UseForTest(config);
		LF_PrisonBreakEvent.SetClockForTests(T0 + 400);
		array<int> twoConstables = {LF_PoliceRanks.PATROL, LF_PoliceRanks.PATROL};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(freeUid), "the free member begins the prep");
		ctx.EqualStr(LF_JailCallCrew.RESULT_HELP_COMING, LF_JailCallCrew.Call(callerUid, "Caller", true, T0 + 400, pages), "a break in prep: help is already coming");
		ctx.Equal(0, pages, "help is already coming: no new page");
		ctx.EqualStr("#LF-JailCall_HelpComing", LF_JailCallCrew.LineKey(LF_JailCallCrew.RESULT_HELP_COMING), "the help-coming line");

		// Clean up what this test made.
		LF_PrisonBreakEvent.Finish("test");
		LF_Jail.Advance(callerUid, 100000);
		LF_Jail.Advance(jailedUid, 100000);
		LF_Jail.Advance(loneUid, 100000);
		LF_OrganizationManager.LeaveDirect(jailedUid);
		LF_OrganizationManager.LeaveDirect(freeUid);
		LF_OrganizationManager.LeaveDirect(callerUid);
		LF_JailCallCrew.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
	}
}
