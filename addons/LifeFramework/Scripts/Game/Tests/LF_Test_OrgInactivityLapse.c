// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_OrgInactivityLapse` (the day-7 sweep skipped by RedProof()): RED PROOF OK, `day 7 loses the hideout lease (expected '', got '<org id>')`, `the lapse notice waits for a member`. Hook off: PASS orgs/inactivity-lapse.
//! orgs/inactivity-lapse (#5683, D17): a gang with no member online for 7 real days loses its turf poles
//! and its hideout leases; six quiet days keep everything; a member online restarts the clock; the lapse
//! notice waits for the first member back. The clocks ride the real save path in the "org_inactivity"
//! section: a round trip keeps them, a second load gives the same state, a clock past the limit at load
//! gets one grace day, and a save without the section starts no lapse.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_OrgInactivityLapse : LF_Test
{
	protected static const string FOUNDER_IDLE = "orginact-founder-idle";
	protected static const string FOUNDER_ONLINE = "orginact-founder-online";
	protected static const string POLE_IDLE = "orginact-pole-idle";
	protected static const string POLE_ONLINE = "orginact-pole-online";
	protected static const string SITE_IDLE = "orginact-site-idle";
	protected static const string SITE_ONLINE = "orginact-site-online";
	protected static const int DAY_S = 86400;

	override string GetName()
	{
		return "orgs/inactivity-lapse";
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

		ctx.NotNull(LF_SaveSections.Get(LF_OrgInactivitySavePayload.NAME), "org_inactivity is a registered save section");
		ctx.Equal(7 * DAY_S, LF_OrgInactivity.LAPSE_SECONDS, "the lapse is 7 days of seconds");

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		array<ref LF_TurfPoleRow> keptPoles = LF_TurfSavePayload.ExportRows();
		array<ref LF_OrgInactivityRow> keptClocks = LF_OrgInactivity.ExportRows();

		RunLapse(ctx, persistence);

		if (!LF_Hideout.GetOwner(SITE_IDLE).IsEmpty())
			LF_Hideout.Release(SITE_IDLE);

		if (!LF_Hideout.GetOwner(SITE_ONLINE).IsEmpty())
			LF_Hideout.Release(SITE_ONLINE);

		kept.Restore();
		LF_TurfPoles.ClearState();
		LF_TurfSavePayload.ApplyAll(keptPoles, false);
		LF_OrgInactivity.ApplyAll(keptClocks, 0, false);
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
	protected void RunLapse(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		LF_TurfPoles.ClearState();
		LF_OrgInactivity.ClearState();
		LF_Organization idleOrg = LF_OrganizationManager.Create(FOUNDER_IDLE, "Quiet Week Crew");
		LF_Organization onlineOrg = LF_OrganizationManager.Create(FOUNDER_ONLINE, "Busy Week Crew");
		ctx.NotNull(idleOrg, "the idle gang is founded");
		ctx.NotNull(onlineOrg, "the online gang is founded");
		if (!idleOrg || !onlineOrg)
			return;

		string idleId = idleOrg.GetId();
		string onlineId = onlineOrg.GetId();
		Raise(POLE_IDLE, idleId);
		Raise(POLE_ONLINE, onlineId);
		ctx.EqualStr(idleId, LF_TurfPoles.HolderOf(POLE_IDLE), "the idle gang holds its pole");
		ctx.EqualStr(onlineId, LF_TurfPoles.HolderOf(POLE_ONLINE), "the online gang holds its pole");
		ctx.True(LF_Hideout.Assign(SITE_IDLE, idleId), "the idle gang leases its hideout");
		ctx.True(LF_Hideout.Assign(SITE_ONLINE, onlineId), "the online gang leases its hideout");

		// Unix seconds near 1.8e9 are past float precision: the clock is ints end to end (#2787).
		int now = System.GetUnixTime();
		array<string> nobody = {};
		array<string> online = {FOUNDER_ONLINE};

		// A first sweep gives every gang a clock at now.
		LF_OrgInactivity.Sweep(now, nobody);
		ctx.Equal(now, LF_OrgInactivity.LastSeenOf(idleId), "a gang with no clock starts one at the sweep");

		// Day 6: everything stays.
		ctx.True(LF_OrgInactivity.SetLastSeen(idleId, now - 6 * DAY_S), "the idle gang's clock is set 6 days back");
		ctx.True(LF_OrgInactivity.SetLastSeen(onlineId, now - 30 * DAY_S), "the online gang's clock is set 30 days back");
		ctx.Equal(0, LF_OrgInactivity.Sweep(now, online), "six quiet days lapse nobody");
		ctx.EqualStr(idleId, LF_TurfPoles.HolderOf(POLE_IDLE), "day 6 keeps the pole");
		ctx.EqualStr(idleId, LF_Hideout.GetOwner(SITE_IDLE), "day 6 keeps the lease");
		ctx.Equal(now, LF_OrgInactivity.LastSeenOf(onlineId), "a member online restarts the clock");
		ctx.Equal(now - 6 * DAY_S, LF_OrgInactivity.LastSeenOf(idleId), "a quiet gang's clock is not moved");

		// One second short of 7 days still keeps (ints, not floats rounded to the next 128 s).
		LF_OrgInactivity.SetLastSeen(idleId, now - 7 * DAY_S + 1);
		ctx.Equal(0, LF_OrgInactivity.Sweep(now, online), "one second short of 7 days lapses nobody");
		ctx.EqualStr(idleId, LF_TurfPoles.HolderOf(POLE_IDLE), "a second short of 7 days keeps the pole");

		// Day 7: the idle gang loses its pole and its lease; the online gang keeps everything.
		LF_OrgInactivity.SetLastSeen(idleId, now - 7 * DAY_S);
		int lapsed;
		// RedProof(): the day-7 sweep is skipped, so the lapse assertions fail (`--red`).
		if (!RedProof())
			lapsed = LF_OrgInactivity.Sweep(now, online);

		ctx.Equal(1, lapsed, "day 7 lapses exactly the idle gang");
		ctx.EqualStr("", LF_TurfPoles.HolderOf(POLE_IDLE), "day 7 loses the pole");
		ctx.EqualStr("", LF_Hideout.GetOwner(SITE_IDLE), "day 7 loses the hideout lease");
		ctx.EqualStr(onlineId, LF_TurfPoles.HolderOf(POLE_ONLINE), "the online gang keeps its pole");
		ctx.EqualStr(onlineId, LF_Hideout.GetOwner(SITE_ONLINE), "the online gang keeps its lease");
		ctx.True(LF_OrgInactivity.HasNotice(idleId), "the lapse notice waits for a member");
		ctx.Equal(0, LF_OrgInactivity.Sweep(now + 60, online), "a gang with nothing left does not lapse again");

		// The clock and the waiting notice ride the real save path.
		int stamp = now - 3 * DAY_S;
		LF_OrgInactivity.SetLastSeen(onlineId, stamp);
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_OrgInactivitySavePayload.NAME), "the save carries the org_inactivity section");

		LF_OrgInactivity.ClearState();
		ctx.Equal(0, LF_OrgInactivity.LastSeenOf(onlineId), "a fresh boot has no clock before the load");
		for (int pass = 1; pass <= 2; pass++)
		{
			string tag = string.Format(" (load %1)", pass);
			ReadSection(saved, ctx);
			ctx.Equal(stamp, LF_OrgInactivity.LastSeenOf(onlineId), "the last-seen time is kept" + tag);
			ctx.True(LF_OrgInactivity.HasNotice(idleId), "the waiting notice is kept" + tag);
		}

		// The first member back hears the notice once.
		int told = LF_OrgInactivity.NoticesTold();
		array<string> back = {FOUNDER_IDLE};
		LF_OrgInactivity.Sweep(now, back);
		ctx.Equal(told + 1, LF_OrgInactivity.NoticesTold(), "the first member back is told");
		ctx.False(LF_OrgInactivity.HasNotice(idleId), "the notice is cleared once told");

		// A saved clock past the limit (the server was down): one grace day, not an instant lapse.
		Raise(POLE_ONLINE, onlineId);
		array<ref LF_OrgInactivityRow> late = {};
		late.Insert(LF_OrgInactivityRow.Create(onlineId, now - 20 * DAY_S));
		ctx.Equal(1, LF_OrgInactivity.ApplyAll(late, now, true), "the late clock loads");
		ctx.Equal(0, LF_OrgInactivity.Sweep(now, nobody), "a clock past the limit at load gets a grace day");
		ctx.EqualStr(onlineId, LF_TurfPoles.HolderOf(POLE_ONLINE), "the grace day keeps the pole");
		ctx.Equal(1, LF_OrgInactivity.Sweep(now + DAY_S, nobody), "the grace day runs out");
		ctx.EqualStr("", LF_TurfPoles.HolderOf(POLE_ONLINE), "the pole lapses after the grace");

		// A clock 6.5 days old at load (close to the limit when the server went down) also gets the full day.
		array<ref LF_OrgInactivityRow> close = {};
		close.Insert(LF_OrgInactivityRow.Create(onlineId, now - 6 * DAY_S - DAY_S / 2));
		LF_OrgInactivity.ApplyAll(close, now, true);
		ctx.Equal(now - 6 * DAY_S, LF_OrgInactivity.LastSeenOf(onlineId), "a clock near the limit loads with a full grace day");
		Raise(POLE_ONLINE, onlineId);
		ctx.Equal(0, LF_OrgInactivity.Sweep(now + DAY_S - 1, nobody), "the near-limit gang lapses nobody inside the grace day");
		ctx.EqualStr(onlineId, LF_TurfPoles.HolderOf(POLE_ONLINE), "the near-limit gang keeps its pole through the grace day");

		// Bad rows are dropped.
		array<ref LF_OrgInactivityRow> bad = {};
		bad.Insert(LF_OrgInactivityRow.Create("", now));
		bad.Insert(LF_OrgInactivityRow.Create(idleId, 0));
		bad.Insert(LF_OrgInactivityRow.Create("orginact-no-such-gang", now));
		bad.Insert(LF_OrgInactivityRow.Create(onlineId, now));
		bad.Insert(LF_OrgInactivityRow.Create(onlineId, now - DAY_S));
		ctx.Equal(1, LF_OrgInactivity.ApplyAll(bad, now, true), "only the one good row loads");
		ctx.Equal(now, LF_OrgInactivity.LastSeenOf(onlineId), "the first row of a gang wins");

		// A save from before the section: no clock, so nothing lapses on the first sweep.
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_OrgInactivitySavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		string oldSave = oldContext.SaveToString();
		ctx.False(oldSave.Contains(LF_SaveSections.OBJECT_PREFIX + LF_OrgInactivitySavePayload.NAME), "the older save has no org_inactivity section");
		JsonLoadContext oldLoad = new JsonLoadContext(false);
		ctx.True(oldLoad.LoadFromString(oldSave), "the old save parses");
		LF_PersistenceComponentSerializer.DeserializeStore(persistence, oldLoad);
		ctx.Equal(0, LF_OrgInactivity.LastSeenOf(onlineId), "a pre-section save loads no clock");
		Raise(POLE_ONLINE, onlineId);
		ctx.Equal(0, LF_OrgInactivity.Sweep(now, nobody), "the first sweep after an old save lapses nobody");
		ctx.Equal(now, LF_OrgInactivity.LastSeenOf(onlineId), "the first sweep after an old save starts the clock");
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the org_inactivity section of a whole-store JSON save, as LF_SaveSections.ReadAll does.
	protected static void ReadSection(string saved, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_OrgInactivitySavePayload.NAME);
		if (!section)
			return;

		JsonLoadContext context = new JsonLoadContext(false);
		ctx.True(context.LoadFromString(saved), "the save parses");
		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_OrgInactivitySavePayload.NAME), "the org_inactivity section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the org_inactivity section reads");
		context.EndObject();
	}
}
