// red-proof (#6856, 2026-12-04): `test --no-build --no-cache --only LF_Test_CraftingAssets` on the unfixed
// Fireplace.et failed with `[LFTEST] FAIL crafting/assets`, `- recipe m_InputPrefab loads:
// {C9FFE295A79B6481}Prefabs/Items/Resources/log.et`; with the input on FirewoodBundle it passes.
// red-proof: Observed 2026-11-08 with `tools\cli test --no-build --tier all`: Lathe.et
// listed as {9FB8E1E473BF6504}Prefabs/Crafting/LatheMissing.et failed it with
// `[LFTEST] FAIL crafting/assets`, `- crafting prefab loads: {9FB8E1E473BF6504}Prefabs/Crafting/LatheMissing.et`.
// A wrong GUID with the right path, or a wrong path with the right GUID, still loads (observed
// green both ways): the engine resolves either half, so this test catches a deleted prefab, not a
// typo in one half. Restored; green. The README and file-existence checks live in
// tools/validation/validate-crafting-assets.mjs, which runs in `tools\cli validate`.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CraftingAssets : LF_Test
{
	override string GetName()
	{
		return "crafting/assets";
	}

	override void Run(LF_TestContext ctx)
	{
		// The engine resolves every ported crafting prefab by its {GUID}path.
		array<ResourceName> prefabs = {
			"{9FB8E1E473BF6503}Prefabs/Crafting/Lathe.et",
			"{9A539E857A434978}Prefabs/Crafting/SewingMachine.et",
			"{675FA53A080F67E0}Prefabs/Crafting/Boiler.et",
			"{0FB935C50541B694}Prefabs/Crafting/Fireplace.et",
			"{B2CB0DCEE184B35A}Prefabs/Crafting/Vice.et",
			"{6985A7CDF8ABF19F}Prefabs/Crafting/Charcoal.et",
			"{1B5FAD55637B9BC2}Prefabs/Crafting/Sulfur.et",
			"{9CB52FAF71DA568F}Prefabs/Crafting/Gunpowder.et",
			"{F0F6577FD74790D2}Prefabs/Crafting/Linen.et"
		};

		foreach (ResourceName prefab : prefabs)
		{
			Resource res = Resource.Load(prefab);
			ctx.True(res && res.IsValid(), "crafting prefab loads: " + prefab);
		}

		CheckRecipe(ctx, "{0FB935C50541B694}Prefabs/Crafting/Fireplace.et");
	}

	//------------------------------------------------------------------------------------------------
	//! Every m_InputPrefab and m_OutputPrefab of the prefab's LF_ProcessAction rows must load (#6856:
	//! the campfire asked for a base-game log.et that is not in the paks, so "Create Coal" could never
	//! take an input).
	protected void CheckRecipe(LF_TestContext ctx, ResourceName prefab)
	{
		Resource res = Resource.Load(prefab);
		IEntitySource source;
		if (res && res.IsValid())
			source = res.GetResource().ToEntitySource();
		ctx.True(source != null, "recipe prefab has an entity source: " + prefab);
		if (!source)
			return;

		int rows;
		for (int i = 0, n = source.GetComponentCount(); i < n; i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (component.GetClassName() != "ActionsManagerComponent")
				continue;

			BaseContainerList actions = component.GetObjectArray("additionalActions");
			if (!actions)
				continue;

			for (int a = 0; a < actions.Count(); a++)
			{
				BaseContainer action = actions.Get(a);
				if (action.GetClassName() != "LF_ProcessAction")
					continue;

				rows += CheckRows(ctx, action, "m_aProcessingInputs", "m_InputPrefab");
				rows += CheckRows(ctx, action, "m_aProcessingOutputs", "m_OutputPrefab");
			}
		}

		ctx.True(rows >= 2, "recipe prefab lists at least one input and one output: " + prefab);
	}

	//------------------------------------------------------------------------------------------------
	protected int CheckRows(LF_TestContext ctx, BaseContainer action, string listName, string fieldName)
	{
		BaseContainerList list = action.GetObjectArray(listName);
		if (!list)
			return 0;

		for (int r = 0; r < list.Count(); r++)
		{
			ResourceName item;
			list.Get(r).Get(fieldName, item);
			Resource loaded = Resource.Load(item);
			ctx.True(item != "" && loaded && loaded.IsValid(), "recipe " + fieldName + " loads: " + item);
		}

		return list.Count();
	}
}
