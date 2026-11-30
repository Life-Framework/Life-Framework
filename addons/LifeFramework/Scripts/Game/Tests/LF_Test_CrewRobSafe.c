// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_CrewRobSafe`: RED PROOF OK. With the hook on the holder's TakeMoney is skipped, so `the job is over (expected 0, got 1)` and `a second start inside 45 minutes is refused (expected 'robbery refused: cooldown', got 'crew robbery refused: a job is already running at this till')`. Green without the hook. Before the binding existed the test did not compile (no LF_CrewRobSafe).
//! The store safe as a crew job (#5226). A crew safe (LF_CrewSafe.et, the prefab grid cell crew-safe
//! places) refuses a crew of 1, refuses a crew of 2 with no officer on duty (rung 2), starts with one,
//! grows the take while the holder holds, splits it through LF_CrewRob's payout path, and refuses a
//! second start inside its 45 minute cooldown. The two crew members have different account uids.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CrewRobSafe : LF_Test
{
	static const ResourceName CREW_SAFE_PREFAB = "{2E50B235476B8A55}Prefabs/Props/Commercial/LF_CrewSafe.et";

	override string GetName()
	{
		return "crime/crew-rob-safe";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_CrewRobMember Member(LF_TestContext ctx, IEntity body, string uid)
	{
		ctx.NotNull(LF_PlayerAccountManager.GetOrCreate(uid), "a civilian account exists for " + uid);
		return LF_CrewRobMember.Make(body, uid);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ATMManager.Reset();
		LF_PlayerAccountManager.Reset();
		LF_CrewRob.ResetStatics();

		IEntity holder = LF_TestCharacterFixture.Spawn(ctx);
		IEntity lookout = LF_TestCharacterFixture.Spawn(ctx);
		IEntity box;
		if (holder)
			box = LF_Utils.SpawnEntityPrefab(CREW_SAFE_PREFAB, holder.GetOrigin() + "1 0 0");

		ctx.NotNull(box, "the crew safe prefab spawns");
		LF_CrewRobSafeStartAction safe = LF_CrewRobSafe.FromOwner(box);
		ctx.NotNull(safe, "the crew safe is marked crew");
		if (!holder || !lookout || !safe)
		{
			Cleanup(holder, lookout, box);
			return;
		}

		ctx.Equal(1, safe.GetMinPoliceOnDuty(), "rung 2: one officer on duty");
		ctx.EqualFloat(2700, safe.GetCooldownSeconds(), 0.01, "rung 2: 45 minutes per safe");
		ctx.True(LF_CrewRobSafe.FromOwner(holder) == null,"an entity that is not a crew safe is not marked crew");

		vector spot = box.GetOrigin();
		holder.SetOrigin(spot + "1 0 0");
		lookout.SetOrigin(spot + "2 0 0");

		array<ref LF_CrewRobMember> crew = {};
		crew.Insert(Member(ctx, holder, "test-crewsafe-holder"));
		crew.Insert(Member(ctx, lookout, "test-crewsafe-lookout"));

		// A lone robber at a crew safe is refused.
		array<ref LF_CrewRobMember> lone = {};
		lone.Insert(crew[0]);
		ctx.EqualStr(LF_CrewRob.REFUSED_CREW, LF_CrewRobSafe.Start(safe, spot, lone, 1), "a crew of 1 is refused");

		// Two with no officer on duty: rung 2 needs one.
		ctx.EqualStr(LF_RobAction.REFUSED_POLICE, LF_CrewRobSafe.Start(safe, spot, crew, 0), "a crew of 2 with 0 police is refused");
		ctx.Equal(0, LF_CrewRob.ActiveCount(), "a refused start leaves no job");

		// One officer on duty: the job starts.
		ctx.EqualStr("", LF_CrewRobSafe.Start(safe, spot, crew, 1), "a crew of 2 with 1 officer starts");
		LF_CrewRobJob job = LF_CrewRob.JobOfSafe(safe);
		ctx.NotNull(job, "the safe has its job");
		if (!job)
		{
			Cleanup(holder, lookout, box);
			return;
		}

		ctx.EqualStr("store", job.m_sAlarmKind, "the safe sounds the store alarm");
		ctx.EqualStr(LF_CrewRob.REFUSED_NOT_HOLDER, LF_CrewRobSafe.Hold(safe, crew[1]), "the lookout cannot hold the clerk");
		ctx.EqualStr("", LF_CrewRobSafe.Hold(safe, crew[0]), "the holder holds the clerk");

		// The take grows while the holder holds, as at the till.
		LF_CrewRobConfig config = LF_CrewRobConfig.Get();
		int expected = LF_CrewRobRules.Take(30, config.m_iTakePerSecond, config.m_iTakeCap);
		ctx.True(LF_CrewRob.Step(job, 30) == LF_ECrewRobEnd.NONE, "the job goes on while held");
		ctx.Equal(expected, job.Take(), "30 s held grows the take");
		ctx.True(expected > 0, "the take is more than nothing");

		// The holder takes: the split, from the one crew payout path.
		if (!RedProof())
			ctx.EqualStr("", LF_CrewRobSafe.TakeMoney(safe, crew[0]), "the holder takes the money");

		array<int> shares = {};
		LF_CrewRobRules.Split(expected, 2, shares);
		ctx.Equal(expected, LF_CrewRob.LastPaid(), "the whole take is paid");
		ctx.Equal(shares[0], LF_MoneyUtils.GetCash(holder), "the holder is paid a share");
		ctx.Equal(shares[1], LF_MoneyUtils.GetCash(lookout), "the lookout is paid a share");
		ctx.Equal(0, LF_CrewRob.ActiveCount(), "the job is over");

		// Inside 45 minutes the safe refuses a second job.
		ctx.EqualStr(LF_RobAction.REFUSED_COOLDOWN, LF_CrewRobSafe.Start(safe, spot, crew, 1), "a second start inside 45 minutes is refused");
		ctx.Equal(0, LF_CrewRob.ActiveCount(), "the refused second start leaves no job");

		Cleanup(holder, lookout, box);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup(IEntity a, IEntity b, IEntity box)
	{
		LF_CrewRob.ResetStatics();
		LF_TestCharacterFixture.Delete(a);
		LF_TestCharacterFixture.Delete(b);
		if (box)
			SCR_EntityHelper.DeleteEntityAndChildren(box);
	}
}
