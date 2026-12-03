// red-proof: RED-OK 2026-12-03 `node tools/cli.mjs test --no-build --red LF_Test_DialogueScreenText`: with the hook on the old hint text fails `ends with a full stop` and `has no run of spaces`; the green run passes every assertion.
//! The words on the conversation screen (#6298): the two hint lines read as sentences (no run of spaces to
//! pad them, the key names spelled out, a full stop at the end), and a scene that is not open reports no text.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_DialogueScreenText : LF_Test
{
	override string GetName()
	{
		return "dialogue/screen-text";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<string> keys = {"#LF-Dialogue_HintChoose", "#LF-Dialogue_HintLine"};
		foreach (string key : keys)
		{
			string text = LF_Terms.Text(key);
			if (RedProof())
				text = "Press the number, or Up, Down and Confirm: answer    0 or Back: goodbye";

			ctx.False(text.StartsWith("#"), key + " is translated");
			ctx.False(text.Contains("  "), key + " has no run of spaces");
			ctx.True(text.EndsWith("."), key + " ends with a full stop");
			ctx.True(text.Contains("Back"), key + " names the Back key");
		}

		ctx.True(LF_DialogueScene.Text() == "closed", "a scene that is not open reports no text");
	}
}
