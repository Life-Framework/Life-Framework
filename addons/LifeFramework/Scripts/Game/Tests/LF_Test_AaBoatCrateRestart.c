// red-proof: the reload-boot half of the #5581 restart proof; the same section read skipped is observed red in persist/boat-crate (2026-11-30 `--red`: "restart: exactly one restored crate is a boat crate (expected 1, got 0)"), and this check reads the mark the real restart loaded (`wt e2e`).
//! persist/boat-crate-restart (#5581): after a real save, restart and load (`wt e2e`), the stored snapshot
//! LF_Test_ZzBoatCrateRestart left still names its second crate as a boat crate and its first as plain (the
//! "boatcrate" section). The class name sorts it first on purpose: later persistence tests load older saves
//! onto the live store, so the check must read the boot load before they run.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_AaBoatCrateRestart : LF_Test
{
	override string GetName()
	{
		return "persist/boat-crate-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.NotNull(LF_SaveSections.Get(LF_BoatCrateSavePayload.NAME), "boatcrate is a registered save section");

#ifdef LF_E2E_LOAD_BOOT
		if (!LF_E2E.RequiresSection(LF_BoatCrateSavePayload.NAME))
			return;

		LF_StorageSnapshotRecord stored = LF_StorageSnapshot.Get(LF_Test_ZzBoatCrateRestart.E2E_KEY, LF_Test_ZzBoatCrateRestart.E2E_SLOT);
		ctx.NotNull(stored, "e2e the stored snapshot with the boat crate survives the restart");
		if (stored && stored.m_aItems && stored.m_aItems.Count() == 2)
		{
			ctx.False(stored.m_aItems[0].m_bBoatCrate, "e2e the plain crate stays plain across the restart");
			ctx.True(stored.m_aItems[1].m_bBoatCrate, "e2e the boat crate keeps its mark across the restart");
		}

		LF_StorageSnapshot.Clear(LF_Test_ZzBoatCrateRestart.E2E_KEY, LF_Test_ZzBoatCrateRestart.E2E_SLOT);
#endif
	}
}
