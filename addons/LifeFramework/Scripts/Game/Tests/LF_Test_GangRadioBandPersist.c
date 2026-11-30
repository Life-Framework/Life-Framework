// red-proof: observed 2026-11-30 `tools/cli test --no-build --red LF_Test_GangRadioBandPersist`: RED-OK with the section load skipped (first: "gang 'gangband-test-b' holds a band after the load", "gang A's channel is held again after the load (expected 'gangband-test-a', got '')"). Green with `--only`: passed=5 failed=0 beside the other gang radio tests. Rekey after the load (interrogate finding): `--only LF_Test_GangRadioBandPersist` failed on the unfixed code with "a member leaving after the load rekeys the restored band", passed once ApplyAll calls LF_GangRadioTune.Watch().
//! comms/gang-radio-band-persist (#5322): a gang's band (frequency and key) rides the real save path in the
//! "gang_radio_bands" section, so a radio saved on the band still hears its gang after a restart. Two gangs come
//! back with their own frequency and key; loading twice gives the same bands; a band drawn after the load never
//! takes a restored channel; a rekey (release and draw again, as a member leaving does) still gives a new band and
//! the next save keeps it; a row for an unknown gang, an empty id or key, a frequency off the gang channels and a
//! second claim on one channel are dropped; a save without the section draws bands on first use as before.
//! Across a restart (`tools\cli wt e2e`): the save boot's crew holds the last gang channel with a fixed key, the
//! reload boot finds the same band.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_GangRadioBandPersist : LF_Test
{
	protected static const string ORG_A = "gangband-test-a";
	protected static const string ORG_B = "gangband-test-b";
	protected static const string MEMBER_A = "gangband-member-a";
	protected static const string E2E_ORG_NAME = "E2E Band Crew";
	protected static const string E2E_FOUNDER = "e2e-gangband-founder";
	protected static const string E2E_KEY = "LF_gang_e2e_band";

	override string GetName()
	{
		return "comms/gang-radio-band-persist";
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
		if (LF_E2E.RequiresSection(LF_GangRadioBandSavePayload.NAME))
		{
			LF_Organization e2eOrg = LF_OrganizationManager.GetByCharacter(E2E_FOUNDER);
			ctx.NotNull(e2eOrg, "the e2e crew is back after the restart");
			if (e2eOrg)
			{
				LF_GangRadioBand e2eBand = LF_GangRadio.Find(e2eOrg.GetId());
				ctx.NotNull(e2eBand, "the e2e crew holds its band after the restart, without a tune");
				if (e2eBand)
				{
					ctx.Equal(LastChannel(), e2eBand.m_iFrequency, "the e2e crew keeps its frequency through the restart");
					ctx.EqualStr(E2E_KEY, e2eBand.m_sKey, "the e2e crew keeps its key through the restart");
				}
			}
		}

		return;
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_GangRadioBandSavePayload.NAME), "gang_radio_bands is a registered save section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_GangRadioBandSavePayload.NAME), "gang_radio_bands is not a legacy positional payload");

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		array<ref LF_GangRadioBandRow> keptBands = LF_GangRadioBandSavePayload.ExportRows();

		CheckRoundTrip(ctx, persistence);
		CheckBadRows(ctx);
		CheckOldSave(ctx, persistence);

		LF_OrganizationManager.Reset();
		kept.Restore();
		LF_GangRadio.ResetStatics();
		LF_GangRadioBandSavePayload.ApplyAll(keptBands, false);

#ifdef LF_E2E_HOST_STOP
		// The save boot: this test's own crew holds the last gang channel with a fixed key in the shutdown save.
		LF_Organization org = LF_OrganizationManager.Create(E2E_FOUNDER, E2E_ORG_NAME);
		ctx.NotNull(org, "the e2e crew is founded before the save");
		if (org)
		{
			LF_GangRadioBands bands = LF_GangRadio.Bands();
			bands.Release(org.GetId(), "e2e seed");
			string holder = bands.HolderOf(LastChannel());
			if (!holder.IsEmpty())
				bands.Release(holder, "e2e seed");

			ctx.True(bands.Restore(org.GetId(), LastChannel(), E2E_KEY), "the e2e crew holds the last gang channel before the save");
		}
#endif
	}

	//------------------------------------------------------------------------------------------------
	protected static int LastChannel()
	{
		array<int> channels = {};
		LF_GangRadio.Bands().Channels(channels);
		if (channels.IsEmpty())
			return 0;

		return channels[channels.Count() - 1];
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
	//! Puts gangs A and B on the register with no band held.
	protected static void Register()
	{
		array<ref LF_OrganizationRecord> records = {};
		records.Insert(Record(ORG_A, "Band Test A", "gangband-founder-a"));
		records.Insert(Record(ORG_B, "Band Test B", "gangband-founder-b"));
		LF_OrganizationManager.Reset();
		LF_OrganizationManager.ApplyAll(records);
		LF_GangRadio.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRoundTrip(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		Register();
		LF_GangRadioBand bandA = LF_GangRadio.BandFor(ORG_A);
		LF_GangRadioBand bandB = LF_GangRadio.BandFor(ORG_B);
		ctx.NotNull(bandA, "gang A draws a band");
		ctx.NotNull(bandB, "gang B draws a band");
		if (!bandA || !bandB)
			return;

		int freqA = bandA.m_iFrequency;
		string keyA = bandA.m_sKey;
		int freqB = bandB.m_iFrequency;
		string keyB = bandB.m_sKey;

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_GangRadioBandSavePayload.NAME), "the save carries the gang_radio_bands section");

		// A restart: the bands are gone from memory.
		LF_GangRadio.ResetStatics();
		ctx.True(!LF_GangRadio.Find(ORG_A), "a fresh boot holds no band before the load");
		// RedProof(): the load is skipped, so the read-back assertions fail (`--red`).
		if (!RedProof())
			ReadSection(saved, ctx);

		CheckBand(ctx, ORG_A, freqA, keyA, "after the load");
		CheckBand(ctx, ORG_B, freqB, keyB, "after the load");
		ctx.EqualStr(ORG_A, LF_GangRadio.Bands().HolderOf(freqA), "gang A's channel is held again after the load");

		// A gang asking for its band after the load keeps the saved one (the tune action's path).
		LF_GangRadioBand asked = LF_GangRadio.BandFor(ORG_A);
		bool askedSame = false;
		if (asked)
			askedSame = asked.m_iFrequency == freqA && asked.m_sKey == keyA;

		ctx.True(askedSame, "the tune action gets the saved band, not a new one");

		// Loading twice replaces, never accumulates.
		LF_GangRadio.Release(ORG_A, "test");
		LF_GangRadio.BandFor(ORG_A);
		ReadSection(saved, ctx);
		ReadSection(saved, ctx);
		CheckBand(ctx, ORG_A, freqA, keyA, "after a second load");
		CheckBand(ctx, ORG_B, freqB, keyB, "after a second load");
		ctx.Equal(LF_GangRadioBandSavePayload.ExportRows().Count(), 2, "two loads hold two bands");

		// After a restart nobody has tuned yet: a member leaving must still rekey the restored band, or the
		// leaver's radio keeps hearing the gang on the saved key (interrogate finding, #5322).
		LF_GangRadioTune.ResetStatics();
		ReadSection(saved, ctx);
		ctx.True(LF_OrganizationManager.JoinDirect(ORG_A, MEMBER_A, LF_OrganizationConfig.RANK_MEMBER), "a member joins gang A");
		ctx.True(LF_OrganizationManager.LeaveDirect(MEMBER_A), "the member leaves gang A before anyone tunes");
		LF_GangRadioBand afterLeave = LF_GangRadio.Find(ORG_A);
		ctx.NotNull(afterLeave, "gang A still holds a band after the member left");
		if (afterLeave)
			ctx.True(afterLeave.m_sKey != keyA, "a member leaving after the load rekeys the restored band");

		ReadSection(saved, ctx);

		// A rekey (a member leaving releases and draws again) still gives a new key, and the next save keeps it.
		LF_GangRadio.Release(ORG_A, "rekey: test");
		LF_GangRadioBand fresh = LF_GangRadio.BandFor(ORG_A);
		ctx.NotNull(fresh, "a rekey after the load draws a band");
		if (fresh)
		{
			ctx.True(fresh.m_sKey != keyA, "a rekey after the load draws a new key");
			ctx.True(fresh.m_iFrequency != freqB, "the rekeyed band never takes gang B's restored channel");
			bool savedFresh = false;
			array<ref LF_GangRadioBandRow> exported = LF_GangRadioBandSavePayload.ExportRows();
			foreach (LF_GangRadioBandRow row : exported)
			{
				if (row.m_sOrgId == ORG_A && row.m_sKey == fresh.m_sKey && row.m_iFrequency == fresh.m_iFrequency)
					savedFresh = true;
			}

			ctx.True(savedFresh, "the next save holds the rekeyed band");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBadRows(LF_TestContext ctx)
	{
		Register();
		array<int> channels = {};
		LF_GangRadio.Bands().Channels(channels);
		int good = channels[0];

		array<ref LF_GangRadioBandRow> rows = {};
		rows.Insert(LF_GangRadioBandRow.Create("", channels[1], "k1"));
		rows.Insert(LF_GangRadioBandRow.Create("gangband-no-such-org", channels[2], "k2"));
		rows.Insert(LF_GangRadioBandRow.Create(ORG_A, good, "kA"));
		rows.Insert(LF_GangRadioBandRow.Create(ORG_B, good, "kB"));
		rows.Insert(LF_GangRadioBandRow.Create(ORG_B, 38000, "kB"));
		rows.Insert(LF_GangRadioBandRow.Create(ORG_B, channels[3], ""));
		ctx.Equal(1, LF_GangRadioBandSavePayload.ApplyAll(rows, true), "only the one good row loads");
		CheckBand(ctx, ORG_A, good, "kA", "from the good row");
		ctx.True(!LF_GangRadio.Find(ORG_B), "gang B's bad rows give it no band");
		ctx.True(LF_GangRadio.Bands().HolderOf(channels[2]).IsEmpty(), "an unknown gang's row holds no channel");

		// With the register unchecked (a test seeding rows) an unknown id is kept.
		rows.Clear();
		rows.Insert(LF_GangRadioBandRow.Create("gangband-no-such-org", channels[2], "k2"));
		ctx.Equal(1, LF_GangRadioBandSavePayload.ApplyAll(rows, false), "an unchecked row loads");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOldSave(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		Register();
		LF_GangRadio.BandFor(ORG_A);
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_GangRadioBandSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		string oldSave = oldContext.SaveToString();
		ctx.False(oldSave.Contains(LF_SaveSections.OBJECT_PREFIX + LF_GangRadioBandSavePayload.NAME), "the older save has no gang_radio_bands section");

		LF_GangRadio.ResetStatics();
		JsonLoadContext oldLoad = new JsonLoadContext(false);
		ctx.True(oldLoad.LoadFromString(oldSave), "the old save parses");
		LF_PersistenceComponentSerializer.DeserializeStore(persistence, oldLoad);
		ctx.True(!LF_GangRadio.Find(ORG_A), "a pre-section save restores no band");
		ctx.NotNull(LF_GangRadio.BandFor(ORG_A), "a gang draws a band on first use after a pre-section save");
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckBand(LF_TestContext ctx, string orgId, int frequency, string key, string when)
	{
		LF_GangRadioBand band = LF_GangRadio.Find(orgId);
		ctx.NotNull(band, string.Format("gang '%1' holds a band %2", orgId, when));
		if (!band)
			return;

		ctx.Equal(frequency, band.m_iFrequency, string.Format("gang '%1' keeps frequency %2 %3", orgId, frequency, when));
		ctx.EqualStr(key, band.m_sKey, string.Format("gang '%1' keeps its key %2", orgId, when));
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the gang_radio_bands section of a whole-store JSON save, as LF_SaveSections.ReadAll does.
	protected static void ReadSection(string saved, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_GangRadioBandSavePayload.NAME);
		if (!section)
			return;

		JsonLoadContext context = new JsonLoadContext(false);
		ctx.True(context.LoadFromString(saved), "the save parses");
		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_GangRadioBandSavePayload.NAME), "the gang_radio_bands section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the gang_radio_bands section reads");
		context.EndObject();
	}
}
