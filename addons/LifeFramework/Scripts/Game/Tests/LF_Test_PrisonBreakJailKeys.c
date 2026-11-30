// red-proof: 2026-11-30, the run on the unfixed code (fix stashed) failed: call my crew got no-answer,
// 0 pages, the contact saw 0 serving, 0 inside, BeginPrep refused starter-not-member; passes with the fix.

//------------------------------------------------------------------------------------------------
//! #5512: an organisation lists members by character id (the org desk, LF_Hideout.CharacterIdOf),
//! the jail keys a sentence by record key (booking, LF_Utils.GetPlayerUID). An account's first
//! character has the account uid as its record key, so the two differ. With the org founded and
//! joined by character id and the caller jailed by record key, "Call my crew" pages the free member,
//! the contact counts the jailed member and the break's prep starts.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakJailKeys : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/prison-break-jail-keys";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_JailCallCrew.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_Jail.SetCellOrigin("48 0 64");

		LF_PlayerAccount callerAccount = LF_PlayerAccountManager.GetOrCreate("pbk-caller-account");
		LF_PlayerAccount freeAccount = LF_PlayerAccountManager.GetOrCreate("pbk-free-account");
		if (!callerAccount.GetActiveCharacter())
			callerAccount.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Cal", "Keys", 30), true);
		if (!freeAccount.GetActiveCharacter())
			freeAccount.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Fre", "Keys", 31), true);

		string callerKey = callerAccount.GetActiveCharacterKey();
		string callerId = callerAccount.GetActiveCharacter().GetId();
		string freeKey = freeAccount.GetActiveCharacterKey();
		string freeId = freeAccount.GetActiveCharacter().GetId();
		ctx.True(callerKey != callerId, "a first character's record key is not its character id");

		// On a body the two lookups give the two ids.
		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (body)
		{
			LF_Utils.SetUidForTests(body, "pbk-caller-account");
			ctx.EqualStr(callerId, LF_Hideout.CharacterIdOf(body), "the org desk's id of the body is the character id");
			ctx.EqualStr(callerKey, LF_Utils.GetPlayerUID(body), "the jail's id of the body is the record key");
			LF_Utils.SetUidForTests(null, "");
			LF_TestCharacterFixture.Delete(body);
		}

		// As the org desk does: found and join by character id. As booking does: jail by record key.
		LF_Organization org = LF_OrganizationManager.Create(callerId, "Jail Keys Test");
		ctx.NotNull(org, "the caller founds an organisation");
		if (!org)
			return;

		LF_OrganizationManager.JoinDirect(org.GetId(), freeId, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(callerKey, 900, 1, null), "the caller serves under the record key");

		array<string> online = {freeKey};
		LF_JailCallCrew.SetOnlineForTests(online);
		int pages;
		ctx.EqualStr(LF_JailCallCrew.RESULT_SENT, LF_JailCallCrew.Call(callerKey, "Cal", true, T0, pages), "call my crew reaches the organisation");
		ctx.Equal(1, pages, "one page");
		if (LF_JailCallCrew.PagedForTests().Count() == 1)
			ctx.EqualStr(freeKey, LF_JailCallCrew.PagedForTests()[0], "the page went to the free member");

		// The contact and the break count the jailed member.
		ctx.Equal(1, LF_PrisonBreakContact.MembersServing(freeKey), "the contact sees one member serving");
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		LF_PrisonBreakConfig.UseForTest(config);
		LF_PrisonBreakEvent.SetClockForTests(T0 + 400);
		array<int> twoConstables = {LF_PoliceRanks.PATROL, LF_PoliceRanks.PATROL};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);
		bool isMember;
		ctx.Equal(1, LF_PrisonBreakEvent.MembersInside(config, freeKey, T0 + 400, isMember), "one member inside");
		ctx.True(isMember, "the starter belongs to the organisation");
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(freeKey), "the free member begins the prep");

		// Clean up what this test made.
		LF_PrisonBreakEvent.Finish("test");
		LF_Jail.Advance(callerKey, 100000);
		LF_OrganizationManager.LeaveDirect(freeId);
		LF_OrganizationManager.LeaveDirect(callerId);
		LF_JailCallCrew.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
	}
}
