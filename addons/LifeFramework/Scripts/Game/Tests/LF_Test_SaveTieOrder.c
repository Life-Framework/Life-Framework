// red-proof: observed 2026-11-30 with `tools\cli test --no-build --only LF_Test_SaveTieOrder` while
// LF_SaveSelection.FindTiedOlderSaves returned an empty list (current code: nothing removes a tied save):
// FAIL save/tie-order ("one older save shares the shutdown save's second"). Green with the fix.
// The stop half: LF_Test_SaveTieStopWaits, red with `tools\cli test --no-build --red LF_Test_SaveTieStopWaits`.
//! #5211: the engine stamps save points in whole seconds and -loadSessionSave continues the newest by
//! that stamp. Two saves of one playthrough in the same second (a manual or autosave, then the shutdown
//! save) tied, and the reload sometimes loaded the older one. Mid-session the manager deletes the older
//! saves tied with a new one; a graceful stop waits until the second after the last save.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_SaveTieOrder : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "save/tie-order";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ref array<ref LF_SaveInfo> saves = new array<ref LF_SaveInfo>();
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.AUTO, 0, 1796077060, 0));
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.MANUAL, 0, 1796077067, 1));
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.SHUTDOWN, 0, 1796077067, 2));
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.MANUAL, 1, 1796077067, 0));

		// The shutdown save (index 2) was just written in the manual save's second.
		array<int> tied = LF_SaveSelection.FindTiedOlderSaves(saves, 2);
		ctx.Equal(1, tied.Count(), "one older save shares the shutdown save's second");
		if (tied.Count() == 1)
			ctx.Equal(1, tied[0], "the tied manual save goes, so the reload loads the shutdown save");

		ctx.Equal(0, LF_SaveSelection.FindTiedOlderSaves(saves, 0).Count(), "a save alone in its second removes nothing");

		// The list can already hold a save newer than the event being handled: it is never deleted.
		ctx.Equal(0, LF_SaveSelection.FindTiedOlderSaves(saves, 1).Count(), "a newer save (higher number) in the same second is kept");

		// Overwritten AUTO slot (keeps number 0) then an admin save in the same second.
		saves.Clear();
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.AUTO, 0, 1796077100, 0));
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.MANUAL, 0, 1796077100, 3));
		ctx.Equal(1, LF_SaveSelection.FindTiedOlderSaves(saves, 1).Count(), "the autosave tied with the newer admin save goes");

		saves.Clear();
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.MANUAL, 0, 0, 0));
		saves.Insert(LF_SaveInfo.CreateStamped(ESaveGameType.MANUAL, 0, 0, 1));
		ctx.Equal(0, LF_SaveSelection.FindTiedOlderSaves(saves, 1).Count(), "an unstamped save never deletes another");
		ctx.Equal(0, LF_SaveSelection.FindTiedOlderSaves(null, 0).Count(), "a null list is safe");
		ctx.Equal(0, LF_SaveSelection.FindTiedOlderSaves(saves, 5).Count(), "an index past the list is safe");
	}
}

//------------------------------------------------------------------------------------------------
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_SaveTieStopWaits : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "save/tie-stop-waits";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int kept = LF_SaveTie.LastSaveUnix();

		ctx.False(LF_SaveTie.StopMustWait(1796077067, 0), "no save yet: the stop closes at once");
		ctx.True(LF_SaveTie.StopMustWait(1796077067, 1796077067), "a save this second: the stop waits");
		ctx.False(LF_SaveTie.StopMustWait(1796077068, 1796077067), "the next second: the stop closes");

		// NoteSave keeps the latest second (a stamp from the clock never moves it back).
		LF_SaveTie.ResetStatics();
		if (!RedProof())
			LF_SaveTie.NoteSave(1796077067);
		LF_SaveTie.NoteSave(1796077060);
		ctx.Equal(1796077067, LF_SaveTie.LastSaveUnix(), "the last save second is the latest noted");
		ctx.True(LF_SaveTie.StopMustWait(1796077067, LF_SaveTie.LastSaveUnix()), "a stop in that second waits");

		LF_SaveTie.ResetStatics();
		LF_SaveTie.NoteSave(kept);
	}
}
