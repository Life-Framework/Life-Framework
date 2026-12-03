// red-proof: with the open skipped (RedProof) no death screen is the current one and the assertions about its sheet fail; RED-OK 2026-12-03 `test --no-build --red LF_Test_DeathScreenSheet`: `RED PROOF OK (all 1 listed test(s) fail with the hook on)`, first failure "the death screen opens as a kit sheet".
//! #6303: the death screen is a UI kit sheet (title, the price before the press, one Respawn button) instead of a
//! hand-made layout that sat in the top left with its panel running off the bottom of the screen. The sheet opens,
//! the world-end reset takes it down, and its parts are the three the harness and the pad press by name.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_DeathScreenSheet : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "ui/death-screen-sheet";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_UIPart> parts = LF_DeathScreen.BuildParts(LF_DeathScreen.BuildCostText(150));
		ctx.True(parts.Count() == 3, "the death sheet is a title, a cost line and a button");
		ctx.True(parts[0].GetKind() == LF_EUIPartKind.TITLE, "the first part is the title");
		ctx.True(parts[1].GetKind() == LF_EUIPartKind.LINE, "the second part is the cost line");
		ctx.True(parts[2].GetKind() == LF_EUIPartKind.BUTTON && parts[2].GetName() == LF_DeathScreen.PART_RESPAWN, "the last part is the Respawn button");

		LF_DeathScreen screen = null;
		if (!RedProof())
			screen = LF_DeathScreen.Open(null);

		ctx.NotNull(screen, "the death screen opens as a kit sheet");
		ctx.True(LF_DeathScreen.GetInstance() == screen, "the open screen is the current one");
		if (!screen)
			return;

		ctx.True(LF_DeathScreen.Open(null) == screen, "a second open returns the screen already up");
		LF_DeathScreen.ResetStatics();
		ctx.True(LF_DeathScreen.GetInstance() == null, "the world-end reset takes the screen down");
	}
}
