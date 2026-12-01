// red-proof: 2026-12-01, cli test --no-build --red LF_Test_PrisonZoneEscape: RED PROOF OK (RedProof() skips the walk out of the zone, so the escapee, its Escaped custody row and its mark all fail). Green without it.
// red-proof: 2026-12-01 (#5814), cli test --no-build --only LF_Test_PrisonZoneEscape on the unfixed Judge: FAIL "a CELL prisoner is not judged by the zone (expected 0, got 2)" and the same for TRANSFER_PENDING; green with the PRISON-tier gate.
//------------------------------------------------------------------------------------------------
//! police/prison-zone-escape (#5655, DT-3): with a prison zone placed (a circle given by the test, no
//! world coordinate in core), a serving prisoner inside it is fine; outside it, with no break window,
//! they are an escapee through the break's own status: on the wanted board as "Escaped custody", marked
//! for on-duty officers by LF_PrisonBreakTrack in any phase, and "Take back to cell" returns them. A
//! player whose sentence is over is not a prisoner and never becomes an escapee. With no zone placed the
//! rule does nothing. Only the PRISON custody tier is judged: a CELL or TRANSFER_PENDING prisoner in the
//! station cell, outside every zone, is not an escapee (#5814).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonZoneEscape : LF_Test
{
	protected static const int OFFICER = 1;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-zone-escape";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "pzone-officer";
		string runnerUid = "pzone-runner";
		string stayerUid = "pzone-stayer";
		string freedUid = "pzone-freed";
		string cellUid = "pzone-cell";
		string waitingUid = "pzone-waiting";
		vector inside = "60 0 70";
		vector outside = "900 0 900";
		// The station cell sits far from the compound, outside every zone.
		vector station = "2000 0 2000";

		LF_MapShares.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_Custody.ResetStatics();
		ctx.True(LF_Custody.EnsureSubscribed(), "the custody store listens for bookings");
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		// 600 s per wanted level: wanted 2 waits for a transfer (1200 s), wanted 1 is the station cell (600 s).
		LF_Jail.Configure(600, 3000, 1, 4);
		LF_Jail.SetCellOrigin(station);

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		officer.SetPoliceRank(LF_PoliceRanks.SENIOR);
		LF_PlayerAccountManager.GetOrCreate(runnerUid).SetWantedLevel(2);
		LF_PlayerAccountManager.GetOrCreate(stayerUid).SetWantedLevel(2);
		LF_PlayerAccountManager.GetOrCreate(freedUid).SetWantedLevel(2);
		ctx.True(LF_Jail.Arrest(officerUid, runnerUid, null), "the runner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, stayerUid, null), "the stayer is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, freedUid, null), "the third prisoner is jailed");
		LF_PlayerAccountManager.GetOrCreate(cellUid).SetWantedLevel(1);
		LF_PlayerAccountManager.GetOrCreate(waitingUid).SetWantedLevel(2);
		ctx.True(LF_Jail.Arrest(officerUid, cellUid, null), "the cell prisoner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, waitingUid, null), "the waiting prisoner is jailed");
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(cellUid), "a short sentence is the station cell");
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(waitingUid), "a long sentence waits for the van");

		// The runner, the stayer and the third prisoner reach the Correctional Center; the waiting one does not.
		ctx.True(LF_Custody.StartTransfer(runnerUid), "the runner is transferred");
		ctx.True(LF_Custody.StartTransfer(stayerUid), "the stayer is transferred");
		ctx.True(LF_Custody.StartTransfer(freedUid), "the third prisoner is transferred");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(runnerUid), "the runner serves at the Correctional Center");

		// No zone placed: the rule has nothing to say.
		ctx.False(LF_PrisonZone.IsPlaced(), "no zone is placed yet");
		ctx.Equal(LF_EPrisonZoneVerdict.NOT_APPLICABLE, LF_PrisonZone.Judge(runnerUid, outside, null, 80, System.GetUnixTime()), "with no zone the rule does not apply");
		ctx.False(LF_PrisonBreak.IsEscaped(runnerUid), "no zone, no escapee");

		// The zone is a circle round the cell, the way a placed component would register it.
		ctx.False(LF_PrisonZone.AddZone("", "48 0 64", 80), "a zone with no id is refused");
		ctx.False(LF_PrisonZone.AddZone("pzone", "48 0 64", 0), "a zone with no radius is refused");
		ctx.True(LF_PrisonZone.AddZone("pzone", "48 0 64", 80), "the zone is placed");
		ctx.True(LF_PrisonZone.IsPlaced(), "a zone is placed");
		ctx.True(LF_PrisonZone.Contains(inside), "the yard is inside the zone");
		ctx.False(LF_PrisonZone.Contains(outside), "the far field is outside it");

		// Inside the zone a prisoner is fine, even away from the cell volume.
		ctx.False(LF_Jail.NoteEscape(stayerUid, inside, null), "a prisoner inside the zone is not an escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(stayerUid), "the stayer has no escaped status");
		ctx.Equal(LF_EPrisonZoneVerdict.INSIDE, LF_PrisonZone.Judge(stayerUid, inside, null, 80, System.GetUnixTime()), "inside reads INSIDE");

		// #5814: the station-cell tiers stand outside every zone and are not escapees; the cell volume
		// stays their line.
		ctx.Equal(LF_EPrisonZoneVerdict.NOT_APPLICABLE, LF_PrisonZone.Judge(cellUid, station, null, 600, System.GetUnixTime()), "a CELL prisoner is not judged by the zone");
		ctx.False(LF_Jail.NoteEscape(cellUid, station, null), "a CELL prisoner in the station cell is not an escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(cellUid), "the CELL prisoner has no escaped status");
		ctx.Equal(LF_EPrisonZoneVerdict.NOT_APPLICABLE, LF_PrisonZone.Judge(waitingUid, station, null, 1200, System.GetUnixTime()), "a TRANSFER_PENDING prisoner is not judged by the zone");
		ctx.False(LF_Jail.NoteEscape(waitingUid, station, null), "a prisoner waiting for the van in the station cell is not an escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(waitingUid), "the waiting prisoner has no escaped status");

		// Outside the zone, outside a break: an escapee through the break's own status.
		int reportsBefore = LF_WantedReports.CountFor(runnerUid);
		float runnerRemaining = LF_Jail.GetRemaining(runnerUid);
		bool left;
		// RedProof(): the runner never leaves the zone (`--red`).
		if (!RedProof())
			left = LF_Jail.NoteEscape(runnerUid, outside, null);

		ctx.True(left, "a prisoner outside the zone is reported as an escape");
		ctx.True(LF_PrisonBreak.IsEscaped(runnerUid), "the runner has the escaped status of the break");
		ctx.EqualFloat(runnerRemaining, LF_PrisonBreak.EscapedRemaining(runnerUid), 0.01,"the escape keeps the remaining time");
		ctx.True(LF_PrisonEscape.HasWantedRow(runnerUid, LF_PrisonEscape.OFFENCE_ESCAPED), "the runner is on the board as Escaped custody");
		ctx.True(LF_WantedReports.CountFor(runnerUid) > reportsBefore, "the escape is reported to dispatch");
		ctx.False(LF_Jail.Confines(runnerUid), "an escapee is no longer pulled back to the cell");
		ctx.False(LF_Jail.NoteEscape(runnerUid, outside, null), "one report per escape");
		ctx.False(LF_PrisonBreak.IsEscaped(stayerUid), "the stayer is still not an escapee");
		ctx.True(LF_PrisonZone.HasEscapees(), "the sampler has an escapee to hunt outside a break");

		// Tracked like a break escapee: an on-duty officer gets the mark with no break running.
		LF_Test_PrisonBreakTrackSink sink = new LF_Test_PrisonBreakTrackSink();
		LF_Test_MapShareFacts facts = new LF_Test_MapShareFacts();
		facts.Set(OFFICER, officerUid, LF_MapShares.ROLE_POLICE, "");
		LF_MapShares.SetSink(sink);
		LF_MapShares.SetFacts(facts);
		map<string, vector> positions = new map<string, vector>();
		positions.Set(runnerUid, outside);
		LF_PrisonBreakTrack.SetPositionsForTests(positions);
		string runnerKey = LF_PrisonBreakTrack.KEY_PREFIX + runnerUid;
		int t0 = 1800000000;
		ctx.Equal(1, LF_PrisonBreakTrack.Sample(t0, LF_EPrisonBreakPhase.PREP), "the escapee is marked with no break running");
		ctx.Equal(1, sink.Count("add:1:" + runnerKey), "the on-duty officer sees the escapee");
		ctx.Equal(0, sink.Count("add:1:" + LF_PrisonBreakTrack.KEY_PREFIX + stayerUid), "the stayer is not marked");

		// A prisoner whose sentence is over is released, not an escapee.
		LF_Jail.Advance(freedUid, 100000);
		ctx.False(LF_Jail.IsServing(freedUid), "the third prisoner served their time");
		ctx.False(LF_Jail.NoteEscape(freedUid, outside, null), "a released player outside the zone is not an escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(freedUid), "a released player has no escaped status");
		ctx.Equal(LF_EPrisonZoneVerdict.NOT_APPLICABLE, LF_PrisonZone.Judge(freedUid, outside, null, 0, System.GetUnixTime()), "a released player is not judged");

		// Take back to cell: the same action as for a break escapee.
		float before = LF_Jail.GetRemaining(runnerUid);
		ctx.EqualStr("", LF_PrisonBreakTrack.TakeBack(officerUid, true, runnerUid, true), "the officer takes the escapee back");
		ctx.False(LF_PrisonBreak.IsEscaped(runnerUid), "the runner is no longer escaped");
		ctx.EqualFloat(before + LF_PrisonEscape.TermSeconds(), LF_Jail.GetRemaining(runnerUid), 0.01, "the sentence grows by the escape term");
		ctx.Equal(1, sink.Count("remove:1:" + runnerKey), "the retaken escapee's mark leaves the officer's map");
		ctx.False(LF_PrisonZone.HasEscapees(), "nobody is left to hunt");

		// Clean up.
		LF_Jail.Advance(runnerUid, 100000);
		LF_Jail.Advance(stayerUid, 100000);
		LF_Jail.Advance(cellUid, 100000);
		LF_Jail.Advance(waitingUid, 100000);
		LF_Custody.ResetStatics();
		LF_Custody.EnsureSubscribed();
		LF_PrisonZone.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_MapShares.ResetStatics();
		LF_MapShares.EnsureStarted();
		LF_PrisonBreakTrack.Install();
		LF_PrisonBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}
}
