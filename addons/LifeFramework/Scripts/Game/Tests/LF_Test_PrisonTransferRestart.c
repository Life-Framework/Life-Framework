// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_PrisonTransferRestart`: RED PROOF OK (hook skips the load; "the signed prisoner awaits a transfer again after the restart" expected 1, got 0). Green with --only.
//------------------------------------------------------------------------------------------------
//! police/prison-transfer-restart (#5658, DT-6): a restart in the middle of the van run. The whole
//! store is saved with one prisoner seated in the van and one only signed for, the session forgets
//! the runs and the custody tiers, and the store loads in its real order (the jail payload, then
//! "custody", then "prisontransfer"). The seated prisoner is at the Correctional Center on the
//! prison term and spawns inside the prison place; the signed one is back under the cell rule with
//! the 5-minute window to run. Loading twice credits nothing twice, and a save from before the
//! section resumes no run.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_PrisonTransferRestart : LF_Test
{
	static const string OFFICER_UID = "ptrestart-officer";
	static const string VAN_UID = "ptrestart-van";
	static const string SIGNED_UID = "ptrestart-signed";
	static const string ZONE_ID = "ptrestart-gate";
	//! 40 minutes: above the cell's 10, so both prisoners await a transfer.
	static const int SENTENCE_SECONDS = 2400;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-transfer-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

		LF_SavePayload section = LF_SaveSections.Get(LF_PrisonTransferSavePayload.NAME);
		ctx.NotNull(section, "prisontransfer is a registered save section");
		ctx.True(section && section.Order() > LF_SaveSections.Get(LF_CustodySavePayload.NAME).Order(), "the transfer section applies after the custody section");

		// Only this test's own rows: `wt e2e` saves the store at the end of its first boot, so other
		// sections' seeded state must come through untouched (no ResetStatics, no jail Configure).
		vector oldCell = LF_Jail.GetCellOrigin();
		vector cell = "2000 0 2000";
		LF_Jail.SetCellOrigin(cell);
		ctx.True(LF_PrisonZone.AddZone(ZONE_ID, "48 0 64", 80), "the compound's prison place is placed");
		LF_PrisonTransfer.Abandon(VAN_UID, "test setup");
		LF_PrisonTransfer.Abandon(SIGNED_UID, "test setup");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(OFFICER_UID);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		officer.SetPoliceRank(LF_PoliceRanks.SENIOR);
		ctx.True(LF_Jail.Imprison(VAN_UID, SENTENCE_SECONDS, 6, null), "the van prisoner is jailed");
		ctx.True(LF_Jail.Imprison(SIGNED_UID, SENTENCE_SECONDS, 6, null), "the signed prisoner is jailed");
		LF_Custody.OnBooked(VAN_UID, LF_Jail.GetRemaining(VAN_UID));
		LF_Custody.OnBooked(SIGNED_UID, LF_Jail.GetRemaining(SIGNED_UID));
		float before = LF_Jail.GetRemaining(VAN_UID);

		ctx.True(LF_PrisonTransfer.Sign(OFFICER_UID, true, VAN_UID), "the officer signs for the van prisoner");
		ctx.True(LF_PrisonTransfer.Sign(OFFICER_UID, true, SIGNED_UID), "the officer signs for the second prisoner");
		ctx.Equal(LF_EPrisonTransferState.IN_VEHICLE, LF_PrisonTransfer.Step(VAN_UID, 5, true, true, false), "the van prisoner is on the road");
		ctx.Equal(LF_EPrisonTransferState.SIGNED, LF_PrisonTransfer.Step(SIGNED_UID, 5, true, false, false), "the second prisoner is not seated yet");
		ctx.Equal(1, LF_PrisonTransfer.ExportDriving().Count(), "only the run on the road is saved");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_PrisonTransferSavePayload.NAME), "the save carries the transfer section");

		// The restart: the runs and the custody tiers are gone with the session (the load restores
		// every other prisoner's custody row from the same save).
		LF_PrisonTransfer.ResetStatics();
		LF_Custody.ApplyAll(null);
		// RedProof(): the load is skipped, so the van prisoner never reaches the prison term (`--red`).
		if (!RedProof())
			Load(persistence, saved, ctx);

		CheckAfterRestart(ctx, before, cell, "after the restart");
		float term = LF_Jail.GetRemaining(VAN_UID);

		Load(persistence, saved, ctx);
		CheckAfterRestart(ctx, before, cell, "after a second load");
		ctx.True(LF_Jail.GetRemaining(VAN_UID) == term, string.Format("a second load credits nothing twice (%1, was %2)", LF_Jail.GetRemaining(VAN_UID), term));

		// A save from before the section: a live run is not resumed.
		ctx.True(LF_PrisonTransfer.Sign(OFFICER_UID, true, SIGNED_UID), "the officer signs again in the live session");
		LF_SaveSections.Get(LF_PrisonTransferSavePayload.NAME).OnAbsent();
		ctx.False(LF_PrisonTransfer.IsRunning(SIGNED_UID), "with no section no run is resumed");
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(SIGNED_UID), "with no section the prisoner awaits a transfer in the cell");

		// Serve both sentences out so no test prisoner reaches the shutdown save.
		LF_PrisonTransfer.Abandon(SIGNED_UID, "test teardown");
		LF_Jail.Advance(VAN_UID, SENTENCE_SECONDS * 2);
		LF_Jail.Advance(SIGNED_UID, SENTENCE_SECONDS * 2);
		ctx.False(LF_Jail.IsServing(VAN_UID) || LF_Jail.IsServing(SIGNED_UID), "the test prisoners are released");
		LF_Custody.Drop(VAN_UID);
		LF_Custody.Drop(SIGNED_UID);
		LF_PrisonZone.RemoveZone(ZONE_ID);
		LF_Jail.SetCellOrigin(oldCell);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Load(notnull LF_PersistenceComponent persistence, string saved, LF_TestContext ctx)
	{
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		ctx.True(LF_PersistenceComponentSerializer.DeserializeStore(persistence, loadContext), "the store loads");
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckAfterRestart(LF_TestContext ctx, float before, vector cell, string when)
	{
		ctx.True(LF_Jail.IsInCustody(VAN_UID), "the van prisoner is still in custody " + when);
		ctx.False(LF_PrisonBreak.IsEscaped(VAN_UID), "the van prisoner is not an escapee " + when);
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(VAN_UID), "the van prisoner is at the Correctional Center " + when);
		float remaining = LF_Jail.GetRemaining(VAN_UID);
		ctx.True(remaining > 0 && remaining <= LF_CustodyRules.PRISON_CAP_SECONDS && remaining <= before, string.Format("the clock is the prison term %1 (remaining %2, was %3)", when, remaining, before));
		ctx.False(LF_PrisonTransfer.IsRunning(VAN_UID), "the completed run is over " + when);
		ctx.True(LF_PrisonZone.Contains(LF_Jail.SpawnTarget(VAN_UID)), "the van prisoner spawns inside the prison place " + when);

		ctx.True(LF_Jail.IsInCustody(SIGNED_UID), "the signed prisoner is still in custody " + when);
		ctx.False(LF_PrisonTransfer.IsRunning(SIGNED_UID), "the signed run ended with the restart " + when);
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(SIGNED_UID), "the signed prisoner awaits a transfer again " + when);
		ctx.True(LF_Custody.AwaitsTransfer(SIGNED_UID), "an officer may sign for them again " + when);
		ctx.True(vector.Distance(LF_Jail.SpawnTarget(SIGNED_UID), cell) < 0.01, "the signed prisoner spawns in the station cell " + when);
	}
}
