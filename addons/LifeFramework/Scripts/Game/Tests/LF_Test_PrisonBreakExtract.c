// red-proof: Observed 2026-11-29 with `tools/cli test --no-build --red LF_Test_PrisonBreakExtract`: RED PROOF OK (all 1 listed test(s) fail with the hook on), e.g. "the hold after the driver is accepted (expected '', got 'not-escapee')" once RedProof() lets the hold run before the driver is due and the runner is consumed early.

//! The extraction of the prison break (#5317, BB-6): with three placed points the seeded pick is one of
//! them; the driver is due 300 s after the pick and not before; the hold is refused for a non-escapee,
//! at a point that was not picked, from too far away and before the driver, and accepted after, which
//! records the outcome `escaped` and ends the sentence. No point placed at all logs an error and the
//! break ends as everyone back in the cell.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakExtract : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/prison-break-extract";
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity Spawn(vector at)
	{
		return LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, at, "0 0 0", false);
	}

	//------------------------------------------------------------------------------------------------
	//! Arrests `uid` (two wanted steps, 80 s) and marks them escaped, as a walk out of the open door does.
	protected static void ArrestEscaped(string officerUid, string uid)
	{
		LF_PlayerAccountManager.GetOrCreate(uid).SetWantedLevel(2);
		LF_Jail.Arrest(officerUid, uid, null);
		array<ref LF_PrisonBreakRow> rows = new array<ref LF_PrisonBreakRow>();
		rows.Insert(LF_PrisonBreakRow.Create(uid, LF_Jail.GetRemaining(uid)));
		LF_PrisonBreak.ApplyAll(rows);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "extract-officer";
		string runnerUid = "extract-runner";
		string stayerUid = "extract-stayer";
		string outsiderUid = "extract-outsider";
		string kind = LF_PrisonBreakExtract.PLACE_KIND;

		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin("48 0 64");
		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);

		IEntity a = Spawn("10 0 10");
		IEntity b = Spawn("20 0 10");
		IEntity c = Spawn("30 0 10");
		ctx.True(LF_Places.Register(kind, "extract-a", a), "point a is placed");
		ctx.True(LF_Places.Register(kind, "extract-b", b), "point b is placed");
		ctx.True(LF_Places.Register(kind, "extract-c", c), "point c is placed");

		ArrestEscaped(officerUid, runnerUid);
		ctx.True(LF_PrisonBreak.IsEscaped(runnerUid), "the runner is escaped");

		int now = 1800000000;
		array<string> prisoners = {};
		prisoners.Insert(runnerUid);
		LF_PrisonBreakExtract.SetSeedForTests(1);
		string label = LF_PrisonBreakExtract.PickPoint(now, prisoners);
		ctx.False(label.IsEmpty(), "a point is picked and logged");
		IEntity picked = LF_PrisonBreakExtract.PickedEntity();
		ctx.True(picked == a || picked == b || picked == c, "the pick is one of the three placed points");
		ctx.True(picked == b, "the seeded pick is the second point");
		ctx.Equal(now + 300, LF_PrisonBreakExtract.DriverDueAt(), "the driver is due 300 s after the pick");
		ctx.False(LF_PrisonBreakExtract.IsDriverThere(now + 299), "no driver one second before the due time");
		ctx.True(LF_PrisonBreakExtract.IsDriverThere(now + 300), "the driver is there at pick + 300 s");

		// RedProof(): the hold ignores the driver clock, so the "no car yet" refusal below is lost (`--red`).
		int early = now + 299;
		if (RedProof())
			early = now + 300;

		ctx.EqualStr(LF_PrisonBreakExtract.REFUSE_NOT_ESCAPEE, LF_PrisonBreakExtract.TryEscape(outsiderUid, picked, true, now + 300), "a non-escapee is refused");
		ctx.EqualStr(LF_PrisonBreakExtract.REFUSE_NO_CAR, LF_PrisonBreakExtract.TryEscape(runnerUid, picked, true, early), "the hold before the driver is refused: no car yet");
		ctx.EqualStr(LF_PrisonBreakExtract.REFUSE_WRONG_POINT, LF_PrisonBreakExtract.TryEscape(runnerUid, a, true, now + 300), "a point that was not picked is refused");
		ctx.EqualStr(LF_PrisonBreakExtract.REFUSE_TOO_FAR, LF_PrisonBreakExtract.TryEscape(runnerUid, picked, false, now + 300), "standing away from the car is refused");
		ctx.True(LF_Jail.IsServing(runnerUid), "the refusals left the sentence alone");

		ctx.EqualStr("", LF_PrisonBreakExtract.TryEscape(runnerUid, picked, true, now + 300), "the hold after the driver is accepted");
		ctx.EqualStr(LF_PrisonBreakExtract.OUTCOME_ESCAPED, LF_PrisonBreakExtract.OutcomeOf(runnerUid), "the outcome escaped is recorded for the runner");
		ctx.False(LF_Jail.IsServing(runnerUid), "the sentence is cleared");
		ctx.False(LF_PrisonBreak.IsEscaped(runnerUid), "the escaped status is gone");
		ctx.EqualStr("", LF_PrisonBreakExtract.OutcomeOf(outsiderUid), "the outsider has no outcome");

		// No point placed at all: an error is logged and the escapee is back in the cell, no VME.
		LF_Places.Unregister(kind, "extract-a");
		LF_Places.Unregister(kind, "extract-b");
		LF_Places.Unregister(kind, "extract-c");
		ArrestEscaped(officerUid, stayerUid);
		ctx.True(LF_PrisonBreak.IsEscaped(stayerUid), "the stayer is escaped before the pick");
		prisoners.Clear();
		prisoners.Insert(stayerUid);
		string none = LF_PrisonBreakExtract.PickPoint(now, prisoners);
		ctx.True(none.IsEmpty(), "no point is picked when none is placed");
		ctx.False(LF_PrisonBreak.IsEscaped(stayerUid), "everyone is back in the cell: the stayer is no longer escaped");
		ctx.True(LF_Jail.IsServing(stayerUid), "the stayer still serves");
		ctx.False(LF_PrisonBreakExtract.IsDriverThere(now + 100000), "no driver comes without a point");
		ctx.True(LF_PrisonBreakEvent.Phase() == LF_EPrisonBreakPhase.NONE, "no break runs");

		SCR_EntityHelper.DeleteEntityAndChildren(a);
		SCR_EntityHelper.DeleteEntityAndChildren(b);
		SCR_EntityHelper.DeleteEntityAndChildren(c);
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreak.ResetStatics();
	}
}
