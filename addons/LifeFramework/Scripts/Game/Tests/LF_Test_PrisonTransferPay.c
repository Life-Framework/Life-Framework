// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_PrisonTransferPay`: RED-OK (hook skips the gate step;
// "one transport bonus waits for clock-out" expected 25, got 0). Green with --only.
//------------------------------------------------------------------------------------------------
//! police/prison-transfer-pay (#5659, DT-7): the transport bonus. A run that reaches the compound gate
//! adds one PRISON_TRANSFER bonus to the signing officer's pending duty pay; an abandoned run adds
//! nothing; an hour of transfers stops at the rank's bonus cap, the cap that keeps shift plus bonus
//! on the police rung ($450 an hour at most, checked by `tools\cli economy`).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonTransferPay : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-transfer-pay";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "ptpay-officer";
		string vanUid = "ptpay-van";
		string leftUid = "ptpay-left";

		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_DutyBonus.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		LF_Jail.Configure(400, 3600, 1, 4);
		LF_Jail.SetCellOrigin("2000 0 2000");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		officer.SetPoliceRank(LF_PoliceRanks.SENIOR);
		LF_PlayerAccountManager.GetOrCreate(vanUid).SetWantedLevel(6);
		LF_PlayerAccountManager.GetOrCreate(leftUid).SetWantedLevel(6);
		ctx.True(LF_Jail.Arrest(officerUid, vanUid, null), "the van prisoner is jailed");
		ctx.True(LF_Jail.Arrest(officerUid, leftUid, null), "the second prisoner is jailed");
		LF_Custody.OnBooked(vanUid, LF_Jail.GetRemaining(vanUid));
		LF_Custody.OnBooked(leftUid, LF_Jail.GetRemaining(leftUid));
		ctx.True(LF_PrisonZone.AddZone("ptpay-gate", "48 0 64", 80), "the compound's prison place is placed");
		ctx.Equal(25, LF_DutyBonus.AmountFor(LF_DutyBonusKind.PRISON_TRANSFER), "a transfer is $25");

		// A completed run: one bonus, waiting for clock-out.
		ctx.True(LF_PrisonTransfer.Sign(officerUid, true, vanUid), "the officer signs for the van prisoner");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(vanUid, 5, true, true, false), "the prisoner is seated");
		// RedProof(): the van never reaches the gate, so no bonus is earned (`--red`).
		if (!RedProof())
			ctx.Equal(LF_EPrisonTransferState.COMPLETE, LF_PrisonTransfer.Step(vanUid, 5, true, true, true), "the run completes at the gate");

		ctx.Equal(25, LF_DutyBonus.Pending(officer), "one transport bonus waits for clock-out");
		ctx.Equal(LF_EPrisonTransferState.NONE, LF_PrisonTransfer.Step(vanUid, 5, true, true, true), "a completed run steps no further");
		ctx.Equal(25, LF_DutyBonus.Pending(officer), "the same run pays once");

		// An abandoned run: nothing.
		ctx.True(LF_PrisonTransfer.Sign(officerUid, true, leftUid), "the officer signs for the second prisoner");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(leftUid, 5, true, true, false), "the second prisoner is seated");
		ctx.Equal(LF_EPrisonTransferState.NONE, LF_PrisonTransfer.Step(leftUid, 20, false, true, false), "the officer away too long abandons the run");
		ctx.Equal(25, LF_DutyBonus.Pending(officer), "an abandoned run pays nothing");

		// A self-transfer pays nothing.
		ctx.Equal(0, LF_PrisonTransferPay.PayAt(officerUid, officerUid, 50000), "an officer transferring themselves earns nothing");

		// An hour of transfers stops at the rank's cap; shift plus bonus stays on the police rung.
		LF_PlayerAccount hourly = LF_PlayerAccountManager.GetOrCreate("ptpay-hourly");
		hourly.SetFaction(LF_Faction.POLICE);
		hourly.SetOnDuty(true);
		hourly.SetPoliceRank(LF_PoliceRanks.SENIOR);
		int hour = 0;
		for (int i = 0; i < 12; i++)
			hour += LF_PrisonTransferPay.PayAt("ptpay-hourly", "ptpay-prisoner-" + i, 60000 + i * 240);

		int cap = LF_DutyBonus.PoliceCap(LF_PoliceRanks.SENIOR);
		ctx.Equal(cap, hour, string.Format("twelve transfers in an hour stop at the $%1 cap", cap));
		// The shift rate is pack data (DebugWorld's jobs config is not the rung); `tools\cli economy` checks
		// shift plus the full cap against the $450 police ceiling (RF-7).
		ctx.Equal(cap, LF_DutyBonus.Pending(hourly), "the hour's bonus pending is the cap, never more");
		ctx.Equal(25, LF_PrisonTransferPay.PayAt("ptpay-hourly", "ptpay-prisoner-next", 60000 + 3600), "the next hour earns again");

		hourly.SetOnDuty(false);
		ctx.Equal(0, LF_PrisonTransferPay.PayAt("ptpay-hourly", "ptpay-prisoner-off", 70000), "an officer off duty earns nothing");

		LF_Jail.ReleaseEarly(vanUid);
		LF_Jail.ReleaseEarly(leftUid);
		LF_DutyBonus.ResetStatics();
		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonZone.ResetStatics();
		LF_PrisonBreak.ResetStatics();
	}
}
