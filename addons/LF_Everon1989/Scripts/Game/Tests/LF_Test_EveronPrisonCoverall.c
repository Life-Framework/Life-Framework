// red-proof: RED-OK everon/prison-coverall (fails with the hook on, 8 assertions), observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EveronPrisonCoverall`: RedProof() names no outfit (the core's default), so `the pack names the orange prison coverall` fails. Before the pack conf pointed at the new prefab the plain run named the vanilla suit. Hook off: green.
//! #5331: under the Everon 1989 header (the pack leg of `tools\cli test`) the pack's `LF_PrisonProperty` overlay
//! names the orange prison coverall, not the vanilla olive tanker suit. The prefab spawns with the vanilla
//! coverall's mesh (so it fits every body), is a jacket-slot cloth item, and carries its own worn and ground
//! materials (the vanilla ones are olive). How it looks is judged by `tools\cli look item LF_PrisonCoverall`.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPrisonCoverall : LF_Test
{
	protected static const ResourceName PRISON_COVERALL = "{7A480CA08C3CE1BC}Prefabs/Characters/Uniforms/LF/PrisonCoverall.et";
	protected static const ResourceName VANILLA_COVERALL = "{1D99585CF8E34D91}Prefabs/Characters/Uniforms/Suit_Tanker_US_01/Suit_Tanker_US_01.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/prison-coverall";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		CheckPackOutfit(ctx);
		CheckPrefab(ctx);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPackOutfit(LF_TestContext ctx)
	{
		// Read the pack overlay again: another test may have left an outfit override in place.
		LF_PrisonProperty.ClearOutfitOverride();
		if (RedProof())
			LF_PrisonProperty.SetOutfitForTests(ResourceName.Empty);

		ResourceName outfit = LF_PrisonProperty.GetOutfit();
		ctx.True(outfit == PRISON_COVERALL, "the pack names the orange prison coverall");
		ctx.True(outfit != VANILLA_COVERALL, "and not the vanilla olive tanker suit");
		LF_PrisonProperty.ClearOutfitOverride();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPrefab(LF_TestContext ctx)
	{
		Resource resource = Resource.Load(PRISON_COVERALL);
		ctx.True(resource && resource.IsValid(), "the prison coverall prefab loads");
		if (!resource || !resource.IsValid())
			return;

		IEntity coverall = LF_Utils.SpawnEntityPrefab(PRISON_COVERALL, "0 0 0");
		ctx.NotNull(coverall, "the prison coverall spawns");
		if (!coverall)
			return;

		ctx.True(coverall.GetVObject() != null, "the prison coverall has a real mesh (the vanilla coverall's)");
		BaseLoadoutClothComponent cloth = BaseLoadoutClothComponent.Cast(coverall.FindComponent(BaseLoadoutClothComponent));
		ctx.True(cloth != null, "the prison coverall is a cloth item");
		if (cloth)
			ctx.True(LoadoutJacketArea.Cast(cloth.GetAreaType()) != null, "it takes the jacket slot, like the vanilla coverall");

		LF_TestCharacterFixture.Delete(coverall);
	}
}
