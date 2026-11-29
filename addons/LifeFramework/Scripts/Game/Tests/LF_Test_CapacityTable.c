// red-proof: observed 2026-11-29 (#5253) with `tools/cli test --no-build --only LF_Test_CapacityTable` on the v2 script over the 0.3.0 conf (six rows, body 1 and packs 3): FAIL vehicles/capacity-table; the v2 conf turns it green. Earlier, 2026-11-22, with `tools/cli test --no-build --red LF_Test_CapacityTable`: RED-OK vehicles/capacity-table (fails with the hook on, 23 assertions); the hook flattens the pickup to the car's 4 sacks, so "the shipped table is a ladder" (got 'pickup carries 0, no more than car (4)') and the pickup bed-units check fail. The first hook (native only) was HOLLOW and was fixed.
//! Capacity ladder v2 (0.3.0 W16 #4189, 0.4.0 WW-2 #5253): the table lists pockets, small and large pack (in
//! ore), car, pickup, van and truck (in sacks plus bed units) and the helicopter beside the ladder. Each rung
//! carries more than the one below it, the helicopter less than the truck, each vehicle bed the prefab has
//! equals its row and native sacks need a native storage on the prefab, and every chain's best loop needs
//! the next vehicle up. A flat ladder is refused by the same rule.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_CapacityTable : LF_Test
{
	override string GetName()
	{
		return "vehicles/capacity-table";
	}

	override void Run(LF_TestContext ctx)
	{
		// The rule itself: a flat ladder and a loop that fits the rung below are refused.
		array<ref LF_CapacityRow> flat = {};
		flat.Insert(LF_CapacityRow.Make("pockets", 0, 10, 0));
		flat.Insert(LF_CapacityRow.Make("small-pack", 1, 10, 0));
		flat.Insert(LF_CapacityRow.Make("large-pack", 2, 20, 0));
		flat.Insert(LF_CapacityRow.Make("car", 3, 4, 0));
		flat.Insert(LF_CapacityRow.Make("pickup", 4, 4, 0));
		flat.Insert(LF_CapacityRow.Make("van", 5, 8, 6));
		flat.Insert(LF_CapacityRow.Make("truck", 6, 16, 12));
		flat.Insert(LF_CapacityRow.Make("helicopter", 7, 4, 0));
		ctx.False(LF_CapacityRules.Check(flat, null).IsEmpty(), "a pickup that carries what a car does is refused");
		flat[4].m_iBedUnits = 4;
		ctx.EqualStr("", LF_CapacityRules.Check(flat, null), "the same ladder grown is sound");
		flat[2].m_iNativeSacks = 10;
		ctx.False(LF_CapacityRules.Check(flat, null).IsEmpty(), "a large pack that carries what a small one does is refused");
		flat[2].m_iNativeSacks = 20;
		array<ref LF_CapacityLoop> loops = {};
		loops.Insert(LF_CapacityLoop.Make("coal", 4, "pickup"));
		ctx.False(LF_CapacityRules.Check(flat, loops).IsEmpty(), "a loop a car can do does not need a pickup");
		loops[0].m_sNeeds = "helicopter";
		ctx.False(LF_CapacityRules.Check(flat, loops).IsEmpty(), "no chain's best loop needs the helicopter");

		LF_CapacityConfig config = LF_CapacityConfig.Get();
		ctx.NotNull(config, "the capacity table loads");
		if (!config)
			return;

		if (RedProof())
		{
			// Flatten the ladder: the pickup carries no more than the car.
			LF_CapacityRow redPickup = config.Find("pickup");
			LF_CapacityRow redCar = config.Find("car");
			if (redPickup && redCar)
			{
				redPickup.m_iNativeSacks = redCar.Total();
				redPickup.m_iBedUnits = 0;
			}
		}

		ctx.EqualStr("", LF_CapacityRules.Check(config.m_aRows, config.m_aLoops), "the shipped table is a ladder");

		// The D9 numbers (0.4.0 WW-2, #5253): on foot in ore, vehicles in sacks plus bed units.
		ExpectRow(ctx, config, "pockets", 2, 0);
		ExpectRow(ctx, config, "small-pack", 10, 0);
		ExpectRow(ctx, config, "large-pack", 20, 0);
		ExpectRow(ctx, config, "car", 4, 0);
		ExpectRow(ctx, config, "pickup", 6, 2);
		ExpectRow(ctx, config, "van", 8, 6);
		ExpectRow(ctx, config, "truck", 16, 12);
		ExpectRow(ctx, config, "helicopter", 4, 0);
		ctx.Equal(22, LF_CapacityConfig.OnFootOre("large-pack"), "pockets, hands and a large pack carry 22 sacks of loose goods");
		ctx.Equal(-1, LF_CapacityRules.RungOf(config.m_aRows, "helicopter"), "the helicopter is off the hauling ladder");
		ctx.Equal(6, LF_CapacityRules.RungOf(config.m_aRows, "truck"), "the truck is the top rung");
		ctx.Equal(0, LF_CapacityConfig.SacksOf("rocket"), "an unknown class carries nothing");

		// A helicopter that out-carries the truck is refused: fast, never the best hauler.
		array<ref LF_CapacityRow> heavy = {};
		foreach (LF_CapacityRow shipped : config.m_aRows)
		{
			if (shipped)
				heavy.Insert(LF_CapacityRow.Make(shipped.m_sClass, shipped.m_iRung, shipped.m_iNativeSacks, shipped.m_iBedUnits));
		}

		int heli = LF_CapacityRules.IndexOf(heavy, "helicopter");
		ctx.True(heli >= 0, "the table has a helicopter row");
		if (heli >= 0)
		{
			heavy[heli].m_iNativeSacks = 40;
			ctx.False(LF_CapacityRules.Check(heavy, null).IsEmpty(), "a helicopter that out-carries the truck is refused");
		}

		foreach (LF_CapacityRow row : config.m_aRows)
		{
			if (!row)
				continue;

			if (row.m_Prefab.IsEmpty())
			{
				ctx.Equal(0, row.m_iBedUnits, "a row with no prefab has no bed: " + row.m_sClass);
				continue;
			}

			Resource resource = Resource.Load(row.m_Prefab);
			ctx.True(resource && resource.IsValid(), "the " + row.m_sClass + " prefab loads");
			if (!resource || !resource.IsValid())
				continue;

			BaseContainer prefab = resource.GetResource().ToBaseContainer();
			int prefabBed = BedUnits(prefab);
			if (prefabBed > 0 || row.m_iBedUnits == 0)
				ctx.Equal(row.m_iBedUnits, prefabBed, "the " + row.m_sClass + " bed units equal the prefab's cargo bed");
			else
				LF_Debug.Info(LF_CapacityConfig.FEATURE, "the " + row.m_sClass + " bed is a gap an override fills: " + row.m_sAudit);
			if (row.m_iNativeSacks > 0)
				ctx.True(HasStorage(prefab), string.Format("the %1 has native storage for its %2 sacks", row.m_sClass, row.m_iNativeSacks));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! One D9 row: its native carry (ore on foot, sacks in a vehicle) and its bed units.
	protected void ExpectRow(LF_TestContext ctx, LF_CapacityConfig config, string className, int nativeCarry, int bed)
	{
		LF_CapacityRow row = config.Find(className);
		ctx.NotNull(row, "the table has a " + className + " row");
		if (!row)
			return;

		ctx.Equal(nativeCarry, row.m_iNativeSacks, string.Format("the %1 carries %2 natively", className, nativeCarry));
		ctx.Equal(bed, row.m_iBedUnits, string.Format("the %1 has %2 bed units", className, bed));
	}

	//------------------------------------------------------------------------------------------------
	//! The LF_CargoBedComponent capacity the prefab or an ancestor sets, 0 for no bed.
	protected int BedUnits(BaseContainer prefab)
	{
		BaseContainer node = prefab;
		while (node)
		{
			BaseContainerList components = node.GetObjectArray("components");
			if (components)
			{
				for (int i = 0; i < components.Count(); i++)
				{
					BaseContainer component = components.Get(i);
					if (component && component.GetClassName() == "LF_CargoBedComponent")
					{
						int capacity;
						component.Get("m_iCapacity", capacity);
						return capacity;
					}
				}
			}

			node = node.GetAncestor();
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the prefab or an ancestor carries an inventory storage component.
	protected bool HasStorage(BaseContainer prefab)
	{
		BaseContainer node = prefab;
		while (node)
		{
			BaseContainerList components = node.GetObjectArray("components");
			if (components)
			{
				for (int i = 0; i < components.Count(); i++)
				{
					BaseContainer component = components.Get(i);
					if (component && component.GetClassName().Contains("Storage"))
						return true;
				}
			}

			node = node.GetAncestor();
		}

		return false;
	}
}
