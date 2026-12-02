// red-proof: RED-OK everon/prison-coverall (fails with the hook on, 8 assertions), observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EveronPrisonCoverall`: RedProof() names no outfit (the core's default), so `the pack names the orange prison coverall` fails. Before the pack conf pointed at the new prefab the plain run named the vanilla suit. Hook off: green. #5662 variants: RedProof() also books both prisoners into the plain coverall (no numbered variant), so `the worn number is the number printed on the chest` and `the worn coverall prints a number on its chest` fail (RED-OK line in the PR).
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
		CheckVariants(ctx);
		CheckBooking(ctx);
	}

	//------------------------------------------------------------------------------------------------
	//! The number a variant prefab's file name ends in (PrisonCoverall_4471.et -> 4471), 0 when it has none.
	//! tools/assets/prison-coverall paints the same number on the variant's chest, from the same list
	//! (spec.json "variants", checked by the node selftest), so the name is what the texture prints.
	protected int PrintedInName(string prefab)
	{
		int underscore = prefab.LastIndexOf("_");
		int dot = prefab.LastIndexOf(".et");
		if (underscore < 0 || dot <= underscore)
			return 0;

		return prefab.Substring(underscore + 1, dot - underscore - 1).ToInt();
	}

	//------------------------------------------------------------------------------------------------
	//! #5662: the pack lists a coverall per booking number. Each variant is a child of the plain coverall,
	//! carries the number its file name (and so its chest texture) prints, and no two print the same one.
	protected void CheckVariants(LF_TestContext ctx)
	{
		LF_PrisonProperty.ClearOutfitOverride();
		array<ResourceName> variants = {};
		LF_PrisonProperty.GetOutfitVariants(variants);
		ctx.True(variants.Count() >= 10, string.Format("the pack lists the numbered coveralls (%1)", variants.Count()));
		map<int, bool> seen = new map<int, bool>();
		foreach (ResourceName variant : variants)
		{
			int printed = PrintedInName(variant);
			ctx.True(printed >= LF_PrisonNumber.MIN_NUMBER, "the variant's file name carries its number: " + variant);
			IEntity coverall = LF_Utils.SpawnEntityPrefab(variant, "0 0 0");
			ctx.NotNull(coverall, "the variant spawns: " + variant);
			if (!coverall)
				continue;

			LF_PrisonNumberComponent tag = LF_PrisonNumberComponent.Cast(coverall.FindComponent(LF_PrisonNumberComponent));
			ctx.True(tag != null, "the variant carries the number component");
			if (tag)
			{
				ctx.Equal(printed, tag.GetPrintedNumber(), "the variant's component holds the number its texture prints: " + printed.ToString());
				ctx.Equal(printed, tag.GetNumber(), "and reads it back as its number");
			}

			ctx.True(coverall.GetVObject() != null, "the variant has the vanilla coverall's mesh");
			seen.Set(printed, true);
			LF_TestCharacterFixture.Delete(coverall);
		}

		ctx.Equal(variants.Count(), seen.Count(), "no two variants print the same number");
		LF_PrisonProperty.ClearOutfitOverride();
	}

	//------------------------------------------------------------------------------------------------
	//! #5662: the booking dresses a prisoner in the variant their id picks, and the number the coverall
	//! reports is the one printed on that variant's chest, for two prisoners and at a second booking.
	protected void CheckBooking(LF_TestContext ctx)
	{
		LF_PrisonProperty.ClearOutfitOverride();
		if (RedProof())
			LF_PrisonProperty.SetOutfitForTests(PRISON_COVERALL); // the plain coverall: no numbered variant to pick

		array<ResourceName> variants = {};
		LF_PrisonProperty.GetOutfitVariants(variants);
		string keyOne = "everon-coverall-booking-a";
		string keyTwo = "everon-coverall-booking-b";	// picks a different variant from "-a" (index 0 against 11 of 12)
		IEntity bodyOne = LF_TestCharacterFixture.Spawn(ctx);
		IEntity bodyTwo = LF_TestCharacterFixture.Spawn(ctx);
		if (bodyOne && bodyTwo)
		{
			LF_PrisonProperty.ClearBag(keyOne);
			LF_PrisonProperty.ClearBag(keyTwo);
			ctx.True(LF_PrisonProperty.Book(keyOne, bodyOne), "the first prisoner is booked");
			ctx.True(LF_PrisonProperty.Book(keyTwo, bodyTwo), "the second prisoner is booked");
			CheckWorn(ctx, bodyOne, keyOne);
			CheckWorn(ctx, bodyTwo, keyTwo);
			ctx.True(LF_PrisonNumber.WornBy(bodyOne) != LF_PrisonNumber.WornBy(bodyTwo), "the two prisoners wear two different numbers");
			ctx.True(LF_PrisonProperty.ChooseOutfit(keyOne) == LF_PrisonProperty.ChooseOutfit(keyOne), "the same prisoner is booked into the same variant every time");
		}

		LF_PrisonProperty.ClearBag(keyOne);
		LF_PrisonProperty.ClearBag(keyTwo);
		LF_PrisonProperty.ClearOutfitOverride();
		LF_TestCharacterFixture.Delete(bodyOne);
		LF_TestCharacterFixture.Delete(bodyTwo);
	}

	//------------------------------------------------------------------------------------------------
	//! The coverall `body` wears is the variant the key picks, and its worn number is the number in its
	//! prefab name, which is what the chest texture prints.
	protected void CheckWorn(LF_TestContext ctx, IEntity body, string key)
	{
		IEntity worn = LF_PrisonProperty.FindWornOutfit(body);
		ctx.NotNull(worn, "the booked prisoner wears the coverall: " + key);
		if (!worn)
			return;

		ResourceName prefab = LF_Utils.GetPrefabName(worn);
		ctx.True(LF_Utils.SamePrefab(prefab, LF_PrisonProperty.ChooseOutfit(key)), "the coverall is the variant the character id picks: " + key);
		int printed = PrintedInName(prefab);
		ctx.True(printed >= LF_PrisonNumber.MIN_NUMBER, "the worn coverall prints a number on its chest: " + prefab);
		ctx.Equal(printed, LF_PrisonNumber.WornBy(body), "the worn number is the number printed on the chest: " + key);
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
		CheckNumbers(ctx);
	}

	//------------------------------------------------------------------------------------------------
	//! #5662: every coverall carries its prisoner's own booking number in a replicated component; the
	//! texture prints no fixed "NO. 4471" any more. Two prisoners, two numbers on two coveralls.
	protected void CheckNumbers(LF_TestContext ctx)
	{
		IEntity one = LF_Utils.SpawnEntityPrefab(PRISON_COVERALL, "0 0 0");
		IEntity two = LF_Utils.SpawnEntityPrefab(PRISON_COVERALL, "0 0 0");
		ctx.True(one != null && two != null, "two prison coveralls spawn for two prisoners");
		if (one && two)
		{
			LF_PrisonNumberComponent tagOne = LF_PrisonNumberComponent.Cast(one.FindComponent(LF_PrisonNumberComponent));
			LF_PrisonNumberComponent tagTwo = LF_PrisonNumberComponent.Cast(two.FindComponent(LF_PrisonNumberComponent));
			ctx.True(tagOne != null && tagTwo != null, "the prison coverall carries the number component");
			if (tagOne && tagTwo)
			{
				ctx.Equal(0, tagOne.GetNumber(), "a fresh coverall has no number until it is booked");
				if (!RedProof())
				{
					int numberOne = LF_PrisonNumber.Stamp(one, "everon-coverall-prisoner-a");
					int numberTwo = LF_PrisonNumber.Stamp(two, "everon-coverall-prisoner-b");
					ctx.True(numberOne > 0 && numberTwo > 0, "booking stamps a number on each coverall");
					ctx.True(tagOne.GetNumber() == numberOne && tagTwo.GetNumber() == numberTwo, "each coverall reads back its own number");
					ctx.True(tagOne.GetNumber() != tagTwo.GetNumber(), "two prisoners wear two different numbers");
					ctx.True(LF_PrisonNumber.Stamp(one, "everon-coverall-prisoner-a") == numberOne, "re-booking the same prisoner keeps the number");
				}
				else
				{
					ctx.True(tagOne.GetNumber() > 0, "booking stamps a number on each coverall");
				}
			}
		}

		LF_TestCharacterFixture.Delete(one);
		LF_TestCharacterFixture.Delete(two);
	}
}
