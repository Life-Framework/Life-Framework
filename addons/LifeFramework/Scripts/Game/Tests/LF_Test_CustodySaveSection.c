// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_CustodyTier,LF_Test_CustodySaveSection`: RED PROOF OK (hook skips the booking / the section read). Green with --only.
//! The custody section (#5656): each prisoner's tier, transfer wait, prison term and work-off are
//! written in the "custody" save section and read back, loading twice ends in the same state, a bad
//! row is skipped, and a save from before the section carries none (OnAbsent: the cell).
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_CustodySaveSection : LF_Test
{
	static const string PENDING_UID = "test-custody-save-pending";
	static const string PRISON_UID = "test-custody-save-prison";

	override string GetName()
	{
		return "police/custody-save-section";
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

		ctx.NotNull(LF_SaveSections.Get(LF_CustodySavePayload.NAME), "custody is a registered save section");

		array<ref LF_CustodyRow> seed = {};
		seed.Insert(LF_CustodyRow.Create(PENDING_UID, LF_ECustodyTier.TRANSFER_PENDING, 120, 0, 0));
		seed.Insert(LF_CustodyRow.Create(PRISON_UID, LF_ECustodyTier.PRISON, 0, 1800, 300));
		ctx.Equal(2, LF_Custody.ApplyAll(seed), "both rows apply");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_CustodySavePayload.NAME), "the save carries the custody section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_CustodySavePayload.NAME), "custody is not a legacy positional payload");

		// Restart: the session holds no tier.
		LF_Custody.ApplyAll(null);
		ctx.Equal(0, LF_Custody.ExportAll().Count(), "the cleared session holds no custody row");
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		// RedProof(): the load is skipped, so every read-back assertion fails (`--red`).
		if (!RedProof())
			ReadSection(loadContext, ctx);

		CheckRows(ctx, "after the load");

		JsonLoadContext again = new JsonLoadContext(false);
		again.LoadFromString(saved);
		ReadSection(again, ctx);
		ctx.Equal(2, LF_Custody.ExportAll().Count(), "loading twice keeps two rows, not four");
		CheckRows(ctx, "after a second load");

		array<ref LF_CustodyRow> bad = {};
		bad.Insert(LF_CustodyRow.Create("", LF_ECustodyTier.PRISON, 0, 1800, 0));
		bad.Insert(LF_CustodyRow.Create(PENDING_UID, 9, 0, 0, 0));
		ctx.Equal(0, LF_Custody.ApplyAll(bad), "rows with no account or an unknown tier are skipped");

		// A save from before the section: no custody section, so every prisoner reads as the cell.
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_CustodySavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		ctx.False(oldContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_CustodySavePayload.NAME), "the older save has no custody section");
		LF_Custody.ApplyAll(seed);
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(PRISON_UID), "the live session holds a prison row before the old save");
		LF_SaveSections.Get(LF_CustodySavePayload.NAME).OnAbsent();
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(PRISON_UID), "with no section the prisoner is in the cell");

		LF_Custody.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckRows(LF_TestContext ctx, string when)
	{
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(PENDING_UID), "the pending transfer is back " + when);
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(PRISON_UID), "the prison tier is back " + when);
		foreach (LF_CustodyRow row : LF_Custody.ExportAll())
		{
			if (row.m_sPlayerUid == PENDING_UID)
				ctx.True(row.m_fWaited == 120, "the transfer wait is back " + when);

			if (row.m_sPlayerUid == PRISON_UID)
			{
				ctx.Equal(1800, row.m_iPrisonSeconds, "the prison term is back " + when);
				ctx.Equal(300, row.m_iWorkedSeconds, "the work-off is back " + when);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_CustodySavePayload.NAME);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_CustodySavePayload.NAME), "the custody section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the custody section reads");
		context.EndObject();
	}
}
