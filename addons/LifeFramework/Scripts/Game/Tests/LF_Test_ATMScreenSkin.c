// red-proof: observed 2026-12-03 `tools/cli test --no-build --red LF_Test_ATMScreenSkin` printed `RED-OK atm/screen-skin (fails with the hook on, 5 assertions)`: RedProof() reads the unscaled kit skin, so "the ATM type is larger than the kit's" fails.
//! The ATM terminal and its transfer page read at a glance at 1280x720 (UI sweep 2026-12-03, #6299): both
//! open on LF_ATMTerminal.Skin(), the terminal theme with larger type, and keep the cream edit-box ink.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ATMScreenSkin : LF_Test
{
	override string GetName()
	{
		return "atm/screen-skin";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_UISkin skin = LF_ATMTerminal.Skin();
		if (RedProof())
			skin = LF_UISkin.Terminal();

		ctx.True(skin.m_fTypeScale > 1.1, "the ATM type is larger than the kit's");
		ctx.True(skin.m_fTypeScale < 1.5, "the ATM type still fits the keypad");
		ctx.True(skin.m_fWidth >= 760, "the sheet is wide enough that TRANSFER and DEPOSIT are not cut off at the larger type");
		ctx.True(skin.m_FieldInk != null, "the transfer page's typed text keeps the dark ink on its cream well");
		ctx.True(skin.m_sName == "terminal","the ATM stays on the terminal theme");
	}
}
