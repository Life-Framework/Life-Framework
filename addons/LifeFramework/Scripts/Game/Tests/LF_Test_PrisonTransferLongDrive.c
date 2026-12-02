// red-proof: 2026-12-01 `tools/cli test --no-build --only LF_Test_PrisonTransferLongDrive` on the unfixed gate check: FAIL police/prison-transfer-long-drive (transfer refused at the gate, remaining 270). Green with the fix.
//------------------------------------------------------------------------------------------------
//! police/prison-transfer-long-drive (#5676): the Everon drive from the station to the compound gate is
//! about 7.5 km, 6.5 minutes. A prisoner signed with 11 minutes left reaches the gate with under 10:
//! the run still completes and the prisoner serves the rest at the Correctional Center, not thrown back
//! to the cell rule at the gate after the officer drove the whole way. The restart resume takes the same
//! rule. Signing still needs more than 10 minutes left.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonTransferLongDrive : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-transfer-long-drive";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "plongdrive-officer";
		string vanUid = "plongdrive-van";
		string lateUid = "plongdrive-late";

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
		LF_PlayerAccountManager.GetOrCreate(lateUid).SetWantedLevel(6);
		ctx.True(LF_Jail.Arrest(officerUid, vanUid, null), "the van prisoner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, lateUid, null), "the second prisoner is jailed");
		LF_Custody.OnBooked(vanUid, LF_Jail.GetRemaining(vanUid));
		LF_Custody.OnBooked(lateUid, LF_Jail.GetRemaining(lateUid));
		ctx.True(LF_PrisonZone.AddZone("plongdrive-gate", "48 0 64", 80), "the compound's prison place is placed");

		// 11 minutes left at the desk: the officer may sign.
		float vanLeft = LF_Jail.GetRemaining(vanUid);
		LF_Jail.Credit(vanUid, vanLeft - 660);
		ctx.True(LF_Custody.AwaitsTransfer(vanUid), "11 minutes left: the prisoner awaits a transfer");
		ctx.True(LF_PrisonTransfer.Sign(officerUid, true, vanUid), "the officer signs the log");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(vanUid, 5, true, true, false), "seated in the vehicle");

		// The 6.5-minute drive: the clock runs under 10 minutes on the road.
		LF_Jail.Credit(vanUid, 390);
		array<string> online = {vanUid};
		LF_Custody.TickOnline(390, online);
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(vanUid), "the drive holds the tier");
		ctx.True(LF_Jail.GetRemaining(vanUid) < LF_CustodyRules.CELL_MAX_SECONDS, "under 10 minutes left on arrival");

		// RedProof(): the prisoner never reaches the gate, so the run does not complete (`--red`).
		bool atGate = true;
		if (RedProof())
			atGate = false;

		ctx.Equal(LF_EPrisonTransferState.COMPLETE, LF_PrisonTransfer.Step(vanUid, 5, true, true, atGate), "arrival at the gate completes the long drive");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(vanUid), "the prisoner serves the rest at the Correctional Center");
		ctx.True(LF_Jail.GetRemaining(vanUid) > 0, "the term is still running");

		// Signing is unchanged: 10 minutes or less left at the desk is the cell.
		float lateLeft = LF_Jail.GetRemaining(lateUid);
		LF_Jail.Credit(lateUid, lateLeft - 500);
		ctx.False(LF_PrisonTransfer.Sign(officerUid, true, lateUid), "under 10 minutes left: the log is not signed");
		ctx.False(LF_Custody.StartTransfer(lateUid), "an unsigned transfer still needs more than 10 minutes");

		LF_Jail.ReleaseEarly(vanUid);
		LF_Jail.ReleaseEarly(lateUid);
		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_PrisonBreak.ResetStatics();
	}
}
