// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_TurfPoleHold,LF_Test_TurfSaveSection`: RED PROOF OK with the section load skipped (first: "gang A holds pole A after the load (expected 'turfsave-test-a', got '')"). Green with `--only`: PASS sites/turf-save-section (35 assertions). Restart red-proof 2026-12-01: `wt e2e` failed pass 2 `the e2e crew holds its pole after the restart` while later persistence tests' legacy loads and register swaps dropped the holder; green once the holders ride LF_TestLegacySnapshot (below).
//! sites/turf-save-section (#5678): the holder of every turf pole rides the real save path in the "turf_poles"
//! section. Two gangs' poles come back with their holders and hold seconds; loading twice gives the same holders;
//! a row with an empty id or holder, a pole claimed twice and an unknown gang are dropped; a save without the
//! section loads every pole unheld. Across a restart (`tools\cli wt e2e`): the save boot's crew holds a pole, the
//! reload boot finds the same holder.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_TurfSaveSection : LF_Test
{
	protected static const string ORG_A = "turfsave-test-a";
	protected static const string ORG_B = "turfsave-test-b";
	protected static const string POLE_A = "turfsave-pole-a";
	protected static const string POLE_B = "turfsave-pole-b";
	protected static const string E2E_POLE = "turfsave-e2e-pole";
	protected static const string E2E_ORG_NAME = "E2E Turf Crew";
	protected static const string E2E_FOUNDER = "e2e-turf-founder";

	override string GetName()
	{
		return "sites/turf-save-section";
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
		if (LF_E2E.RequiresSection(LF_TurfSavePayload.NAME))
		{
			LF_Organization e2eOrg = LF_OrganizationManager.GetByCharacter(E2E_FOUNDER);
			ctx.NotNull(e2eOrg, "the e2e turf crew is back after the restart");
			if (e2eOrg)
				ctx.EqualStr(e2eOrg.GetId(), LF_TurfPoles.HolderOf(E2E_POLE), "the e2e crew holds its pole after the restart");
		}

		return;
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_TurfSavePayload.NAME), "turf_poles is a registered save section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_TurfSavePayload.NAME), "turf_poles is not a legacy positional payload");

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();

		CheckRoundTrip(ctx, persistence);
		CheckBadRows(ctx);
		CheckOldSave(ctx, persistence);

		LF_OrganizationManager.Reset();
		kept.Restore();

#ifdef LF_E2E_HOST_STOP
		// The save boot: this test's own crew holds a pole in the shutdown save.
		LF_Organization org = LF_OrganizationManager.Create(E2E_FOUNDER, E2E_ORG_NAME);
		ctx.NotNull(org, "the e2e turf crew is founded before the save");
		if (org)
		{
			Raise(E2E_POLE, org.GetId());
			ctx.EqualStr(org.GetId(), LF_TurfPoles.HolderOf(E2E_POLE), "the e2e crew holds its pole before the save");
		}
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! A crew of the organisation stands at the pole for the full raise.
	protected static void Raise(string poleId, string orgId)
	{
		int crew = LF_Utils.MaxInt(LF_TurfPoles.Rules().m_iMinMembersPresent, 1);
		array<ref LF_SiteSighting> rows = {};
		for (int i = 0; i < crew; i++)
			rows.Insert(LF_SiteSighting.Create(string.Format("%1-member-%2", orgId, i), orgId, "0 0 0", 1));

		LF_TurfPoles.SweepPole(poleId, rows, LF_TurfPoles.RAISE_SECONDS);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_OrganizationRecord Record(string id, string name, string founder)
	{
		LF_OrganizationRecord record = LF_OrganizationRecord.Create(id, name, 0, false, false, false);
		record.m_aRanks.Insert(LF_OrganizationRankRecord.Create(LF_OrganizationConfig.RANK_FOUNDER, "Founder", true, true, true, true));
		record.m_aRanks.Insert(LF_OrganizationRankRecord.Create(LF_OrganizationConfig.RANK_MEMBER, "Member", false, false, false, false));
		record.m_aMembers.Insert(LF_OrganizationMemberRecord.Create(founder, LF_OrganizationConfig.RANK_FOUNDER));
		return record;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts gangs A and B on the register with no pole held.
	protected static void Register()
	{
		array<ref LF_OrganizationRecord> records = {};
		records.Insert(Record(ORG_A, "Turf Test A", "turfsave-founder-a"));
		records.Insert(Record(ORG_B, "Turf Test B", "turfsave-founder-b"));
		LF_OrganizationManager.Reset();
		LF_OrganizationManager.ApplyAll(records);
		LF_TurfPoles.ClearState();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRoundTrip(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		Register();
		Raise(POLE_A, ORG_A);
		Raise(POLE_B, ORG_B);
		array<ref LF_SiteSighting> holders = {};
		holders.Insert(LF_SiteSighting.Create("turfsave-hold-1", ORG_A, "0 0 0", 1));
		holders.Insert(LF_SiteSighting.Create("turfsave-hold-2", ORG_A, "0 0 0", 1));
		LF_TurfPoles.SweepPole(POLE_A, holders, 120);
		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE_A), "gang A raised pole A");
		ctx.EqualStr(ORG_B, LF_TurfPoles.HolderOf(POLE_B), "gang B raised pole B");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_TurfSavePayload.NAME), "the save carries the turf_poles section");

		// A restart: the poles are gone from memory.
		LF_TurfPoles.ClearState();
		ctx.True(LF_TurfPoles.HolderOf(POLE_A).IsEmpty(), "a fresh boot holds no pole before the load");
		// RedProof(): the load is skipped, so the read-back assertions fail (`--red`).
		if (!RedProof())
			ReadSection(saved, ctx);

		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE_A), "gang A holds pole A after the load");
		ctx.EqualStr(ORG_B, LF_TurfPoles.HolderOf(POLE_B), "gang B holds pole B after the load");
		LF_SiteHoldState state = LF_TurfPoles.StateOf(POLE_A);
		ctx.NotNull(state, "pole A has a state after the load");
		if (state)
			ctx.Equal(120, state.HoldSeconds(), "pole A keeps its hold seconds through the load");

		// The restored holder holds on the scoring: alone it gains, a rival contests it.
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE_A, holders, 5), "the restored holder keeps holding");

		// Loading twice replaces, never accumulates.
		ReadSection(saved, ctx);
		ReadSection(saved, ctx);
		ctx.Equal(2, LF_TurfSavePayload.ExportRows().Count(), "two loads hold two poles");
		ctx.EqualStr(ORG_B, LF_TurfPoles.HolderOf(POLE_B), "gang B holds pole B after a second load");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBadRows(LF_TestContext ctx)
	{
		Register();
		array<ref LF_TurfPoleRow> rows = {};
		rows.Insert(LF_TurfPoleRow.Create("", ORG_A, 10));
		rows.Insert(LF_TurfPoleRow.Create(POLE_B, "", 10));
		rows.Insert(LF_TurfPoleRow.Create("turfsave-pole-c", "turfsave-no-such-org", 10));
		rows.Insert(LF_TurfPoleRow.Create(POLE_A, ORG_A, -5));
		rows.Insert(LF_TurfPoleRow.Create(POLE_A, ORG_B, 10));
		ctx.Equal(1, LF_TurfSavePayload.ApplyAll(rows, true), "only the one good row loads");
		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE_A), "the first claim on pole A wins");
		ctx.True(LF_TurfPoles.HolderOf(POLE_B).IsEmpty(), "a row with no holder holds nothing");
		ctx.True(LF_TurfPoles.HolderOf("turfsave-pole-c").IsEmpty(), "an unknown gang's row holds nothing");
		LF_SiteHoldState state = LF_TurfPoles.StateOf(POLE_A);
		if (state)
			ctx.Equal(0, state.HoldSeconds(), "a negative hold time loads as zero");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOldSave(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		Register();
		Raise(POLE_A, ORG_A);
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_TurfSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		string oldSave = oldContext.SaveToString();
		ctx.False(oldSave.Contains(LF_SaveSections.OBJECT_PREFIX + LF_TurfSavePayload.NAME), "the older save has no turf_poles section");

		// Re-applied to the live session, the old save keeps the live holder (a later test's legacy load
		// once unheld the e2e crew's restored pole before the restart check).
		JsonLoadContext liveLoad = new JsonLoadContext(false);
		ctx.True(liveLoad.LoadFromString(oldSave), "the old save parses");
		LF_PersistenceComponentSerializer.DeserializeStore(persistence, liveLoad);
		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE_A), "a pre-section save re-applied live keeps the live holder");

		// A restart: the boot holds nothing and the old save adds nothing.
		LF_TurfPoles.ClearState();
		JsonLoadContext oldLoad = new JsonLoadContext(false);
		ctx.True(oldLoad.LoadFromString(oldSave), "the old save parses after the restart");
		LF_PersistenceComponentSerializer.DeserializeStore(persistence, oldLoad);
		ctx.True(LF_TurfPoles.HolderOf(POLE_A).IsEmpty(), "a pre-section save loads every pole unheld");
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the turf_poles section of a whole-store JSON save, as LF_SaveSections.ReadAll does.
	protected static void ReadSection(string saved, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_TurfSavePayload.NAME);
		if (!section)
			return;

		JsonLoadContext context = new JsonLoadContext(false);
		ctx.True(context.LoadFromString(saved), "the save parses");
		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_TurfSavePayload.NAME), "the turf_poles section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the turf_poles section reads");
		context.EndObject();
	}
}

