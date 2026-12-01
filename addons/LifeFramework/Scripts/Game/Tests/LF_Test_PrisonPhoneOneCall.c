// red-proof: #5665. Written before the code: the first run failed to compile (no LF_PrisonPhone). RedProof() skips the first call, so "the first call pages the friend" and the refusal of the second fail.
//! #5665 (DT-12): a prisoner at the Correctional Center makes one call per stay to a friend's pager. The first
//! call pages the chosen friend; the second is refused with a reason; a call that found no friend does not spend
//! it; a cell prisoner and a free player cannot use the phone; a new stay (release, then a new sentence) hands
//! the call back; the "prisonphone" save section keeps a spent call across a restart and loads idempotently.
//! Arrests at the placed cell origin, like jail/commissary-tokens.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_PrisonPhoneOneCall : LF_Test
{
	static const string OFFICER_UID = "prisonphone-officer";
	static const string PRISONER_UID = "prisonphone-prisoner";
	static const string FRIEND_UID = "prisonphone-friend";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jail/prison-phone-one-call";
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

		ctx.NotNull(LF_SaveSections.Get(LF_PrisonPhoneSavePayload.NAME), "prisonphone is a registered save section");

		LF_Jail.Configure(600, 1800, 1, 5);
		LF_Jail.SetCellOrigin("48 0 64");
		LF_Custody.ResetStatics();
		LF_PrisonPhone.ResetStatics();
		LF_PrisonPhone.RecordPagesForTests();
		ctx.True(LF_Custody.EnsureSubscribed(), "the custody store listens for bookings");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(OFFICER_UID);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(PRISONER_UID);
		prisoner.SetWantedLevel(3);
		LF_PlayerAccountManager.GetOrCreate(FRIEND_UID);

		// Waiting for the van, the prisoner is still a cell prisoner: the phone is not theirs yet.
		ctx.True(LF_Jail.Arrest(OFFICER_UID, PRISONER_UID, null), "the arrest starts a 30 minute sentence");
		ctx.Equal(LF_EPrisonPhoneCall.NOT_PRISONER, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1), "a cell prisoner cannot use the phone");
		ctx.True(LF_Custody.StartTransfer(PRISONER_UID), "the officer starts the transfer");

		// A free player has no phone either.
		ctx.Equal(LF_EPrisonPhoneCall.NOT_PRISONER, LF_PrisonPhone.Call(FRIEND_UID, "Friend", PRISONER_UID, -1), "a free player cannot use the phone");

		// No friend to call: refused, and the call is not spent.
		ctx.Equal(LF_EPrisonPhoneCall.NO_FRIEND, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", "", 0), "no friend picked: refused");
		ctx.Equal(LF_EPrisonPhoneCall.NO_FRIEND, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, 0), "a friend who is offline: refused");
		ctx.Equal(LF_EPrisonPhoneCall.NO_FRIEND, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", PRISONER_UID, -1), "calling yourself: refused");
		ctx.False(LF_PrisonPhone.HasCalled(PRISONER_UID), "a call that found no friend is not spent");
		ctx.Equal(0, LF_PrisonPhone.PagedForTests().Count(), "no page went out");

		// The first call pages the chosen friend.
		LF_EPrisonPhoneCall first = LF_EPrisonPhoneCall.USED;
		if (!RedProof())
			first = LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1);

		ctx.Equal(LF_EPrisonPhoneCall.OK, first, "the first call goes out");
		ctx.Equal(1, LF_PrisonPhone.PagedForTests().Count(), "one page was written");
		if (LF_PrisonPhone.PagedForTests().Count() == 1)
			ctx.EqualStr(FRIEND_UID, LF_PrisonPhone.PagedForTests()[0], "the page went to the chosen friend");

		// The second is refused with a reason, and pages nobody.
		ctx.Equal(LF_EPrisonPhoneCall.USED, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1), "the second call is refused: one per stay");
		ctx.Equal(1, LF_PrisonPhone.PagedForTests().Count(), "the refused call paged nobody");
		ctx.EqualStr("#LF-PrisonPhone_Used", LF_PrisonPhoneRules.RefusalKey(LF_EPrisonPhoneCall.USED), "the refusal line names the reason");
		ctx.True(LF_PrisonPhone.HasCalled(PRISONER_UID), "the call is spent");

		// A restart keeps the spent call.
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_PrisonPhoneSavePayload.NAME), "the save carries the prisonphone section");
		LF_PrisonPhone.ApplyAll(null);
		ctx.False(LF_PrisonPhone.HasCalled(PRISONER_UID), "the cleared session remembers no call");
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		ReadSection(loadContext, ctx);
		ctx.True(LF_PrisonPhone.HasCalled(PRISONER_UID), "the spent call is back after the load");
		JsonLoadContext again = new JsonLoadContext(false);
		again.LoadFromString(saved);
		ReadSection(again, ctx);
		ctx.Equal(1, LF_PrisonPhone.ExportAll().Count(), "loading twice keeps one row");

		array<ref LF_PrisonPhoneRow> bad = {};
		bad.Insert(LF_PrisonPhoneRow.Create(""));
		ctx.Equal(0, LF_PrisonPhone.ApplyAll(bad), "a row with no account is skipped");

		// A save from before the section holds no call.
		LF_PrisonPhone.ApplyAll(null);
		LF_SaveSections.Get(LF_PrisonPhoneSavePayload.NAME).OnAbsent();
		ctx.False(LF_PrisonPhone.HasCalled(PRISONER_UID), "with no section nobody has called");

		// A new stay resets it: the sentence runs out after a call, the next one starts fresh.
		LF_PrisonPhone.ApplyAll(null);
		ctx.Equal(LF_EPrisonPhoneCall.OK, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1), "a call this stay");
		LF_Jail.Advance(PRISONER_UID, LF_Jail.GetRemaining(PRISONER_UID) + 1);
		ctx.False(LF_Jail.IsServing(PRISONER_UID), "the sentence is over");
		ctx.False(LF_PrisonPhone.HasCalled(PRISONER_UID), "release hands the call back");

		prisoner.SetWantedLevel(3);
		ctx.True(LF_Jail.Arrest(OFFICER_UID, PRISONER_UID, null), "a new stay begins");
		ctx.True(LF_Custody.StartTransfer(PRISONER_UID), "at the Correctional Center again");
		ctx.Equal(LF_EPrisonPhoneCall.OK, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1), "the new stay's call goes out");
		ctx.Equal(LF_EPrisonPhoneCall.USED, LF_PrisonPhone.Call(PRISONER_UID, "Prisoner", FRIEND_UID, -1), "and is one only");

		LF_Jail.Advance(PRISONER_UID, LF_Jail.GetRemaining(PRISONER_UID) + 1);
		LF_PrisonPhone.ResetStatics();
		LF_Custody.ResetStatics();
		LF_Jail.SyncPlacedCell();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_PrisonPhoneSavePayload.NAME);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_PrisonPhoneSavePayload.NAME), "the prisonphone section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the prisonphone section reads");
		context.EndObject();
	}
}
