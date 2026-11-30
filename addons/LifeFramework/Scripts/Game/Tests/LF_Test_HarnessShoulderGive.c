// red-proof: the Apply calls are skipped by RedProof(); run `test --no-build --red LF_Test_HarnessShoulderGive` (RED-OK line in the PR).

//! #5274: the harness `shouldergive <ore|coal|crate>` puts one chain good on the sender's shoulder through the
//! carry rule (`LF_ShoulderCarry.Hoist`). A kind that is not a chain good, no character and a carrier who
//! already carries a load are refused and change nothing; each of the three kinds lands with its own profile.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessShoulderGive : LF_Test
{
	override string GetName()
	{
		return "harness/shoulder-give";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_ShoulderCarry.ResetStatics();

		// Pure: three kinds map to a prefab, anything else to none.
		ctx.False(LF_ShoulderGiveHarness.PrefabFor("ore").IsEmpty(), "ore has a prefab");
		ctx.False(LF_ShoulderGiveHarness.PrefabFor("coal").IsEmpty(), "coal has a prefab");
		ctx.False(LF_ShoulderGiveHarness.PrefabFor("crate").IsEmpty(), "crate has a prefab");
		ctx.True(LF_ShoulderGiveHarness.PrefabFor("log").IsEmpty(), "a log is not a chain good");
		ctx.True(LF_ShoulderGiveHarness.PrefabFor("").IsEmpty(), "no kind, no prefab");

		ctx.EqualStr("error no_character", LF_ShoulderGiveHarness.Apply(null, "ore"), "no character, no sack");
		ctx.EqualStr("error usage_shouldergive_ore_coal_crate", LF_ShoulderGiveHarness.Apply(null, "log"), "an unknown kind is refused first");

		IEntity carrier = LF_TestCharacterFixture.Spawn(ctx);
		if (!carrier)
			return;

		ctx.EqualStr("error usage_shouldergive_ore_coal_crate", LF_ShoulderGiveHarness.Apply(carrier, "gold"), "gold is not a chain good");
		ctx.True(LF_ShoulderCarry.Carried(carrier) == null, "the refusals left the shoulder empty");

		array<string> kinds = {"ore", "coal", "crate"};
		foreach (string kind : kinds)
			GiveAndDrop(ctx, carrier, kind);

		LF_TestCharacterFixture.Delete(carrier);
	}

	//------------------------------------------------------------------------------------------------
	protected void GiveAndDrop(LF_TestContext ctx, IEntity carrier, string kind)
	{
		string result = "";
		if (!RedProof())
			result = LF_ShoulderGiveHarness.Apply(carrier, kind);

		ctx.EqualStr("ok shouldergive " + kind, result, kind + ": the good is put on the shoulder");
		IEntity load = LF_ShoulderCarry.Carried(carrier);
		ctx.NotNull(load, kind + ": the carrier carries it");
		if (!load)
			return;

		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(load);
		ctx.NotNull(profile, kind + ": it has a shoulder profile");
		if (profile)
			ctx.EqualStr(kind, profile.GetKind(), kind + ": it is the right kind of good");

		// A second one is refused and leaves the first where it is.
		ctx.EqualStr("error already_carrying", LF_ShoulderGiveHarness.Apply(carrier, kind), kind + ": a second good is refused");
		ctx.True(LF_ShoulderCarry.Carried(carrier) == load, kind + ": the first is still the carried one");

		ctx.True(LF_ShoulderCarry.Drop(carrier), kind + ": it is set down");
		LF_TestCharacterFixture.Delete(load);
	}
}
