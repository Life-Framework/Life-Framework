// red-proof: `RedProof()` skips the watcher's look (no act is reported), so the "files one lead" check fails; observed in the run recorded in the PR.
//! residents/watcher (#5289, crime C4): a watchdog farmer who sees a player tend an illegal (leaf) crop within
//! 30 m with a clear line files one police lead; a second act inside 30 minutes files none, a third after the
//! cooldown files again; an act 40 m away is not seen; a legal crop files nothing; a line blocked by a wall
//! (the pure seam) is not seen.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_Watcher : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "residents/watcher";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_Watcher.ResetStatics();

		// The pure rule: inside 30 m with a clear line, and nothing else.
		ctx.True(LF_Watcher.Sees(20, true), "a clear line at 20 m is seen");
		ctx.True(LF_Watcher.Sees(30, true), "30 m is the edge, still seen");
		ctx.True(!LF_Watcher.Sees(40, true), "40 m is not seen");
		ctx.True(!LF_Watcher.Sees(20, false), "a blocked line at 20 m is not seen");

		IEntity watcher = LF_TestCharacterFixture.Spawn(ctx);
		IEntity actor = LF_TestCharacterFixture.Spawn(ctx);
		if (watcher && actor)
			Check(ctx, watcher, actor);

		LF_TestCharacterFixture.Delete(actor);
		LF_TestCharacterFixture.Delete(watcher);
		LF_Watcher.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, IEntity watcher, IEntity actor)
	{
		vector home = watcher.GetOrigin();
		LF_Watcher.Register(watcher);
		ctx.Equal(1, LF_Watcher.Count(), "the watcher is posted");

		// 20 m away, clear line.
		actor.SetOrigin(home + "20 0 0");
		int filed = 0;
		if (!RedProof())
			filed = LF_Watcher.Observe(actor, true, 1000);

		ctx.Equal(1, filed, "a leaf plant tended 20 m away with a clear line files one lead");
		ctx.Equal(0, LF_Watcher.Observe(actor, true, 1000 + 600), "a second act ten minutes later files none");
		ctx.Equal(0, LF_Watcher.Observe(actor, true, 1000 + LF_Watcher.LEAD_COOLDOWN_S - 1), "an act just inside 30 minutes files none");
		ctx.Equal(1, LF_Watcher.Observe(actor, true, 1000 + LF_Watcher.LEAD_COOLDOWN_S), "an act after the 30 minutes files again");

		// A legal crop is never reported, even in plain sight (a fresh cooldown, so only the crop matters).
		LF_Watcher.ResetStatics();
		LF_Watcher.Register(watcher);
		ctx.Equal(0, LF_Watcher.Observe(actor, false, 5000), "a legal crop files nothing");

		// 40 m away: out of sight.
		actor.SetOrigin(home + "40 0 0");
		ctx.Equal(0, LF_Watcher.Observe(actor, true, 5000), "an act 40 m away files nothing");

		// No watcher posted: nothing to see it.
		LF_Watcher.ResetStatics();
		actor.SetOrigin(home + "20 0 0");
		ctx.Equal(0, LF_Watcher.Observe(actor, true, 5000), "with no watcher posted nothing is filed");
	}
}
