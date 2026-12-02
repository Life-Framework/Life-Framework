// red-proof: 2026-12-01, cli test --no-build --red LF_Test_CleanupSweepSlices: RED-OK cleanup/sweep-slices (RedProof() stops after the first slice: "the pass takes count / batch slices (expected 5, got 1)", "the sliced sweep removes exactly what the one-frame sweep removed (expected 111110001, got 110000001)"). Green with the pass resumed, --only on lf-testbox.
//! cleanup/sweep-slices (#5630 follow-up): the five-minute sweep runs in slices, a few entities a frame,
//! and removes exactly what the one-frame sweep removed. The same layout (far apples, near apples) is
//! swept twice: once by LF_Cleanup.Sweep in one call, once by the timed pass stepped two entities at a
//! time. An apple deleted between two slices is skipped, and a second pass cannot start while one runs.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CleanupSweepSlices : LF_Test
{
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const int HOUR_MS = 3600000;	// lf-fixed: test clock, longer than every shipped age
	protected static const int FAR = 5;
	protected static const int NEAR = 3;
	protected static const int PER_SLICE = 2;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "cleanup/sweep-slices";
	}

	//------------------------------------------------------------------------------------------------
	protected vector Ground(float x, float z)
	{
		return Vector(x, GetGame().GetWorld().GetSurfaceY(x, z), z);
	}

	//------------------------------------------------------------------------------------------------
	//! FAR apples far from the player, then NEAR apples beside it, then one more far apple (the victim).
	protected array<IEntity> Layout()
	{
		array<IEntity> entities = {};
		for (int i = 0; i < FAR; i++)
			entities.Insert(LF_Utils.SpawnEntityPrefab(APPLE, Ground(900 + i * 6, 100)));

		for (int i = 0; i < NEAR; i++)
			entities.Insert(LF_Utils.SpawnEntityPrefab(APPLE, Ground(343 + i * 2, 100)));

		entities.Insert(LF_Utils.SpawnEntityPrefab(APPLE, Ground(960, 100)));
		return entities;
	}

	//------------------------------------------------------------------------------------------------
	protected array<EntityID> Ids(array<IEntity> entities)
	{
		array<EntityID> ids = {};
		foreach (IEntity e : entities)
		{
			if (e)
				ids.Insert(e.GetID());
			else
				ids.Insert(EntityID.INVALID);
		}

		return ids;
	}

	//------------------------------------------------------------------------------------------------
	//! "1" for each index whose entity is gone, else "0".
	protected string Gone(array<EntityID> ids)
	{
		string gone;
		foreach (EntityID id : ids)
		{
			if (GetGame().GetWorld().FindEntityByID(id))
				gone += "0";
			else
				gone += "1";
		}

		return gone;
	}

	//------------------------------------------------------------------------------------------------
	protected void Clear(array<EntityID> ids)
	{
		foreach (EntityID id : ids)
		{
			IEntity e = GetGame().GetWorld().FindEntityByID(id);
			if (e)
				SCR_EntityHelper.DeleteEntityAndChildren(e);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_Cleanup.ResetStatics();
		ctx.NotNull(LF_CleanupConfig.Get(), "the cleanup config loads");
		if (!LF_CleanupConfig.Get())
			return;

		array<vector> players = {Ground(340, 100)};
		int count = FAR + NEAR + 1;

		// One frame, as the sweep ran before.
		array<IEntity> first = Layout();
		array<EntityID> firstIds = Ids(first);
		ctx.Equal(count, first.Count(), "the first layout spawned");
		ctx.Equal(0, LF_Cleanup.Sweep(first, players, 0), "a fresh sweep removes nothing");
		int oneShot = LF_Cleanup.Sweep(first, players, HOUR_MS * 2);
		string oneShotGone = Gone(firstIds);
		ctx.Equal(FAR + 1, oneShot, "the one-frame sweep removes the far apples");
		Clear(firstIds);

		// The same layout, swept by the timed pass a slice at a time.
		LF_Cleanup.ResetStatics();
		array<IEntity> second = Layout();
		array<EntityID> secondIds = Ids(second);
		ctx.True(LF_Cleanup.BeginTimedPass(second, players, 0), "the first timed pass starts");
		ctx.False(LF_Cleanup.BeginTimedPass(second, players, 0), "a second pass cannot start while one runs");
		while (!LF_Cleanup.TimedPass().Step(PER_SLICE, 0))
		{
		}
		ctx.Equal(0, LF_Cleanup.TimedPass().Removed(), "the fresh timed pass removes nothing");

		ctx.True(LF_Cleanup.BeginTimedPass(second, players, HOUR_MS * 2), "the aged timed pass starts");
		LF_CleanupPass pass = LF_Cleanup.TimedPass();
		ctx.Equal(count, pass.Count(), "the pass holds every entity");

		bool done = pass.Step(PER_SLICE, 0);
		ctx.False(done, "one slice does not finish the pass");
		ctx.Equal(PER_SLICE, pass.Next(), "one slice looks at one batch, not everything");
		ctx.Equal(PER_SLICE, pass.Removed(), "the first slice removes the first far apples");

		// Someone deletes the victim while the pass is between slices: it is skipped, not touched.
		IEntity victim = GetGame().GetWorld().FindEntityByID(secondIds[count - 1]);
		if (victim)
			SCR_EntityHelper.DeleteEntityAndChildren(victim);

		int slices = 1;
		if (!RedProof())
		{
			while (!pass.Step(PER_SLICE, 0))
				slices++;

			slices++;
		}

		ctx.True(pass.IsDone(), "the pass resumes where it stopped and reaches the end");
		ctx.Equal((count + PER_SLICE - 1) / PER_SLICE, slices, "the pass takes count / batch slices");
		ctx.Equal(FAR, pass.Removed(), "the far apples are removed; the deleted victim is not counted");
		ctx.Equal(NEAR, pass.Kept(), "the near apples are kept");
		ctx.EqualStr(oneShotGone, Gone(secondIds),"the sliced sweep removes exactly what the one-frame sweep removed");

		Clear(secondIds);
		LF_Cleanup.ResetStatics();
	}
}
