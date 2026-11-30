// red-proof: `test --no-build --red LF_Test_HeliHarness` (the verb test and the set-down height skipped by RedProof): see the PR body
//! #5295: the harness `heli` verb the first-flight proof flies with. The verb is told from every other tool, and a
//! height under a metre is a set-down on the skids, so the landing rule sees a touchdown and not a hover.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HeliHarness : LF_Test
{
	override string GetName()
	{
		return "harness/heli-verb";
	}

	override void Run(LF_TestContext ctx)
	{
		bool isVerb;
		bool bare;
		float down = 5;
		float hover;
		if (!RedProof())
		{
			isVerb = LF_HeliHarness.IsVerb("heli buy");
			bare = LF_HeliHarness.IsVerb("heli");
			down = LF_HeliHarness.PlaceHeight(0);
			hover = LF_HeliHarness.PlaceHeight(40);
		}

		ctx.True(isVerb, "heli buy is the heli verb");
		ctx.True(bare, "a bare heli is the heli verb");
		ctx.False(LF_HeliHarness.IsVerb("helicopter buy"), "another word that starts with heli is not");
		ctx.False(LF_HeliHarness.IsVerb("parkat Jasper"), "parkat is not");
		ctx.True(down > 0 && down < 1, "a set-down rests on the skids, under a metre up");
		ctx.Equal(40, hover, "a flight height is kept");
	}
}
