// red-proof: 2026-11-29, cli test --no-build --red LF_Test_PrisonBreakOutcome: RED PROOF OK (RedProof() skips
//   EndIfAllSettled, so nothing settles: "the outcome finishes the break (expected 0, got 4)", the lock and the
//   5400 s cooldown fail). Green without it.
//------------------------------------------------------------------------------------------------
//! police/prison-break-outcome (#5321, BB-8): a break with two escapees (one gets away, one is taken
//! back) and three officers on duty. With everyone settled the extraction moves to the outcome at
//! once; each officer under the cap gets exactly $50 once (a second settle pays nothing), the one at
//! the cap gets $0 and a logged refusal; the retaken uid is barred for 86400 s and a new BeginPrep
//! does not count them; the escaped uid is free; one summary notice; Finish frees the big-job lock and
//! the island cooldown is 5400 s.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakOutcome : LF_Test
{
	protected static const int T0 = 1800000000;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-break-outcome";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_PlayerAccount Officer(string uid)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		account.SetFaction(LF_Faction.POLICE);
		account.SetOnDuty(true);
		account.SetPoliceRank(LF_PoliceRanks.PATROL);
		return account;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakOutcome.ResetStatics();

		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();

		string starterUid = "pb-outcome-starter";
		string awayUid = "pb-outcome-away";
		string backUid = "pb-outcome-back";
		string officerA = "pb-outcome-officer-a";
		string officerB = "pb-outcome-officer-b";
		string officerCapped = "pb-outcome-officer-capped";

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_sDoubleRankId = "senior";
		LF_PrisonBreakConfig.UseForTest(config);

		LF_PlayerAccountManager.GetOrCreate(starterUid).SetWantedLevel(0);
		LF_PlayerAccountManager.GetOrCreate(awayUid);
		LF_PlayerAccountManager.GetOrCreate(backUid);
		LF_PlayerAccount accountA = Officer(officerA);
		LF_PlayerAccount accountB = Officer(officerB);
		LF_PlayerAccount accountCapped = Officer(officerCapped);

		// The third officer already earned the hour's cap.
		for (int i = 0; i < 10; i++)
		{
			if (LF_DutyBonus.AwardUid(officerCapped, LF_DutyBonusKind.STOLEN_CAR) <= 0)
				break;
		}

		LF_Organization org = LF_OrganizationManager.Create(starterUid, "Break Outcome Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		LF_OrganizationManager.JoinDirect(org.GetId(), awayUid, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), backUid, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(awayUid, 3600, 1, null), "the first member serves an hour");
		ctx.True(LF_Jail.Imprison(backUid, 3600, 1, null), "the second member serves an hour");

		array<int> oneSergeant = {config.DoubleRankIndex()};
		LF_PrisonBreakEvent.SetOfficersForTests(oneSergeant);
		array<string> officers = {officerA, officerB, officerCapped};
		LF_PrisonBreakOutcome.SetOfficersForTests(officers);
		LF_PrisonBreakEvent.SetClockForTests(T0);
		LF_PrisonBreakTrack.NoteGotAway(backUid);	// a record left from an earlier break
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(starterUid), "the break starts");
		ctx.EqualStr("", LF_PrisonBreakTrack.Outcome(backUid), "a new break forgets the last break's outcomes");
		ctx.Equal(2, LF_PrisonBreakEvent.Prisoners().Count(), "two members count inside");

		// Escape: both walk out.
		int prepEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(prepEnds);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Tick(prepEnds), "prep -> escape");
		array<ref LF_PrisonBreakRow> rows = {};
		rows.Insert(LF_PrisonBreakRow.Create(awayUid, LF_Jail.GetRemaining(awayUid)));
		rows.Insert(LF_PrisonBreakRow.Create(backUid, LF_Jail.GetRemaining(backUid)));
		LF_PrisonBreak.ApplyAll(rows);
		int escapeEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(escapeEnds);
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Tick(escapeEnds), "escape -> extraction");

		// Extraction: one gets away, one is taken back.
		int now = escapeEnds + 120;
		LF_PrisonBreakEvent.SetClockForTests(now);
		ctx.False(LF_PrisonBreakOutcome.EndIfAllSettled(now), "with both still out the extraction goes on");
		LF_PrisonBreakTrack.NoteGotAway(awayUid);
		LF_PrisonBreak.ClearEscaped(awayUid);
		ctx.EqualStr("", LF_PrisonBreakTrack.TakeBack(officerA, true, backUid, true), "an officer takes the second escapee back");

		int pendingA = LF_DutyBonus.Pending(accountA);
		int pendingB = LF_DutyBonus.Pending(accountB);
		int pendingCapped = LF_DutyBonus.Pending(accountCapped);
		int refusals = LF_DutyBonus.GetRefusalCount();

		bool ended;
		if (!RedProof())
			ended = LF_PrisonBreakOutcome.EndIfAllSettled(now);

		ctx.True(ended, "everyone settled: the break moves to its outcome at once");
		ctx.Equal(LF_EPrisonBreakPhase.OUTCOME, LF_PrisonBreakEvent.Phase(), "the break is in its outcome");

		// The pay.
		ctx.Equal(pendingA + 50, LF_DutyBonus.Pending(accountA), "officer A gets $50 for the one retaken");
		ctx.Equal(pendingB + 50, LF_DutyBonus.Pending(accountB), "officer B gets $50 too");
		ctx.Equal(pendingCapped, LF_DutyBonus.Pending(accountCapped), "the officer at the cap gets $0");
		ctx.Equal(refusals + 1, LF_DutyBonus.GetRefusalCount(), "the capped award is a logged refusal");
		ctx.Equal(1, LF_PrisonBreakOutcome.NoticeCount(), "one summary notice");
		ctx.EqualStr("1 / 1", LF_PrisonBreakOutcome.LastNoticeArg(), "the notice says one out, one back inside");

		// A second settle pays nothing.
		ctx.Equal(-1, LF_PrisonBreakOutcome.Settle(now, LF_PrisonBreakEvent.Prisoners()), "a second settle is refused");
		ctx.Equal(pendingA + 50, LF_DutyBonus.Pending(accountA), "a second settle pays nothing");
		ctx.Equal(1, LF_PrisonBreakOutcome.NoticeCount(), "and sends no second notice");

		// The prisoners.
		ctx.True(LF_PrisonBreakEvent.IsBarred(backUid, now + 86399), "the retaken uid is barred for a day");
		ctx.False(LF_PrisonBreakEvent.IsBarred(backUid, now + 86400), "the bar ends at now + 86400 s");
		ctx.True(LF_Jail.IsServing(backUid), "the retaken uid is back in the cell");
		ctx.False(LF_Jail.IsServing(awayUid), "the escaped uid is free");
		ctx.False(LF_PrisonBreak.IsEscaped(awayUid), "the escaped uid is no longer escaped custody");
		ctx.False(LF_PrisonBreakEvent.IsBarred(awayUid, now), "the escaped uid is not barred");

		// The outcome phase ends: the lock goes, the cooldown starts.
		int outcomeEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(outcomeEnds);
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Tick(outcomeEnds), "the outcome finishes the break");
		ctx.True(LF_BigJobLock.RunningJob(LF_BigJobLock.Now()).IsEmpty(), "the big-job lock is released");
		ctx.Equal(5400, LF_PrisonBreakRules.CooldownSecondsLeft(config, outcomeEnds), "the island cooldown is 5400 s");

		// A new break after the cooldown does not count the retaken uid.
		LF_PrisonBreakEvent.SetClockForTests(outcomeEnds + 5400);
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE, LF_PrisonBreakEvent.BeginPrep(starterUid), "the barred, retaken member does not count for a new break");

		// Clean up what this test made.
		LF_Jail.Advance(awayUid, 100000);
		LF_Jail.Advance(backUid, 100000);
		accountA.SetOnDuty(false);
		accountB.SetOnDuty(false);
		accountCapped.SetOnDuty(false);
		LF_OrganizationManager.LeaveDirect(awayUid);
		LF_OrganizationManager.LeaveDirect(backUid);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_PrisonBreakOutcome.ResetStatics();
		LF_PrisonBreakOutcome.Install();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakTrack.Install();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_TestPrisonBreakFixture.Release(extractPoint);
	}
}
