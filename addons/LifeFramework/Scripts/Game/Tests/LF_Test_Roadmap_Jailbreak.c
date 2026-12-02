// red-proof: expected wanted 0 after Arm and ran `tools\cli test --no-build --tier fast`
// on 2026-10-11. The suite reported
// `[LFTEST] - wanted on the breaker increases (expected 0, got 1)`.
// Restored the expected value to 1.

// red-proof: Jailbreak escape (#235), observed 2026-11-10: with `CheckEscape`/`NoteEscape` returning false the test failed `- walking out through the open door is an escape`. Restored; green.

// red-proof: Two-layer rule (#4336), observed 2026-11-23 on `tools\cli test --town --no-build`: the old one-gate test failed `the jail door uses the shared breach` once the town cell named an outer gate; with the outer door charged first it passes. Both tests name their own logical outer door, so the town's placed cell never decides the layer.

//! Needs DebugWorld's placed cell, hideout door or plaza zone; LOGIC runs on any map, #1047
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_Roadmap_Jailbreak : LF_Test
{
	override string GetName()
	{
		return "roadmap/jailbreak";
	}

	override void Run(LF_TestContext ctx)
	{
		string officerUid = "roadmap-jailbreak-officer";
		string prisonerUid = "roadmap-jailbreak-prisoner";
		string breakerUid = "roadmap-jailbreak-breaker";
		string doorId = "logic-jail-door";
		string outerId = "logic-jail-outer";
		vector placed = "48 0 64";
		vector outside = "48 0 90";

		// Two layers (#4336): the outer door first, then the cells. Config fuses are 0 so a charge blows at once.
		LF_JailBreak.ResetForTest();
		LF_JailBreak.SetPhaseForTest(LF_EPrisonBreakPhase.ESCAPE);
		LF_JailBreakConfig config = LF_JailBreakConfig.CreateDefault();
		config.m_fOuterFuseSeconds = 0;
		config.m_fCellFuseSeconds = 0;
		LF_JailBreakConfig.UseForTest(config);

		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin(placed);
		LF_Jail.SetDoorTarget(doorId);
		LF_Jail.SetOuterDoorTarget(outerId);
		LF_Breach.Configure(outerId, 0, "");
		LF_Breach.Configure(doorId, 0, "");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(prisonerUid);
		prisoner.SetWantedLevel(2);
		LF_PlayerAccount breaker = LF_PlayerAccountManager.GetOrCreate(breakerUid);
		breaker.SetWantedLevel(0);

		ctx.True(LF_Jail.Arrest(officerUid, prisonerUid, null), "arrest starts the sentence");
		ctx.EqualFloat(80, LF_Jail.GetRemaining(prisonerUid), 0.01, "sentence is two wanted steps");
		ctx.Equal(2, prisoner.GetWantedLevel(), "arrest does not clear wanted");
		ctx.True(LF_Jail.Confines(prisonerUid), "locked door confines a prisoner with time left");
		ctx.True(SamePlace(LF_Jail.ResolvePosition(prisonerUid, outside), placed), "locked volume returns an escaped position to the cell");
		ctx.EqualFloat(80, LF_Jail.GetRemaining(prisonerUid), 0.01, "a pull-back does not change the remaining sentence");

		ctx.False(LF_Breach.Arm(doorId, breakerUid), "the cells cannot be charged while the outer door is shut");
		ctx.Equal(0, breaker.GetWantedLevel(), "a refused charge adds no wanted");
		ctx.True(LF_Jail.Confines(prisonerUid), "a shut outer door leaves the prisoner confined");
		ctx.True(LF_Breach.Arm(outerId, breakerUid), "the outer door uses the shared breach");
		ctx.True(LF_Jail.Confines(prisonerUid), "an open outer door alone does not free the cells");
		ctx.True(LF_Breach.Arm(doorId, breakerUid), "the cell door uses the shared breach once the outer door is open");
		ctx.True(breaker.GetWantedLevel() > 0, "wanted on the breaker increases");
		ctx.Equal(2, prisoner.GetWantedLevel(), "a prisoner who walks out stays wanted");
		ctx.False(LF_Jail.Confines(prisonerUid), "an open door does not confine");
		ctx.True(SamePlace(LF_Jail.ResolvePosition(prisonerUid, outside), outside), "an open door does not pull the prisoner back");
		ctx.EqualFloat(80, LF_Jail.GetRemaining(prisonerUid), 0.01, "escape does not zero the remaining sentence");

		LF_WantedReports.ResetStatics();
		ctx.False(LF_Jail.NoteEscape(prisonerUid, placed, null), "standing in the cell volume is not an escape");
		ctx.True(LF_Jail.NoteEscape(prisonerUid, outside, null), "walking out through the open door is an escape");
		ctx.Equal(1, LF_WantedReports.CountFor(prisonerUid), "the escape is published as one crime");
		ctx.False(LF_Jail.NoteEscape(prisonerUid, outside, null), "an escape is reported once, not every tick");
		ctx.Equal(1, LF_WantedReports.CountFor(prisonerUid), "no second report while they stay out");
		ctx.EqualFloat(80, LF_Jail.GetRemaining(prisonerUid), 0.01, "reporting the escape leaves the sentence alone");

		ctx.True(LF_Breach.Repair(doorId, officerUid), "police repair the jail door");
		ctx.True(LF_Jail.Confines(prisonerUid), "repair holds the prisoner again");
		ctx.True(SamePlace(LF_Jail.ResolvePosition(prisonerUid, outside), placed), "a repaired door returns the next escape to the cell");
		ctx.EqualFloat(80, LF_Jail.GetRemaining(prisonerUid), 0.01, "repair does not zero the remaining sentence");

		LF_JailBreak.ResetForTest();
		LF_JailBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}

	protected bool SamePlace(vector a, vector b)
	{
		if (Math.AbsFloat(a[0] - b[0]) > 0.05)
			return false;
		if (Math.AbsFloat(a[1] - b[1]) > 0.05)
			return false;
		if (Math.AbsFloat(a[2] - b[2]) > 0.05)
			return false;
		return true;
	}
}

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_Roadmap_JailbreakWorld : LF_Test
{
	override string GetName()
	{
		return "e2e/roadmap-jailbreak";
	}

	override void Run(LF_TestContext ctx)
	{
		Resource doorPrefab = Resource.Load(LF_Jail.DOOR_PREFAB);
		ctx.True(doorPrefab.IsValid(), "prison door prefab loads");

		IEntity door = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.JAIL_DOOR);
		ctx.True(door != null, "Annex_Jail_Door is placed");
		IEntity cell = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.JAIL_CELL);
		ctx.True(cell != null, "Annex_Jail_Cell is placed");
		if (ctx.FailureCount() > 0)
			return;

		LF_LockComponent doorLock = LF_Component<LF_LockComponent>.Find(door);
		ctx.NotNull(doorLock, "jail door carries LF_LockComponent");
		if (ctx.FailureCount() > 0)
			return;

		ActionsManagerComponent actions = LF_Component<ActionsManagerComponent>.Find(door);
		ctx.NotNull(actions, "jail door carries ActionsManagerComponent");
		if (ctx.FailureCount() > 0)
			return;

		array<BaseUserAction> actionList = {};
		actions.GetActionsList(actionList);
		bool armWired = false;
		bool repairWired = false;
		foreach (BaseUserAction action : actionList)
		{
			if (LF_BreachArmAction.Cast(action))
				armWired = true;
			if (LF_BreachRepairAction.Cast(action))
				repairWired = true;
		}

		ctx.True(armWired, "arm action is on the jail door");
		ctx.True(repairWired, "repair action is on the jail door");

		LF_Jail.SetCellOrigin(cell.GetOrigin());
		LF_Jail.SetDoorTarget(LF_TestAnnex.JAIL_DOOR);
		LF_Jail.Configure(30, 120, 1, 6);

		string officerUid = "roadmap-jailbreak-e2e-officer";
		string prisonerUid = "roadmap-jailbreak-e2e-prisoner";
		string breakerUid = "roadmap-jailbreak-e2e-breaker";
		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(prisonerUid);
		prisoner.SetWantedLevel(1);
		LF_PlayerAccountManager.GetOrCreate(breakerUid);

		// Two layers (#4336): an outer door of this test's own, so the town's placed gate does not decide the rule.
		string outerId = "roadmap-jailbreak-e2e-outer";
		LF_JailBreak.ResetForTest();
		LF_JailBreak.SetPhaseForTest(LF_EPrisonBreakPhase.ESCAPE);
		LF_JailBreakConfig config = LF_JailBreakConfig.CreateDefault();
		config.m_fOuterFuseSeconds = 0;
		config.m_fCellFuseSeconds = 0;
		LF_JailBreakConfig.UseForTest(config);
		LF_Jail.SetOuterDoorTarget(outerId);
		LF_Breach.Configure(outerId, 0, "");

		ctx.True(doorLock.IsLocked(), "the placed jail door starts locked (m_bDebugLocked)");

		ctx.True(doorLock.IsLocked(), "jail door is locked before the zero-fuse arm");
		ctx.True(LF_Jail.Arrest(officerUid, prisonerUid, null), "a sentenced prisoner is in the locked jail");
		ctx.True(LF_Jail.Confines(prisonerUid), "confinement predicate is true while the door is locked");
		float remaining = LF_Jail.GetRemaining(prisonerUid);
		ctx.True(remaining > 0, "the prisoner still has time when the door opens");

		ctx.False(LF_Breach.Arm(LF_TestAnnex.JAIL_DOOR, breakerUid), "the cell door is refused while the outer door is shut");
		ctx.True(doorLock.IsLocked(), "a refused charge leaves the jail door locked");
		ctx.True(LF_Breach.Arm(outerId, breakerUid), "zero-fuse arm opens the outer door first");
		ctx.True(LF_Jail.Confines(prisonerUid), "an open outer door alone does not free the cell");
		ctx.True(LF_Breach.Arm(LF_TestAnnex.JAIL_DOOR, breakerUid), "zero-fuse arm opens the jail door");
		ctx.False(doorLock.IsLocked(), "jail door IsLocked() is false after the fuse");
		ctx.False(LF_Jail.Confines(prisonerUid), "confinement predicate is false while the door is open");
		ctx.True(LF_Jail.GetRemaining(prisonerUid) > 0, "opening the door does not zero the sentence");

		ctx.True(LF_Breach.Repair(LF_TestAnnex.JAIL_DOOR, officerUid), "police repair runs");
		ctx.True(doorLock.IsLocked(), "repair sets the lock");
		ctx.True(LF_Jail.Confines(prisonerUid), "repair makes the confinement predicate true");

		LF_JailBreak.ResetForTest();
		LF_JailBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}
}
