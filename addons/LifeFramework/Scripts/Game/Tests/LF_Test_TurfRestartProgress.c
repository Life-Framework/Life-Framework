// red-proof: observed 2026-12-02 `tools/cli test --no-build --red LF_Test_TurfRestartProgress`: RED PROOF OK with the section load skipped (first: "the day's cap does not reopen (expected 600, got 1500)"). Green with `--only` beside LF_Test_TurfSaveSection, LF_Test_StreetTaxCap and LF_Test_TurfPoleHold (5 passed).
//! sites/turf-restart-progress: a raise in the middle and the day's street-tax tally ride the "turf_poles" save
//! section (version 2), keyed by pole id and the real UTC day. A rival's half-done raise comes back with its raiser
//! and seconds and finishes after the rest of the 30 minutes; the day's tally keeps the $1,500 cap closed and sends
//! no second radio tax line; a second load gives the same state; a version 1 read restores holders only; bad
//! raise and tally rows are dropped; a pre-section save re-applied live keeps the live raise and tally. Across a
//! restart (`tools\cli wt e2e`): the save boot's rival raise and the pole's tally come back in the reload boot.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_TurfRestartProgress : LF_Test
{
	protected static const string ORG_HOLDER = "turfprog-test-holder";
	protected static const string ORG_RIVAL = "turfprog-test-rival";
	protected static const string POLE = "turfprog-pole";
	protected static const string OTHER_POLE = "turfprog-pole-other";
	protected static const int DAY_UNIX = 1800000480;
	protected static const int HALF_RAISE = 900;
	protected static const int TAX = 900;
	protected static const string E2E_POLE = "turfprog-e2e-pole";
	protected static const string E2E_HOLDER = "e2e-turfprog-holder";
	protected static const string E2E_RIVAL = "e2e-turfprog-rival";
	protected static const int E2E_RAISE = 600;
	protected static const int E2E_TAX = 700;

	override string GetName()
	{
		return "sites/turf-restart-progress";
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

		int day = LF_StreetTax.RealDay(DAY_UNIX);

#ifdef LF_E2E_LOAD_BOOT
		if (LF_E2E.RequiresSection(LF_TurfSavePayload.NAME))
		{
			LF_Organization holder = LF_OrganizationManager.GetByCharacter(E2E_HOLDER);
			LF_Organization rival = LF_OrganizationManager.GetByCharacter(E2E_RIVAL);
			ctx.NotNull(holder, "the e2e holder crew is back after the restart");
			ctx.NotNull(rival, "the e2e rival crew is back after the restart");
			if (holder && rival)
			{
				ctx.EqualStr(holder.GetId(), LF_TurfPoles.HolderOf(E2E_POLE), "the e2e crew still holds its pole after the restart");
				LF_SiteHoldState state = LF_TurfPoles.StateOf(E2E_POLE);
				ctx.NotNull(state, "the e2e pole has a state after the restart");
				if (state)
					ctx.EqualStr(rival.GetId(), state.m_sCapturerOrgId, "the rival's raise is back after the restart");

				ctx.Equal(E2E_RAISE, RaiseSeconds(E2E_POLE), "the rival's raise seconds survive the restart");
				ctx.Equal(E2E_TAX, LF_StreetTax.PaidOn(E2E_POLE, day), "the pole's day tally survives the restart");
			}
		}

		return;
#endif

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();

		CheckRoundTrip(ctx, persistence, day);
		CheckVersionOne(ctx, persistence, day);
		CheckBadRows(ctx, day);
		CheckOldSave(ctx, persistence, day);

		LF_OrganizationManager.Reset();
		kept.Restore();

#ifdef LF_E2E_HOST_STOP
		// The save boot: a rival half-way through raising this test's crew's pole, and a day's tally, in the shutdown save.
		LF_Organization e2eHolder = LF_OrganizationManager.Create(E2E_HOLDER, "E2E Turf Holders");
		LF_Organization e2eRival = LF_OrganizationManager.Create(E2E_RIVAL, "E2E Turf Rivals");
		ctx.NotNull(e2eHolder, "the e2e holder crew is founded before the save");
		ctx.NotNull(e2eRival, "the e2e rival crew is founded before the save");
		if (e2eHolder && e2eRival)
		{
			Sweep(E2E_POLE, e2eHolder.GetId(), LF_TurfPoles.RAISE_SECONDS);
			Sweep(E2E_POLE, e2eRival.GetId(), E2E_RAISE);
			LF_StreetTax.Book(E2E_POLE, E2E_TAX, day);
			ctx.Equal(E2E_RAISE, RaiseSeconds(E2E_POLE), "the rival is half-way through its raise before the save");
			ctx.Equal(E2E_TAX, LF_StreetTax.PaidOn(E2E_POLE, day), "the pole has a day tally before the save");
		}
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! One member of the organisation alone at the pole for these seconds.
	protected static LF_ESiteHoldOutcome Sweep(string poleId, string orgId, float seconds)
	{
		array<ref LF_SiteSighting> rows = {};
		rows.Insert(LF_SiteSighting.Create(orgId + "-member", orgId, "0 0 0", 1));
		return LF_TurfPoles.SweepPole(poleId, rows, seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! The pole's raise progress in whole seconds.
	protected static int RaiseSeconds(string poleId)
	{
		int seconds = Math.Floor(LF_TurfPoles.RaiseProgressOf(poleId));
		return seconds;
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
	//! The holder holds POLE, the rival is half-way through raising it and the pole took TAX today.
	protected static void Setup(int day)
	{
		array<ref LF_OrganizationRecord> records = {};
		records.Insert(Record(ORG_HOLDER, "Turf Progress Holders", "turfprog-founder-h"));
		records.Insert(Record(ORG_RIVAL, "Turf Progress Rivals", "turfprog-founder-r"));
		LF_OrganizationManager.Reset();
		LF_OrganizationManager.ApplyAll(records);
		LF_TurfPoles.ClearState();
		LF_StreetTax.ResetStatics();
		Sweep(POLE, ORG_HOLDER, LF_TurfPoles.RAISE_SECONDS);
		Sweep(POLE, ORG_RIVAL, HALF_RAISE);
		LF_StreetTax.Book(POLE, TAX, day);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Save(LF_PersistenceComponent persistence, LF_TestContext ctx)
	{
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		return saveContext.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	//! A restart: the poles and the tallies are gone from memory.
	protected static void Forget()
	{
		LF_TurfPoles.ClearState();
		LF_StreetTax.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRoundTrip(LF_TestContext ctx, LF_PersistenceComponent persistence, int day)
	{
		Setup(day);
		ctx.EqualStr(ORG_HOLDER, LF_TurfPoles.HolderOf(POLE), "the holder holds the pole");
		ctx.Equal(HALF_RAISE, RaiseSeconds(POLE), "the rival is half-way through its raise");
		ctx.Equal(TAX, LF_StreetTax.PaidOn(POLE, day), "the pole took its tax today");

		string saved = Save(persistence, ctx);
		Forget();
		ctx.Equal(0, LF_StreetTax.PaidOn(POLE, day), "a fresh boot has no tally before the load");
		// RedProof(): the load is skipped, so the raise and tally read-back assertions fail (`--red`).
		if (!RedProof())
			ReadSection(saved, 0, ctx);

		ctx.EqualStr(ORG_HOLDER, LF_TurfPoles.HolderOf(POLE), "the holder holds the pole after the load");
		LF_SiteHoldState state = LF_TurfPoles.StateOf(POLE);
		ctx.NotNull(state, "the pole has a state after the load");
		if (state)
			ctx.EqualStr(ORG_RIVAL, state.m_sCapturerOrgId, "the rival's raise is back after the load");

		ctx.Equal(HALF_RAISE, RaiseSeconds(POLE), "the raise keeps its seconds through the load");
		ctx.Equal(TAX, LF_StreetTax.PaidOn(POLE, day), "the day's tally survives the load");
		ctx.Equal(LF_StreetTax.DAILY_CAP - TAX, LF_StreetTax.RoomOn(POLE, day), "the day's cap does not reopen");
		ctx.Equal(LF_StreetTax.DAILY_CAP - TAX, LF_StreetTax.Owed(POLE, 50000, day), "a big sale owes only the day's room after the load");
		ctx.Equal(LF_StreetTax.DAILY_CAP, LF_StreetTax.Owed(POLE, 50000, day + 1), "the next real day reopens the cap");

		// Loading twice replaces, never accumulates.
		ReadSection(saved, 0, ctx);
		ReadSection(saved, 0, ctx);
		ctx.Equal(HALF_RAISE, RaiseSeconds(POLE), "a second load gives the same raise");
		ctx.Equal(TAX, LF_StreetTax.PaidOn(POLE, day), "a second load gives the same tally");
		ctx.Equal(1, LF_TurfSavePayload.ExportRaises().Count(), "two loads hold one raise");
		ctx.Equal(1, LF_TurfSavePayload.ExportTaxDays().Count(), "two loads hold one tally");

		// The restored tally already had its radio line today: the next tax sends none.
		int radio = LF_GangRadioTurf.SentTo(ORG_HOLDER, LF_GangRadioTurf.KIND_TAX);
		ctx.Equal(100, LF_StreetTax.Book(POLE, 100, day), "the restored pole books more tax today");
		ctx.Equal(radio, LF_GangRadioTurf.SentTo(ORG_HOLDER, LF_GangRadioTurf.KIND_TAX), "no second radio tax line after the load");

		// The rival finishes the rest of the 30 minutes, not a fresh 30.
		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, Sweep(POLE, ORG_RIVAL, LF_TurfPoles.RAISE_SECONDS - HALF_RAISE), "the restored raise finishes with the time left");
		ctx.EqualStr(ORG_RIVAL, LF_TurfPoles.HolderOf(POLE), "the rival holds the pole");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckVersionOne(LF_TestContext ctx, LF_PersistenceComponent persistence, int day)
	{
		Setup(day);
		string saved = Save(persistence, ctx);
		Forget();
		array<string> livePoles = {OTHER_POLE};
		array<int> liveDays = {day};
		array<int> livePaid = {TAX};
		LF_StreetTax.RestoreTallies(livePoles, liveDays, livePaid);
		ReadSection(saved, 1, ctx);
		ctx.EqualStr(ORG_HOLDER, LF_TurfPoles.HolderOf(POLE), "a version 1 read restores the holder");
		ctx.Equal(0, RaiseSeconds(POLE), "a version 1 read has no raise");
		ctx.Equal(0, LF_StreetTax.PaidOn(POLE, day), "a version 1 read restores no tally");
		ctx.Equal(TAX, LF_StreetTax.PaidOn(OTHER_POLE, day), "a version 1 read leaves the live tallies alone");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBadRows(LF_TestContext ctx, int day)
	{
		Setup(day);
		array<ref LF_TurfPoleRow> holders = {};
		holders.Insert(LF_TurfPoleRow.Create(POLE, ORG_HOLDER, 10));
		LF_TurfSavePayload.ApplyAll(holders, true);

		array<ref LF_TurfRaiseRow> raises = {};
		raises.Insert(LF_TurfRaiseRow.Create("", ORG_RIVAL, 100));
		raises.Insert(LF_TurfRaiseRow.Create(OTHER_POLE, "", 100));
		raises.Insert(LF_TurfRaiseRow.Create(OTHER_POLE, ORG_RIVAL, 0));
		raises.Insert(LF_TurfRaiseRow.Create(POLE, ORG_HOLDER, 100));
		raises.Insert(LF_TurfRaiseRow.Create(OTHER_POLE, "turfprog-no-such-org", 100));
		raises.Insert(LF_TurfRaiseRow.Create(POLE, ORG_RIVAL, 99999));
		raises.Insert(LF_TurfRaiseRow.Create(POLE, ORG_RIVAL, 100));
		ctx.Equal(1, LF_TurfSavePayload.ApplyRaises(raises, true), "only the one good raise loads");
		ctx.Equal(LF_TurfPoles.RAISE_SECONDS, RaiseSeconds(POLE), "a raise past 30 minutes loads as 30 minutes");
		ctx.Equal(0, RaiseSeconds(OTHER_POLE), "bad raise rows raise nothing");

		array<ref LF_StreetTaxDayRow> tallies = {};
		tallies.Insert(LF_StreetTaxDayRow.Create("", day, 100));
		tallies.Insert(LF_StreetTaxDayRow.Create(OTHER_POLE, 0, 100));
		tallies.Insert(LF_StreetTaxDayRow.Create(OTHER_POLE, day, 0));
		tallies.Insert(LF_StreetTaxDayRow.Create(POLE, day, 999999));
		tallies.Insert(LF_StreetTaxDayRow.Create(POLE, day, 100));
		ctx.Equal(1, LF_TurfSavePayload.ApplyTaxDays(tallies), "only the one good tally loads");
		ctx.Equal(LF_StreetTax.DAILY_CAP, LF_StreetTax.PaidOn(POLE, day), "a tally past the cap loads as the cap");
		ctx.Equal(0, LF_StreetTax.PaidOn(OTHER_POLE, day), "bad tally rows tally nothing");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOldSave(LF_TestContext ctx, LF_PersistenceComponent persistence, int day)
	{
		Setup(day);
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_TurfSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		JsonLoadContext liveLoad = new JsonLoadContext(false);
		ctx.True(liveLoad.LoadFromString(oldContext.SaveToString()), "the old save parses");
		LF_PersistenceComponentSerializer.DeserializeStore(persistence, liveLoad);
		ctx.Equal(HALF_RAISE, RaiseSeconds(POLE), "a pre-section save re-applied live keeps the live raise");
		ctx.Equal(TAX, LF_StreetTax.PaidOn(POLE, day), "a pre-section save re-applied live keeps the live tally");
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the turf_poles section of a whole-store JSON save, as LF_SaveSections.ReadAll does; a
	//! version above 0 reads it as that older section version.
	protected static void ReadSection(string saved, int asVersion, LF_TestContext ctx)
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
		if (asVersion > 0)
			savedVersion = asVersion;

		ctx.True(section.ReadSection(context, savedVersion), "the turf_poles section reads");
		context.EndObject();
	}
}
