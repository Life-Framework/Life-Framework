// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_PrisonTransferRun`: RED PROOF OK (hook skips the signature; "the run is signed" expected 1, got 0). Green with --only.
//------------------------------------------------------------------------------------------------
//! police/prison-transfer-run (#5657, DT-5): the van run to the compound gate. Only an on-duty officer
//! signs the log, only for a prisoner awaiting a transfer. Signed, the prisoner is neither pulled back
//! to the cell nor an escapee, and the 5-minute window is held. Seated in a vehicle, then inside the
//! `prison` place, the run completes and the clock moves to the prison term. An abandoned run (the
//! officer off duty) returns the prisoner to the cell rule: the window runs again and caps the cell.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonTransferRun : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-transfer-run";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "ptransfer-officer";
		string vanUid = "ptransfer-van";
		string leftUid = "ptransfer-left";
		string shortUid = "ptransfer-short";
		vector gate = "60 0 70";
		vector road = "900 0 900";

		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		LF_Jail.Configure(400, 3600, 1, 4);
		LF_Jail.SetCellOrigin("2000 0 2000");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		officer.SetPoliceRank(LF_PoliceRanks.SENIOR);
		LF_PlayerAccountManager.GetOrCreate(vanUid).SetWantedLevel(6);
		LF_PlayerAccountManager.GetOrCreate(leftUid).SetWantedLevel(6);
		LF_PlayerAccountManager.GetOrCreate(shortUid).SetWantedLevel(1);
		ctx.True(LF_Jail.Arrest(officerUid, vanUid, null), "the van prisoner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, leftUid, null), "the second prisoner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, shortUid, null), "the short prisoner is jailed");
		LF_Custody.OnBooked(vanUid, LF_Jail.GetRemaining(vanUid));
		LF_Custody.OnBooked(leftUid, LF_Jail.GetRemaining(leftUid));
		LF_Custody.OnBooked(shortUid, LF_Jail.GetRemaining(shortUid));
		ctx.True(LF_Custody.AwaitsTransfer(vanUid), "a 40-minute sentence awaits a transfer");
		ctx.True(LF_PrisonZone.AddZone("ptransfer-gate", "48 0 64", 80), "the compound's prison place is placed");

		// The server's checks: an officer on duty, a prisoner marked for transfer.
		ctx.False(LF_PrisonTransfer.Sign(officerUid, false, vanUid), "an off-duty officer cannot sign");
		ctx.False(LF_PrisonTransfer.Sign(officerUid, true, shortUid), "a cell prisoner is not marked for transfer");
		ctx.False(LF_PrisonTransfer.Sign(officerUid, true, "ptransfer-nobody"), "a stranger is not marked for transfer");

		// Log signed.
		// RedProof(): the log is not signed, so the run never starts and nothing completes (`--red`).
		if (!RedProof())
			ctx.True(LF_PrisonTransfer.Sign(officerUid, true, vanUid), "the officer signs the log");

		ctx.Equal(LF_EPrisonTransferState.SIGNED, LF_PrisonTransfer.GetState(vanUid), "the run is signed");
		ctx.False(LF_PrisonTransfer.Sign(officerUid, true, vanUid), "the same run is not signed twice");
		ctx.False(LF_Jail.Confines(vanUid), "a signed prisoner is not pulled back to the cell");
		ctx.False(LF_Jail.NoteEscape(vanUid, road, null), "a signed prisoner on the road is not an escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(vanUid), "no escapee status on the road");

		// In the vehicle, on the road: the window is held.
		ctx.Equal(LF_EPrisonTransferState.SIGNED, LF_PrisonTransfer.Step(vanUid, 5, true, false, false), "not seated yet");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(vanUid, 5, true, true, false), "seated in the vehicle");
		array<string> online = {vanUid};
		LF_Custody.TickOnline(400, online);
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(vanUid), "the drive holds the 5-minute window");

		// Arrival at the gate completes it and moves the clock to the prison term.
		ctx.Equal(LF_EPrisonTransferState.COMPLETE, LF_PrisonTransfer.Step(vanUid, 5, true, true, true), "arrival at the gate completes the run");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(vanUid), "the prisoner is at the Correctional Center");
		float remaining = LF_Jail.GetRemaining(vanUid);
		ctx.True(remaining <= LF_CustodyRules.PRISON_CAP_SECONDS && remaining > 0, string.Format("the clock is the prison term (remaining %1)", remaining));
		ctx.False(LF_PrisonTransfer.IsRunning(vanUid), "a completed run is over");
		ctx.False(LF_Jail.Confines(vanUid), "at the Correctional Center the zone holds them, not the station cell");

		// An abandoned run: the officer goes off duty, the prisoner is back under the cell rule.
		ctx.True(LF_PrisonTransfer.Sign(officerUid, true, leftUid), "the officer signs for the second prisoner");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(leftUid, 5, true, true, false), "the second prisoner is seated");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(leftUid, 10, false, true, false), "a moment away is tolerated");
		ctx.Equal(LF_EPrisonTransferState.NONE, LF_PrisonTransfer.Step(leftUid, 10, false, true, false), "the officer away too long abandons the run");
		ctx.False(LF_PrisonTransfer.IsRunning(leftUid), "no run after the abandon");
		online = {leftUid};
		LF_Custody.TickOnline(LF_CustodyRules.TRANSFER_WAIT_SECONDS, online);
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(leftUid), "the window runs again and the cell takes them");
		ctx.True(LF_Jail.GetRemaining(leftUid) <= LF_CustodyRules.CELL_FALLBACK_CAP_SECONDS, "the cell caps the rest");

		ctx.True(LF_Jail.GetRemaining(vanUid) > 0, "the van prisoner is still serving");

		LF_Jail.ReleaseEarly(vanUid);
		LF_Jail.ReleaseEarly(leftUid);
		LF_Jail.ReleaseEarly(shortUid);
		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_PrisonBreak.ResetStatics();
	}
}