//------------------------------------------------------------------------------------------------
//! The turf pole holders ride the legacy snapshot: a persistence test that loads a pre-section save
//! (OnAbsent unholds every pole) or swaps in its own organisation register before a whole-store load
//! (the section drops a holder that is not on it) must give the e2e crew's pole back, in pass 1
//! before the shutdown save and in pass 2 before this test's restart check.
modded class LF_TestLegacySnapshot
{
	protected ref array<ref LF_TurfPoleRow> m_aTurfPoles;
	protected ref array<ref LF_TurfRaiseRow> m_aTurfRaises;
	protected ref array<ref LF_StreetTaxDayRow> m_aStreetTaxDays;

	//------------------------------------------------------------------------------------------------
	override static LF_TestLegacySnapshot Take()
	{
		LF_TestLegacySnapshot snapshot = super.Take();
		if (snapshot)
		{
			snapshot.m_aTurfPoles = LF_TurfSavePayload.ExportRows();
			snapshot.m_aTurfRaises = LF_TurfSavePayload.ExportRaises();
			snapshot.m_aStreetTaxDays = LF_TurfSavePayload.ExportTaxDays();
		}

		return snapshot;
	}

	//------------------------------------------------------------------------------------------------
	override void Restore()
	{
		super.Restore();
		// After the organizations: the holders are the ones the session had, so no register check.
		if (m_aTurfPoles)
			LF_TurfSavePayload.ApplyAll(m_aTurfPoles, false);

		// After the holders, which clear every raise (sites/turf-restart-progress keeps its e2e raise and tally).
		if (m_aTurfRaises)
			LF_TurfSavePayload.ApplyRaises(m_aTurfRaises, false);
		if (m_aStreetTaxDays)
			LF_TurfSavePayload.ApplyTaxDays(m_aStreetTaxDays);
	}
}
