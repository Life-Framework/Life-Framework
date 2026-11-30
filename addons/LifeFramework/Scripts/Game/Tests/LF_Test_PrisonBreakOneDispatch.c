// red-proof: a bug fix, so the run on the unfixed code IS the proof (2026-11-30, `tools\cli test --no-build --only LF_Test_PrisonBreakOneDispatch` on main
// d893fced1, which has #5430): "a breach in the event files one jailbreak call (expected 1, got 2)" and "a second breach in the same event adds no
// call (expected 1, got 3)": LF_PrisonBreak.Start reported the jailbreak itself while LF_PrisonBreakNotice reported it again on the escape
// phase. Green after Start defers to the notice's call; the no-listener leg (3) passed before and after, it guards the fallback.

//------------------------------------------------------------------------------------------------
//! One door breach, one jailbreak dispatch call (#5313 follow-up). While the prison break event runs, the
//! notice files the call with the jail siren on the escape phase and the door's breach does not file a
//! second one. A breach with no notice listening (the fallback) and one made by a second member of the
//! crew in a running escape still file exactly one call in all.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakOneDispatch : LF_Test
{
	override string GetName()
	{
		return "police/prison-break-one-dispatch";
	}

	//------------------------------------------------------------------------------------------------
	//! Jailbreak calls filed since `sequenceBefore` (the call numbers are monotonic, the log is short).
	protected int JailbreakCallsSince(int sequenceBefore)
	{
		int total = LF_Dispatch.CallCount() - sequenceBefore;
		if (total <= 0)
			return 0;

		int calls;
		array<string> lines = {};
		LF_Dispatch.BuildBoardEntries(total, lines);
		foreach (string line : lines)
		{
			if (line.Contains(LF_WantedReports.OFFENCE_JAILBREAK))
				calls++;
		}

		return calls;
	}

	//------------------------------------------------------------------------------------------------
	protected void Clean(string starterUid, string memberUid, string prisonerUid, string doorId, IEntity extractPoint)
	{
		LF_PrisonBreakEvent.Finish("test");
		LF_Dispatch.StopAllAlarms();
		LF_Jail.Advance(prisonerUid, 100000);
		LF_OrganizationManager.LeaveDirect(prisonerUid);
		LF_OrganizationManager.LeaveDirect(memberUid);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_Breach.Reset(doorId);
		LF_PrisonBreakNotice.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_TestPrisonBreakFixture.Release(extractPoint);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakNotice.ResetStatics();

		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();

		string starterUid = "pb-one-starter";
		string memberUid = "pb-one-member";
		string prisonerUid = "pb-one-prisoner";
		string doorId = "pb-one-door";

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_iMinOfficersOnDuty = 0;
		config.m_iMinSecondsLeft = 0;
		LF_PrisonBreakConfig.UseForTest(config);
		LF_Jail.SetDoorTarget(doorId);
		LF_Breach.Configure(doorId, 0, "");
		LF_PrisonBreakNotice.SetQuiet(true);

		LF_PlayerAccountManager.GetOrCreate(starterUid).SetWantedLevel(0);
		LF_PlayerAccountManager.GetOrCreate(memberUid).SetWantedLevel(0);
		LF_PlayerAccountManager.GetOrCreate(prisonerUid).SetWantedLevel(2);
		LF_Organization org = LF_OrganizationManager.Create(starterUid, "One Call Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		ctx.True(LF_OrganizationManager.JoinDirect(org.GetId(), memberUid, LF_OrganizationConfig.RANK_MEMBER), "a second member joins");
		ctx.True(LF_OrganizationManager.JoinDirect(org.GetId(), prisonerUid, LF_OrganizationConfig.RANK_MEMBER), "the prisoner is a member");
		ctx.True(LF_Jail.Imprison(prisonerUid, 3600, 1, null), "the prisoner serves an hour");

		// 1. The notice listens: the breach starts the event and the call comes from the escape phase, once.
		ctx.True(LF_PrisonBreakNotice.EnsureSubscribed(), "the notice listens to the phase event");
		int sequence = LF_Dispatch.CallCount();
		LF_PrisonBreak.OnArmed(doorId, starterUid, null);
		LF_PrisonBreak.OnOpened(doorId);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Phase(), "the breach moves the break to its escape phase");
		ctx.Equal(1, JailbreakCallsSince(sequence), "a breach in the event files one jailbreak call");
		ctx.Equal(1, LF_Dispatch.CallCount() - sequence, "a breach in the event files one dispatch call in all");
		LF_DispatchRecord first = LF_Dispatch.Last();
		ctx.NotNull(first, "the call is logged");
		ctx.True(LF_Dispatch.ActiveAlarmCount() >= 1, "the call sounds the jail siren");

		// 2. A second member breaches the door again inside the running escape: still the one call.
		LF_Breach.Reset(doorId);
		LF_PrisonBreak.Close();
		LF_PrisonBreak.OnArmed(doorId, memberUid, null);
		LF_PrisonBreak.OnOpened(doorId);
		ctx.Equal(1, JailbreakCallsSince(sequence), "a second breach in the same event adds no call");
		ctx.True(LF_PrisonEscape.HasWantedRow(starterUid, LF_WantedReports.OFFENCE_JAILBREAK), "the starter's jailbreak is on their record");

		Clean(starterUid, memberUid, prisonerUid, doorId, extractPoint);

		// 3. No notice listening: the breach still reports, once.
		extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();
		LF_PrisonBreakConfig.UseForTest(config);
		LF_Jail.SetDoorTarget(doorId);
		LF_Breach.Configure(doorId, 0, "");
		string starterB = "pb-one-starter-b";
		string memberB = "pb-one-member-b";
		string prisonerB = "pb-one-prisoner-b";
		LF_PlayerAccountManager.GetOrCreate(starterB).SetWantedLevel(0);
		LF_PlayerAccountManager.GetOrCreate(prisonerB).SetWantedLevel(2);
		org = LF_OrganizationManager.Create(starterB, "One Call Crew B");
		if (!org)
		{
			ctx.Fail("the second crew's starter founds an organisation");
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		LF_OrganizationManager.JoinDirect(org.GetId(), prisonerB, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(prisonerB, 3600, 1, null), "the second crew's prisoner serves an hour");
		LF_PrisonBreakNotice.Uninstall();
		sequence = LF_Dispatch.CallCount();
		LF_PrisonBreak.OnArmed(doorId, starterB, null);
		LF_PrisonBreak.OnOpened(doorId);
		ctx.Equal(1, JailbreakCallsSince(sequence), "a breach nobody else reports still files one jailbreak call");

		Clean(starterB, memberB, prisonerB, doorId, extractPoint);
	}
}
