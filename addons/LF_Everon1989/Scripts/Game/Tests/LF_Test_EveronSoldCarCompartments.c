// red-proof: observed 2026-11-29 (#5256 review of PR #5390): with the sold cars spawning the pack storage children and the
// compartment table naming only the core locked prefabs, `--only LF_Test_EveronSoldCarCompartments` failed each
// `the chop bench prices a compartment for ...` line (`expected 160, got -1`); with the pack-child rows it passes.
//! #5256: every car the Everon lot sells (each price row's spawn prefab and every colour of the colour sets) takes the
//! hidden compartment its model takes: the chop bench quotes the model's fitting price for it and remembers the model's
//! size, so moving the sold prefabs to pack children never silently drops the compartment fitting.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronSoldCarCompartments : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/sold-car-compartments";
	}

	//------------------------------------------------------------------------------------------------
	//! The size the bench remembers for a spawned car of this prefab (LF_ChopFit.Remember's lookup).
	protected static int SizeOf(ResourceName prefab)
	{
		int size = LF_VehicleCompartmentConfig.SizeFor(prefab);
		if (size < 1)
			size = LF_VehicleCompartmentConfig.SizeFor(LF_VehicleColoursConfig.ResolveBase(prefab));

		return size;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, ResourceName catalogPrefab, ResourceName spawnPrefab, array<string> done)
	{
		if (spawnPrefab.IsEmpty() || done.Find(spawnPrefab) != -1)
			return;

		int price = LF_ChopFitRules.PriceFor(catalogPrefab);
		if (price < 0)
			return;

		done.Insert(spawnPrefab);
		ResourceName asked = spawnPrefab;
		// RedProof(): ask for an unlisted prefab, so the bench quotes no price and the assertions fail.
		if (RedProof())
			asked = "{0000000000000000}Prefabs/LF_NoSuchCar.et";

		ctx.Equal(price, LF_ChopFitRules.PriceFor(asked), "the chop bench prices a compartment for the sold " + spawnPrefab);
		ctx.Equal(LF_VehicleCompartmentConfig.SizeFor(catalogPrefab), SizeOf(asked), "the bench remembers the model's compartment size for " + spawnPrefab);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<string> done = {};
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		ctx.NotNull(prices, "the vehicle prices load");
		if (prices && prices.m_aVehicles)
		{
			foreach (LF_VehiclePriceEntry entry : prices.m_aVehicles)
			{
				if (entry)
					Check(ctx, entry.m_Prefab, entry.m_SpawnPrefab, done);
			}
		}

		LF_VehicleColoursConfig colours = LF_VehicleColoursConfig.Get();
		ctx.NotNull(colours, "the vehicle colours load");
		if (colours && colours.m_aModels)
		{
			foreach (LF_VehicleColourSet model : colours.m_aModels)
			{
				if (!model || !model.m_aColours)
					continue;

				foreach (LF_VehicleColour colour : model.m_aColours)
				{
					if (colour)
						Check(ctx, model.m_Prefab, colour.m_SpawnPrefab, done);
				}
			}
		}

		ctx.True(done.Count() >= 4, "the test saw every sold car that takes a compartment (" + done.Count() + ")");
	}
}
