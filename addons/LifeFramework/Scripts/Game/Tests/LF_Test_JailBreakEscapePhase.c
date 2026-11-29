// red-proof: `tools\cli test --no-build --red LF_Test_JailBreakEscapePhase` (2026-11-29): RED PROOF OK, the hook skips the cell charge so no prisoner escapes. The unhooked run passes (9 of 9 LOGIC/WORLD tests of the jail-break set).
//! The two jail charges are the escape step of the prison break event (#5315, BB-5 of #5215). With the
//! break on, a charge on either jail door is refused unless the event is in its escape phase; there the
//! outer door and then the cells blow as before, and every prisoner whose body is in the cell becomes an
//! escapee of the event: the rest of the sentence is kept, they are posted as escaped custody, and the
//! event's Prisoners() list holds the crew's members (a prisoner of another organisation escapes too but
//! is not the crew's).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_JailBreakEscapePhase : LF_Test
{
	protected static const int T0 = 1800000000;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/jailbreak-escape-phase";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string breakerUid = "jb-esc-breaker";
		string crewUid = "jb-esc-crew";
		string otherUid = "jb-esc-other";
		string outerId = "jb-esc-outer";
		string cellId = "jb-esc-cell";

		IEntity crewBody = LF_TestCharacterFixture.Spawn(ctx);
		IEntity otherBody = LF_TestCharacterFixture.Spawn(ctx);
		if (!crewBody || !otherBody)
		{
			LF_TestCharacterFixture.Delete(crewBody);
			LF_TestCharacterFixture.Delete(otherBody);
			return;
		}
		// The escape phase picks an extraction point (#5365); with none placed the break ends at once.
		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);

		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_JailBreak.ResetForTest();
		LF_JailBreakConfig config = LF_JailBreakConfig.CreateDefault();
		config.m_fOuterFuseSeconds = 0;
		config.m_fCellFuseSeconds = 0;
		LF_JailBreakConfig.UseForTest(config);
		LF_PrisonBreakConfig breakConfig = LF_PrisonBreakConfig.CreateDefault();
		breakConfig.m_bEnabled = true;
		breakConfig.m_sDoubleRankId = "senior";
		LF_PrisonBreakConfig.UseForTest(breakConfig);
		LF_CrimeRecord.EnsureSubscribed();

		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin(crewBody.GetOrigin());
		LF_Jail.SetDoorTarget(cellId);
		LF_Jail.SetOuterDoorTarget(outerId);
		LF_Breach.Configure(outerId, 0, "");
		LF_Breach.Configure(cellId, 0, "");

		LF_PlayerAccount breaker = LF_PlayerAccountManager.GetOrCreate(breakerUid);
		breaker.SetWantedLevel(0);
		LF_PlayerAccount crewAccount = LF_PlayerAccountManager.GetOrCreate(crewUid);
		crewAccount.SetWantedLevel(0);
		LF_PlayerAccount otherAccount = LF_PlayerAccountManager.GetOrCreate(otherUid);
		otherAccount.SetWantedLevel(0);
		LF_Organization crew = LF_OrganizationManager.Create(breakerUid, "Escape Phase Crew");
		LF_Organization others = LF_OrganizationManager.Create(otherUid, "Escape Phase Others");
		ctx.NotNull(crew, "the breaker founds the crew");
		ctx.NotNull(others, "the other prisoner founds their own organisation");
		if (!crew || !others)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			LF_TestCharacterFixture.Delete(crewBody);
			LF_TestCharacterFixture.Delete(otherBody);
			return;
		}

		LF_OrganizationManager.JoinDirect(crew.GetId(), crewUid, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(crewUid, 3600, 2, crewBody), "a crew member serves inside");
		ctx.True(LF_Jail.Imprison(otherUid, 3600, 2, otherBody), "a prisoner of another organisation serves in the same cell");

		LF_PrisonBreakEvent.SetClockForTests(T0);
		int sergeant = breakConfig.DoubleRankIndex();
		array<int> oneSergeant = {sergeant};
		LF_PrisonBreakEvent.SetOfficersForTests(oneSergeant);

		// No event: both doors refuse, nothing is charged.
		ctx.EqualStr(LF_JailBreak.REFUSE_NOT_NOW, LF_JailBreak.ArmRefusal(outerId, breakerUid, 1000), "no event: the outer door is refused");
		ctx.False(LF_Breach.Arm(outerId, breakerUid), "no event: arming the outer door fails");
		ctx.True(LF_Breach.IsLocked(outerId), "no event: the outer door stays locked");
		ctx.Equal(0, breaker.GetWantedLevel(), "a refused charge adds no wanted");

		// Prep: still refused.
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(breakerUid), "the crew starts the break");
		ctx.Equal(LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.Phase(), "the break is in prep");
		ctx.EqualStr(LF_JailBreak.REFUSE_NOT_NOW, LF_JailBreak.ArmRefusal(outerId, breakerUid, 1000), "prep: the outer door is refused");
		ctx.False(LF_Breach.Arm(outerId, breakerUid), "prep: arming the outer door fails");
		ctx.EqualStr(LF_JailBreak.REFUSE_NOT_NOW, LF_JailBreak.ArmRefusal(cellId, breakerUid, 1000), "prep: the cells are refused");

		// Escape: the outer door is accepted, the cells wait for it.
		ctx.True(LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.ESCAPE), "the break moves to the escape phase");
		ctx.EqualStr(LF_JailBreak.REFUSE_OUTER_FIRST, LF_JailBreak.ArmRefusal(cellId, breakerUid, 1000), "escape: a cell charge before the outer door is refused");
		ctx.False(LF_Breach.Arm(cellId, breakerUid), "escape: arming the cells first fails");
		ctx.EqualStr("", LF_JailBreak.ArmRefusal(outerId, breakerUid, 1000), "escape: the outer door is accepted");
		ctx.True(LF_Breach.Arm(outerId, breakerUid), "escape: the outer door is charged");
		ctx.True(LF_Jail.IsInCustody(crewUid), "blowing the outer door frees nobody");
		// RedProof(): the cell charge is never set, so nobody escapes.
		if (!RedProof())
			ctx.True(LF_Breach.Arm(cellId, breakerUid), "escape: the cells are charged");

		// Everyone in the cell is an escapee with the rest of the sentence kept.
		ctx.True(LF_Jail.IsServing(crewUid), "the crew member's sentence is kept");
		ctx.True(LF_Jail.IsServing(otherUid), "the other prisoner's sentence is kept");
		ctx.True(LF_PrisonBreak.IsEscaped(crewUid), "the crew member is an escapee");
		ctx.True(LF_PrisonBreak.IsEscaped(otherUid), "the other organisation's prisoner is an escapee too");
		ctx.False(LF_Jail.IsInCustody(crewUid), "an escapee is out of custody");
		ctx.True(LF_PrisonBreak.EscapedRemaining(crewUid) > 3000, "the crew member keeps the rest of the sentence");
		ctx.True(LF_PrisonBreak.EscapedRemaining(otherUid) > 3000, "the other prisoner keeps the rest of the sentence");
		ctx.True(LF_PrisonEscape.HasWantedRow(crewUid, LF_PrisonEscape.OFFENCE_ESCAPED), "the crew member is posted as escaped custody");
		ctx.True(LF_PrisonEscape.HasWantedRow(otherUid, LF_PrisonEscape.OFFENCE_ESCAPED), "the other prisoner is posted as escaped custody");
		array<string> prisoners = LF_PrisonBreakEvent.Prisoners();
		ctx.True(prisoners.Contains(crewUid), "the event tracks the crew member");
		ctx.False(prisoners.Contains(otherUid), "the other organisation's prisoner is not counted for the crew");
		ctx.True(LF_CrimeRecord.Count(breakerUid, LF_JailBreak.OFFENCE_PRISON_BREACH) >= 1, "the jailbreak is on the breaker's record");

		// Clean up what this test made.
		LF_PrisonBreakEvent.Finish("test");
		LF_Jail.Advance(crewUid, 100000);
		LF_Jail.Advance(otherUid, 100000);
		LF_TestPrisonBreakFixture.Release(extractPoint);
		LF_TestCharacterFixture.Delete(crewBody);
		LF_TestCharacterFixture.Delete(otherBody);
		LF_OrganizationManager.LeaveDirect(crewUid);
		LF_OrganizationManager.LeaveDirect(breakerUid);
		LF_OrganizationManager.LeaveDirect(otherUid);
		breaker.SetWantedLevel(0);
		crewAccount.SetWantedLevel(0);
		otherAccount.SetWantedLevel(0);
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_JailBreak.ResetForTest();
		LF_JailBreakConfig.Reload();
		LF_PrisonBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}
}
