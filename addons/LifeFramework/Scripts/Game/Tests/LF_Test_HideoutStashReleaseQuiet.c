// red-proof: observed 2026-12-01 with `tools\cli test --no-build --only LF_Test_HideoutStashReleaseQuiet` on the unfixed
// listener (Handle returned false for a gained lease): `FAIL hideout/stash-release-quiet`, `- a gained lease is not an
// error (the bus logs LFDebug:Events ERROR for false)`; green with the listener returning true for "nothing to empty".

//! hideout/stash-release-quiet (checklist batch 2): the stash release listener sits on the bus for every
//! LF_OnHideoutLeaseChanged. A gained lease has nothing to empty, so it is handled, not an error: the bus
//! logs `subscriber HideoutStashRelease reported an error` (a SCRIPT (E) line) for a false return. A lost
//! lease is handled too (no stash of an unknown hideout, so nothing to empty).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HideoutStashReleaseQuiet : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideout/stash-release-quiet";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_HideoutStashReleaseListener listener = new LF_HideoutStashReleaseListener();
		LF_OnHideoutLeaseChanged gained = LF_OnHideoutLeaseChanged.Create("stash-quiet-hideout", "stash-quiet-org", true);
		ctx.True(listener.Handle(gained), "a gained lease is not an error (the bus logs LFDebug:Events ERROR for false)");

		LF_OnHideoutLeaseChanged lost = LF_OnHideoutLeaseChanged.Create("stash-quiet-hideout", "stash-quiet-org", false);
		ctx.True(listener.Handle(lost), "a lost lease with no stash is handled");
		ctx.Equal(0, LF_HideoutStashRights.LastLost(), "a hideout with no stash loses no items");
	}
}
