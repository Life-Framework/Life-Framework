// red-proof: observed 2026-11-29 `tools/cli test --no-build --red LF_Test_HideoutLeaseBoardRent,LF_Test_HideoutLeaseBoardRentSave`: RED-OK hideouts/lease-board-rent-save (17 assertions), the load skipped fails "the rent row is back after the load". Green with `--only`.
//! The "hideout_rent" save section (#5293): paid-until time and unpaid days are written and read back by
//! hideout id, loading twice ends in the same state, a row with no hideout or organization is skipped, and
//! the section can be left out of a save. Restart: the e2e rent row survives `wt e2e`.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HideoutLeaseBoardRentSave : LF_Test
{
	static const string SITE = "rent-save-site";
	static const string ORG = "rent-save-org";
	static const string E2E_SITE = "e2e-rent-site";
	static const int PAID_UNTIL = 1800086400;

	override string GetName()
	{
		return "hideouts/lease-board-rent-save";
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

#ifdef LF_E2E_LOAD_BOOT
		if (LF_E2E.RequiresSection(LF_HideoutRentSavePayload.NAME))
		{
			LF_HideoutRentState kept = LF_HideoutRent.Find(E2E_SITE);
			ctx.NotNull(kept, "the e2e rent row survives the restart");
			if (kept)
			{
				ctx.Equal(PAID_UNTIL, kept.m_iPaidUntil, "its paid-until time survives the restart");
				ctx.Equal(1, kept.m_iUnpaidDays, "its unpaid days survive the restart");
			}
		}

		return;
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_HideoutRentSavePayload.NAME), "hideout_rent is a registered save section");

		array<ref LF_HideoutRentRow> seed = {};
		seed.Insert(LF_HideoutRentRow.Create(SITE, ORG, PAID_UNTIL, 1));
		LF_HideoutRent.ApplyAll(seed);

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_HideoutRentSavePayload.NAME), "the save carries the hideout_rent section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_HideoutRentSavePayload.NAME), "hideout_rent is not a legacy positional payload");

		// Restart: the session holds no rent.
		LF_HideoutRent.ApplyAll(null);
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		// RedProof(): the load is skipped, so every read-back assertion fails (`--red`).
		if (!RedProof())
			ReadSection(loadContext, ctx);

		CheckRow(ctx, "after the load");

		JsonLoadContext again = new JsonLoadContext(false);
		again.LoadFromString(saved);
		ReadSection(again, ctx);
		CheckRow(ctx, "after a second load");

		array<ref LF_HideoutRentRow> rows = {};
		rows.Insert(LF_HideoutRentRow.Create("", ORG, PAID_UNTIL, 0));
		rows.Insert(LF_HideoutRentRow.Create(SITE, "", PAID_UNTIL, 0));
		ctx.Equal(0, LF_HideoutRent.ApplyAll(rows), "rows with no hideout or no organization are skipped");

		// A save from before the section: the section is left out.
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_HideoutRentSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		ctx.False(oldContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_HideoutRentSavePayload.NAME), "the older save has no hideout_rent section");

		// Every non-reload run (the e2e save boot among them) leaves the e2e row in the store.
		array<ref LF_HideoutRentRow> e2e = {};
		e2e.Insert(LF_HideoutRentRow.Create(E2E_SITE, ORG, PAID_UNTIL, 1));
		LF_HideoutRent.ApplyAll(e2e);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckRow(LF_TestContext ctx, string when)
	{
		LF_HideoutRentState state = LF_HideoutRent.Find(SITE);
		ctx.NotNull(state, "the rent row is back " + when);
		if (!state)
			return;

		ctx.EqualStr(ORG, state.m_sOrgId, "the paying organization is back " + when);
		ctx.Equal(PAID_UNTIL, state.m_iPaidUntil, "the paid-until time is back " + when);
		ctx.Equal(1, state.m_iUnpaidDays, "the unpaid days are back " + when);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_HideoutRentSavePayload.NAME);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_HideoutRentSavePayload.NAME), "the hideout_rent section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the hideout_rent section reads");
		context.EndObject();
	}
}
