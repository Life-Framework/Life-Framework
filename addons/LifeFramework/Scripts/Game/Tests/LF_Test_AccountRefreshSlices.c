// red-proof: 2026-12-01, cli test --no-build --red LF_Test_AccountRefreshSlices: RED-OK account/refresh-slices (RedProof() stops after the first slice: "the pass visits every player once (expected 45, got 4)", "the pass takes players / batch slices (expected 12, got 1)"). Green with the pass resumed, --only on lf-testbox.
//! account/refresh-slices (#5630 follow-up): the 10 s account replication pass runs in slices. Each
//! slice publishes at most its batch of the pass's players; the pass resumes where it stopped and
//! visits every player once, in order; a second pass cannot start while one runs; a player who left
//! mid-pass (an id with no controlled entity) is a no-op, not an error.
//! Pure script: 45 player ids no one plays, stepped by hand.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_AccountRefreshSlices : LF_Test
{
	protected static const int PLAYERS = 45;
	protected static const int PER_SLICE = 4;
	protected static const int FIRST_ID = 9100;	// lf-fixed: ids no fixture or real player uses

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "account/refresh-slices";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_AccountReplication.ResetStatics();
		array<int> ids = {};
		for (int i = 0; i < PLAYERS; i++)
			ids.Insert(FIRST_ID + i);

		ctx.True(LF_AccountReplication.BeginRefreshPass(ids), "the pass starts");
		ctx.False(LF_AccountReplication.BeginRefreshPass(ids), "a second pass cannot start while one runs");

		bool done = LF_AccountReplication.StepRefreshPass(PER_SLICE, 0);
		ctx.False(done, "one slice does not finish the pass");
		ctx.Equal(PER_SLICE, LF_AccountReplication.RefreshVisited().Count(), "one slice publishes one batch, not every player");

		if (!RedProof())
		{
			while (!LF_AccountReplication.StepRefreshPass(PER_SLICE, 0))
			{
			}
		}

		ctx.False(LF_AccountReplication.IsRefreshing(), "the pass ends");
		ctx.Equal((PLAYERS + PER_SLICE - 1) / PER_SLICE, LF_AccountReplication.RefreshSlices(), "the pass takes players / batch slices");

		array<int> visited = LF_AccountReplication.RefreshVisited();
		ctx.Equal(PLAYERS, visited.Count(), "the pass visits every player once");
		int inOrder;
		for (int i = 0; i < visited.Count() && i < PLAYERS; i++)
		{
			if (visited[i] == FIRST_ID + i)
				inOrder++;
		}

		ctx.Equal(PLAYERS, inOrder, "each player is visited once, in the order of the pass");
		ctx.True(LF_AccountReplication.BeginRefreshPass(ids), "a new pass starts once the last one ended");
		LF_AccountReplication.ResetStatics();
	}
}
