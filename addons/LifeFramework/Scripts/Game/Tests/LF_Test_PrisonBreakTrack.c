// red-proof: 2026-11-29, cli test --no-build --red LF_Test_PrisonBreakTrack: RED PROOF OK (RedProof() skips the first
//   escape-phase sample, so the 30 s cadence and the got-away counts fail). Green without it.
//! Counts what LF_MapShares sends per player and key: "add:<player>:<key>" and "remove:<player>:<key>".
class LF_Test_PrisonBreakTrackSink : LF_MapShareSink
{
	ref array<string> m_aSent = {};

	override void Add(int playerId, LF_MapShareRow row)
	{
		m_aSent.Insert(string.Format("add:%1:%2", playerId, row.m_sKey));
	}

	override void Remove(int playerId, string key)
	{
		m_aSent.Insert(string.Format("remove:%1:%2", playerId, key));
	}

	int Count(string line)
	{
		int n;
		foreach (string sent : m_aSent)
		{
			if (sent == line)
				n++;
		}

		return n;
	}
}

//------------------------------------------------------------------------------------------------
//! police/prison-break-track (#5319, BB-7): with an injected clock the sampler sends one mark per
//! 30 s per escapee to on-duty officers only, and stops for one who got away or was retaken; outside
//! the escape and extraction phases no mark is sent. "Take back to cell" refuses a non-officer, an
//! unrestrained escapee and a non-escapee; accepted, it records `retaken` by the officer and the
//! sentence grows by the escape term (600 s by default).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakTrack : LF_Test
{
	protected static const int OFFICER = 1;
	protected static const int OFF_DUTY = 2;
	protected static const int CIVILIAN = 3;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-break-track";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "pbtrack-officer";
		string runnerUid = "pbtrack-runner";
		string goneUid = "pbtrack-gone";
		string stayerUid = "pbtrack-stayer";

		LF_MapShares.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		LF_PrisonBreakConfig.UseForTest(config);
		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin("48 0 64");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		officer.SetPoliceRank(LF_PoliceRanks.SENIOR);
		LF_PlayerAccountManager.GetOrCreate(runnerUid).SetWantedLevel(2);
		LF_PlayerAccountManager.GetOrCreate(goneUid).SetWantedLevel(2);
		LF_PlayerAccountManager.GetOrCreate(stayerUid).SetWantedLevel(2);
		ctx.True(LF_Jail.Arrest(officerUid, runnerUid, null), "the runner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, goneUid, null), "the second runner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, stayerUid, null), "the stayer is jailed");

		array<ref LF_PrisonBreakRow> rows = {};
		rows.Insert(LF_PrisonBreakRow.Create(runnerUid, LF_Jail.GetRemaining(runnerUid)));
		rows.Insert(LF_PrisonBreakRow.Create(goneUid, LF_Jail.GetRemaining(goneUid)));
		LF_PrisonBreak.ApplyAll(rows);

		LF_Test_PrisonBreakTrackSink sink = new LF_Test_PrisonBreakTrackSink();
		LF_Test_MapShareFacts facts = new LF_Test_MapShareFacts();
		facts.Set(OFFICER, officerUid, LF_MapShares.ROLE_POLICE, "");
		facts.Set(OFF_DUTY, "pbtrack-offduty", "", "");
		facts.Set(CIVILIAN, "pbtrack-civilian", "", "");
		LF_MapShares.SetSink(sink);
		LF_MapShares.SetFacts(facts);
		map<string, vector> positions = new map<string, vector>();
		positions.Set(runnerUid, "500 0 600");
		positions.Set(goneUid, "700 0 800");
		LF_PrisonBreakTrack.SetPositionsForTests(positions);

		string runnerKey = LF_PrisonBreakTrack.KEY_PREFIX + runnerUid;
		string goneKey = LF_PrisonBreakTrack.KEY_PREFIX + goneUid;
		string stayerKey = LF_PrisonBreakTrack.KEY_PREFIX + stayerUid;
		int t0 = 1800000000;

		// No break phase: nothing is sent.
		ctx.Equal(0, LF_PrisonBreakTrack.Sample(t0, LF_EPrisonBreakPhase.PREP), "no mark in the prep phase");
		ctx.Equal(0, sink.m_aSent.Count(), "nothing reaches anyone before the escape");

		// The escape phase: one batch per escapee, officer only.
		int sent;
		if (!RedProof())
			sent = LF_PrisonBreakTrack.Sample(t0, LF_EPrisonBreakPhase.ESCAPE);

		ctx.Equal(2, sent, "the first pass marks both escapees");
		ctx.Equal(1, sink.Count("add:1:" + runnerKey), "the on-duty officer sees the runner");
		ctx.Equal(1, sink.Count("add:1:" + goneKey), "the on-duty officer sees the second runner");
		ctx.Equal(0, sink.Count("add:2:" + runnerKey) + sink.Count("add:3:" + runnerKey), "an off-duty officer and a civilian see nothing");
		ctx.Equal(0, sink.Count("add:1:" + stayerKey), "the prisoner who stayed in is not marked");

		ctx.Equal(0, LF_PrisonBreakTrack.Sample(t0 + 10, LF_EPrisonBreakPhase.ESCAPE), "no batch 10 s later");
		ctx.Equal(0, LF_PrisonBreakTrack.Sample(t0 + 29, LF_EPrisonBreakPhase.ESCAPE), "no batch 29 s later");
		ctx.Equal(2, LF_PrisonBreakTrack.Sample(t0 + 30, LF_EPrisonBreakPhase.EXTRACTION), "the next batch at 30 s, in the extraction too");
		ctx.Equal(2, sink.Count("add:1:" + runnerKey), "the officer got the runner twice in 30 s");

		// One gets away: their mark goes and is not sent again.
		LF_PrisonBreakTrack.NoteGotAway(goneUid);
		ctx.Equal(1, sink.Count("remove:1:" + goneKey), "the mark of the escapee who got away leaves the officer's map");
		ctx.EqualStr(LF_PrisonBreakTrack.OUTCOME_ESCAPED, LF_PrisonBreakTrack.Outcome(goneUid), "the getaway is recorded");
		ctx.Equal(1, LF_PrisonBreakTrack.Sample(t0 + 60, LF_EPrisonBreakPhase.EXTRACTION), "only the runner is marked at 60 s");
		ctx.Equal(2, sink.Count("add:1:" + goneKey), "no mark for the escapee who got away");

		// Take back to cell: the refusals.
		float before = LF_Jail.GetRemaining(runnerUid);
		ctx.EqualStr(LF_PrisonBreakTrack.REFUSE_NOT_OFFICER, LF_PrisonBreakTrack.TakeBack("pbtrack-civilian", false, runnerUid, true), "a non-officer cannot take an escapee back");
		ctx.EqualStr(LF_PrisonBreakTrack.REFUSE_NOT_RESTRAINED, LF_PrisonBreakTrack.TakeBack(officerUid, true, runnerUid, false), "an unrestrained escapee cannot be taken back");
		ctx.EqualStr(LF_PrisonBreakTrack.REFUSE_NOT_ESCAPEE, LF_PrisonBreakTrack.TakeBack(officerUid, true, stayerUid, true), "a prisoner who never left is not an escapee");
		ctx.EqualFloat(before, LF_Jail.GetRemaining(runnerUid), 0.01, "a refusal adds no time");
		ctx.EqualStr("", LF_PrisonBreakTrack.Outcome(runnerUid), "a refusal records no outcome");

		// Accepted.
		ctx.EqualStr("", LF_PrisonBreakTrack.TakeBack(officerUid, true, runnerUid, true), "the officer takes the restrained escapee back");
		ctx.EqualStr(LF_PrisonBreakTrack.OUTCOME_RETAKEN, LF_PrisonBreakTrack.Outcome(runnerUid), "the outcome is retaken");
		ctx.EqualStr(officerUid, LF_PrisonBreakTrack.OutcomeBy(runnerUid), "by that officer");
		ctx.Equal(600, LF_PrisonEscape.TermSeconds(), "the shipped escape term is 600 s");
		ctx.EqualFloat(before + LF_PrisonEscape.TermSeconds(), LF_Jail.GetRemaining(runnerUid), 0.01, "the sentence grows by the escape term");
		ctx.False(LF_PrisonBreak.IsEscaped(runnerUid), "the runner is no longer escaped");
		ctx.True(LF_Jail.Confines(runnerUid), "the runner is held in the cell again");
		ctx.Equal(1, sink.Count("remove:1:" + runnerKey), "the retaken escapee's mark leaves the officer's map");
		ctx.Equal(0, LF_PrisonBreakTrack.Sample(t0 + 90, LF_EPrisonBreakPhase.EXTRACTION), "nobody is marked after the retake");
		ctx.EqualStr(LF_PrisonBreakTrack.REFUSE_NOT_ESCAPEE, LF_PrisonBreakTrack.TakeBack(officerUid, true, runnerUid, true), "a retaken prisoner cannot be taken back twice");

		// Clean up.
		LF_Jail.Advance(runnerUid, 100000);
		LF_Jail.Advance(goneUid, 100000);
		LF_Jail.Advance(stayerUid, 100000);
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_MapShares.ResetStatics();
		LF_MapShares.EnsureStarted();
		LF_PrisonBreakTrack.Install();
		LF_PrisonBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}
}
