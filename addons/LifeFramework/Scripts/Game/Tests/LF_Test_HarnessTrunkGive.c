// red-proof: the Apply calls are skipped by RedProof(); run `test --no-build --red LF_Test_HarnessTrunkGive` (RED-OK line in the PR).

//! #5923: the harness `trunkgive <prefab> <count>` fills the trunk of the vehicle backed up to the sender so a proof can
//! load a 64-bottle batch. A bad count, no character, no prefab and no vehicle in reach are refused and change nothing.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HarnessTrunkGive : LF_Test
{
	override string GetName()
	{
		return "harness/trunk-give";
	}

	override void Run(LF_TestContext ctx)
	{
		ctx.Equal(64, LF_TrunkGiveHarness.CountOf("64"), "a batch is a count");
		ctx.Equal(0, LF_TrunkGiveHarness.CountOf(""), "no count is none");
		ctx.Equal(0, LF_TrunkGiveHarness.CountOf("0"), "zero is none");
		ctx.Equal(0, LF_TrunkGiveHarness.CountOf("-3"), "a negative count is none");
		ctx.Equal(0, LF_TrunkGiveHarness.CountOf("9999"), "a count past the bound is none");
		ctx.Equal(0, LF_TrunkGiveHarness.CountOf("many"), "a word is none");

		string prefab = "{5280F09CEB005042}Prefabs/Items/Drinks/Moonshine.et";
		string badCount = "";
		string noCharacter = "";
		if (!RedProof())
		{
			badCount = LF_TrunkGiveHarness.Apply(null, prefab, "x");
			noCharacter = LF_TrunkGiveHarness.Apply(null, prefab, "4");
		}

		ctx.EqualStr("error usage_trunkgive_prefab_count", badCount, "a bad count is refused first");
		ctx.EqualStr("error no_character", noCharacter, "no character, no trunk");
	}
}
