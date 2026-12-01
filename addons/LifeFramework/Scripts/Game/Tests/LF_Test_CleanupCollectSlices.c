// red-proof: 2026-12-01, cli test --no-build --red LF_Test_CleanupCollectSlices: RED-OK cleanup/collect-slices (RedProof() stops after one step of 8 tiles: "the collection takes tiles / batch steps (expected 32, got 1)", "the tiles find every entity the one-frame scan finds (expected 0, got 1049)"). Green: 256 tiles find the same 1049 DebugWorld candidates, none twice.
//! cleanup/collect-slices (#5630 follow-up): the timed sweep collects its candidates a few tiles a frame
//! (LF_CleanupPass.World, CollectStep) instead of one world query. The tiles together find exactly the
//! entities the one-frame scan finds (LF_Cleanup.Candidates, the dynamic entities), each once, and the
//! collection takes more than one step.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CleanupCollectSlices : LF_Test
{
	protected static const int TILES_PER_STEP = 8;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "cleanup/collect-slices";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<IEntity> oneFrame = LF_Cleanup.Candidates();
		set<string> expected = new set<string>();
		foreach (IEntity e : oneFrame)
			expected.Insert(e.GetID().ToString());

		array<vector> players = {};
		LF_CleanupPass pass = LF_CleanupPass.World(players, 0);
		ctx.True(pass.IsCollecting(), "a world pass starts by collecting");
		ctx.False(pass.IsDone(), "a pass still collecting is not done");

		int steps;
		if (!RedProof())
		{
			// Eight tiles a step: the pass resumes at the next tile each time.
			while (!pass.CollectStep(0, TILES_PER_STEP))
				steps++;

			steps++;
		}
		else
		{
			pass.CollectStep(0, TILES_PER_STEP);
			steps = 1;
		}

		int tiles = LF_CleanupPass.TILES * LF_CleanupPass.TILES;
		ctx.Equal((tiles + TILES_PER_STEP - 1) / TILES_PER_STEP, steps, "the collection takes tiles / batch steps");
		ctx.False(pass.IsCollecting(), "the collection ends");
		array<EntityID> ids = pass.Ids();
		set<string> found = new set<string>();
		int twice;
		int extra;
		foreach (EntityID id : ids)
		{
			string key = id.ToString();
			if (found.Contains(key))
				twice++;
			else if (!expected.Contains(key))
				extra++;

			found.Insert(key);
		}

		int missing;
		foreach (string key : expected)
		{
			if (!found.Contains(key))
			{
				missing++;
				if (missing <= 5)
					LF_Debug.Error("Cleanup", "collect-slices: the tiles miss " + key);
			}
		}

		ctx.True(oneFrame.Count() > 0, "the world has dynamic entities to compare");
		ctx.Equal(0, twice, "no entity is collected by two tiles");
		ctx.Equal(0, missing, "the tiles find every entity the one-frame scan finds");
		ctx.Equal(0, extra, "the tiles find nothing the one-frame scan does not");
		ctx.Equal(oneFrame.Count(), ids.Count(), "the same number of candidates");
	}
}
