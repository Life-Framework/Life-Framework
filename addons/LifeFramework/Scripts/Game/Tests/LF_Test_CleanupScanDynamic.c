// red-proof: 2026-12-01, LF_Cleanup.Candidates on the old whole-world scan (LF_WorldResetScan.All): `--only LF_Test_CleanupScanDynamic` failed `the sweep collects no static top-level entity (expected 0, got 2489)` and `the sweep collects fewer entities than the world holds`. Restored, green.
//! World cleanup scan (#5630): the sweep looks only at dynamic entities. Collecting the whole world
//! (Everon's ~295,000 trees, rocks and buildings) every five minutes froze the server for 1.7 s. Every
//! entity of the whole world that the sweep could remove (an unprotected vehicle, body or loose item) is
//! still a candidate; no static top-level entity is, and the list is smaller than the world.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CleanupScanDynamic : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "cleanup/scan-dynamic";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<IEntity> candidates = LF_Cleanup.Candidates();
		set<IEntity> inList = new set<IEntity>();
		int statics = 0;
		foreach (IEntity e : candidates)
		{
			if (!e)
				continue;

			inList.Insert(e);
			// A static prop attached under a vehicle (its cargo) comes with the vehicle; a static root never does.
			if (!e.GetParent() && (e.GetFlags() & EntityFlags.STATIC))
				statics++;
		}

		// What the sweep could remove: a kind it handles, with no standing protection. Named layer entities
		// (furniture, quest givers, the annex's bag) are static and protected by name either way.
		array<IEntity> everything = LF_WorldResetScan.All();
		set<string> noShelf = new set<string>();
		int sweepable = 0;
		int missed = 0;
		foreach (IEntity e : everything)
		{
			if (LF_Cleanup.KindOf(e) == LF_ECleanupKind.NONE || !LF_Cleanup.ProtectedReason(e, noShelf).IsEmpty())
				continue;

			sweepable++;
			if (!inList.Contains(e))
			{
				missed++;
				LF_Debug.Error("Cleanup", string.Format("scan-dynamic: the sweep misses %1 %2 at %3", LF_Cleanup.KindName(LF_Cleanup.KindOf(e)), LF_Utils.GetPrefabName(e), e.GetOrigin()));
			}
		}

		ctx.Equal(0, statics, "the sweep collects no static top-level entity");
		ctx.True(sweepable > 0, "the world holds something the sweep could remove (the check is not empty)");
		ctx.Equal(0, missed, "every vehicle, body and loose item the sweep could remove is still a candidate");
		ctx.True(candidates.Count() < everything.Count(), "the sweep collects fewer entities than the world holds");
	}
}
