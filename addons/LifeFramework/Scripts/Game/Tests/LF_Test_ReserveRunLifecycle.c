// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveRunLifecycle,LF_Test_ReserveRunEnds` printed `RED-OK crime/reserve-run-lifecycle (fails with the hook on, 37 assertions)`; RedProof() skips the running gang arming the outer door, so the run never reaches BREACH, escapes or frees the lock.
//! #5900: a reserve run is played from the world, start to escape. The running gang arming the outer door in
//! prep brings the run to the door (another gang's charge does not); the vault opens; the pack's box count of
//! boxes loaded moves the carry on; the getaway past the escape radius ends the run ESCAPED and frees the
//! big-job lock. Pure logic: fixed clock, fixed day, a fixed rota check, a registered test door.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveRunLifecycle : LF_Test
{
	protected static const string GANG = "reserve-run-gang";
	protected static const string OTHER_GANG = "reserve-run-other";
	protected static const string HOLDER = "reserve-run-holder";
	protected static const string DOOR = "reserve-run-test-door";
	protected static const int DAY = 20261202;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-run-lifecycle";
	}

	//------------------------------------------------------------------------------------------------
	protected void Fresh(int now)
	{
		Cleanup();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_ReserveJobSettings.SetConfigForTests(LF_ReserveJobConfig.Defaults());
		LF_ReserveVault.RegisterDoor(DOOR);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveRun.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_ReserveVault.ResetStatics();
		LF_ReserveJobSettings.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_ReserveSavePayload.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 5000;
		Fresh(now);

		ctx.False(LF_ReserveRun.OnDoorArm(DOOR, GANG, now), "no run: arming the door moves nothing");

		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "a crew of four with police weight 3 and a rota starts");
		ctx.Equal(now, LF_ReserveRun.StartedAt(), "the run's clock starts with it");
		ctx.Equal(LF_EReservePhase.PREP, LF_ReserveJob.Phase(now), "PREP");

		// The outer door: only the running gang's charge brings the run to the door.
		ctx.False(LF_ReserveRun.OnDoorArm("some-other-target", GANG, now), "a target that is not the door moves nothing");
		ctx.False(LF_ReserveRun.OnDoorArm(DOOR, OTHER_GANG, now), "another gang at the door moves nothing");
		ctx.False(LF_ReserveRun.OnDoorArm(DOOR, "", now), "a player in no gang moves nothing");
		ctx.Equal(LF_EReservePhase.PREP, LF_ReserveJob.Phase(now), "still PREP");
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(DOOR, GANG), "the running crew may set a charge on the door in prep");
		ctx.False(LF_ReserveVault.ArmRefusal(DOOR, OTHER_GANG).IsEmpty(), "another gang may not");
		ctx.False(LF_ReserveVault.ArmRefusal(DOOR).IsEmpty(), "nor a charge with no gang");
		if (!RedProof())
			LF_ReserveRun.OnDoorArm(DOOR, GANG, now);

		ctx.Equal(LF_EReservePhase.BREACH, LF_ReserveJob.Phase(now), "the running gang at the outer door: BREACH");
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(DOOR), "the same charge may now arm the door");

		// The vault opens (LF_ReserveVault.OnOpened in the game).
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.VAULT_OPEN, now), "the vault opens");
		ctx.Equal(LF_EReservePhase.CARRY, LF_ReserveJob.Phase(now), "CARRY");

		// The boxes: the pack's count, not fewer.
		int boxes = LF_ReserveJobSettings.Get().m_iBoxCount;
		ctx.False(LF_ReserveRun.OnBoxesCounted(boxes - 1, now), "one box short: still carrying");
		ctx.Equal(LF_EReservePhase.CARRY, LF_ReserveJob.Phase(now), "still CARRY");
		ctx.False(LF_ReserveRun.Step(now, 0, 0, 0, 0, boxes), "no escape before the boxes are loaded");
		ctx.True(LF_ReserveRun.OnBoxesCounted(boxes, now), "every box loaded");
		ctx.Equal(LF_EReservePhase.ESCAPE, LF_ReserveJob.Phase(now), "ESCAPE");

		// The getaway: every loaded vehicle must be past the radius.
		ctx.False(LF_ReserveRun.Step(now, 0, 0, 0, 1, boxes - 1), "one vehicle still at the depot: no escape");
		ctx.False(LF_ReserveRun.Step(now, 0, 0, 0, 0, 0), "no boxes in any vehicle: no escape");
		ctx.Equal(LF_EReservePhase.ESCAPE, LF_ReserveJob.Phase(now), "still ESCAPE");
		ctx.True(LF_ReserveRun.Step(now + 60, 0, 0, 0, 0, boxes), "the getaway is past the radius");
		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now + 60), "the run is over");
		ctx.EqualStr("", LF_BigJobLock.RunningJob(now + 60), "escaped: the big-job lock is released");
		ctx.Equal(0, LF_ReserveRun.StartedAt(), "the run's watch is cleared");
		ctx.False(LF_ReserveSavePayload.IsCutRun(DAY), "an escaped run keeps its boxes");
		ctx.False(LF_ReserveRun.Step(now + 61, 0, 0, 0, 0, boxes), "nothing moves a finished run");

		Cleanup();
	}
}
