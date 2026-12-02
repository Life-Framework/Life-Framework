// red-proof: RED-OK police/take-back-returns-cuffs, 2026-12-01 `tools\cli test --no-build --red LF_Test_TakeBackReturnsCuffs`: with the TakeBack call skipped (the 0.4.0 behaviour: TakeBack never called LF_Restraint.OnJailed) `the officer has the cuffs back`, `the escapee is free of the cuffs` and `no hold is left behind (expected 0, got 1)` fail; with it, green.
//! police/take-back-returns-cuffs (#5747 follow-up): "Take back to cell" on a cuffed escapee takes the
//! cuffs off and hands the pair back to the officer. Before, the pair stayed on the escapee's wrists
//! (the hold never ended), so the officer went on without cuffs, and a clock-out then clock-in
//! restored a duty kit without them.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_TakeBackReturnsCuffs : LF_Test
{
	static const ResourceName CUFFS_PREFAB = "{DE0B6FEBDCECC6FF}Prefabs/Items/Roleplay/Handcuffs.et";
	protected static const string OFFICER_UID = "takeback-cuffs-officer";
	protected static const string RUNNER_UID = "takeback-cuffs-runner";

	override string GetName()
	{
		return "police/take-back-returns-cuffs";
	}

	override void Run(LF_TestContext ctx)
	{
		IEntity officer = LF_TestCharacterFixture.Spawn(ctx);
		IEntity runner = LF_TestCharacterFixture.Spawn(ctx);
		if (!officer || !runner)
		{
			LF_TestCharacterFixture.Delete(officer);
			LF_TestCharacterFixture.Delete(runner);
			return;
		}

		LF_Restraint.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin("48 0 64");

		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(OFFICER_UID);
		account.SetFaction(LF_Faction.POLICE);
		account.SetOnDuty(true);
		account.SetPoliceRank(LF_PoliceRanks.SENIOR);
		LF_PlayerAccountManager.GetOrCreate(RUNNER_UID).SetWantedLevel(2);
		ctx.True(LF_Jail.Arrest(OFFICER_UID, RUNNER_UID, null), "the runner is jailed");
		array<ref LF_PrisonBreakRow> rows = {};
		rows.Insert(LF_PrisonBreakRow.Create(RUNNER_UID, LF_Jail.GetRemaining(RUNNER_UID)));
		LF_PrisonBreak.ApplyAll(rows);

		// The officer cuffed the escapee on the run: the pair left the officer's inventory for the wrists.
		SCR_ChimeraCharacter runnerChimera = SCR_ChimeraCharacter.Cast(runner);
		runnerChimera.LF_SetRestrained(true);
		LF_Restraint.RecordHold(RUNNER_UID, OFFICER_UID, CUFFS_PREFAB);
		ctx.True(LF_Restraint.IsRestrained(runner), "the escapee is cuffed");
		ctx.False(LF_TestCharacterFixture.HasItem(officer, CUFFS_PREFAB), "the officer holds no cuffs while the escapee wears them");

		string result;
		if (!RedProof())
			result = LF_PrisonBreakTrack.TakeBack(OFFICER_UID, true, RUNNER_UID, true, runner, officer);

		ctx.EqualStr("", result, "the officer takes the escapee back to the cell");
		ctx.True(LF_TestCharacterFixture.HasItem(officer, CUFFS_PREFAB), "the officer has the cuffs back");
		ctx.False(LF_Restraint.IsRestrained(runner), "the escapee is free of the cuffs");
		ctx.Equal(0, LF_Restraint.HoldCount(), "no hold is left behind");

		LF_Jail.Advance(RUNNER_UID, 100000);
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_Restraint.ResetStatics();
		LF_PrisonBreakTrack.Install();
		LF_Jail.SyncPlacedCell();
		LF_TestCharacterFixture.Delete(officer);
		LF_TestCharacterFixture.Delete(runner);
	}
}
