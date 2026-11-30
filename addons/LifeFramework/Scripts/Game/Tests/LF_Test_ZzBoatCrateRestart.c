// red-proof: the writer half of the #5581 restart proof; its red is LF_Test_AaBoatCrateRestart failing in the reload boot when the section is not read.
//! persist/boat-crate-restart-write (#5581): the save boot of `wt e2e` leaves a stored snapshot holding a
//! boat crate and a plain crate ("boatcrate" section); LF_Test_AaBoatCrateRestart checks it first thing in
//! the reload boot. The class name sorts it last on purpose: several persistence tests load an older save
//! onto the live snapshot store, which rightly drops the mark; writing after them keeps it in the shutdown save.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ZzBoatCrateRestart : LF_Test
{
	static const string E2E_KEY = "e2e-boat-crate";
	static const string E2E_SLOT = "e2e_boatcrate";

	override string GetName()
	{
		return "persist/boat-crate-restart-write";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		ctx.True(true, "the reload boot writes nothing; LF_Test_AaBoatCrateRestart checked the restart");
		return;
#endif

		LF_StorageSnapshotRecord e2e = LF_StorageSnapshotRecord.Create(E2E_KEY, E2E_SLOT);
		LF_StorageItemRecord plain = LF_StorageItemRecord.Create(LF_Contraband.ITEM, 1, -1, 0, -1);
		e2e.m_aItems.Insert(plain);
		LF_StorageItemRecord boat = LF_StorageItemRecord.Create(LF_Contraband.ITEM, 1, -1, 0, -1);
		boat.m_bBoatCrate = true;
		e2e.m_aItems.Insert(boat);
		LF_StorageSnapshot.Set(e2e);
		ctx.True(LF_BoatCrateSavePayload.ExportRows().Count() > 0, "the e2e snapshot is exported with its boat crate");
	}
}
