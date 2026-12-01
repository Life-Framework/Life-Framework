// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_EveronTimberSeasoning`: with the empty-header pack source the chain overlay and the buyer rows never load, so `the timber_seasoned chain loads through the overlay and validates` and the demand and curve checks fail (the trader rows are read from the prefabs and stay). Batch (#5726 follow-up): 200 since the stack loads from a backed-up vehicle; the run on the old batch of 6 failed the batch assert (RED), with the tuned confs it passes.
//! #5718 (0.5.0 SC-4, D18): planks season 4 real hours in a stack at the timber yard, and the seasoned plank sells
//! about 25% above a plain one (the pack leg). The pack chain `timber_seasoned` has one step, `season` at a
//! `seasoning_stack`: it takes a batch of 200 planks (25 eight-plank crates, a truck load: the stack loads from a
//! vehicle backed up to it, LF_ChainLoad; one station adds about $100 an hour over selling them plain, #5726) and,
//! 14400 s later with no work, hands back 200 seasoned planks. The step is an
//! aging step (#5715): its clock counts server downtime too. The timber yard buyer pays $10 for a seasoned plank and
//! $8 for a plain one (+25 percent); the wholesale warehouse pays $8 against $6 (+33 percent, D18's 7.5 rounded up
//! to whole dollars).
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronTimberSeasoning : LF_Test
{
	static const ResourceName OVERLAY = "{76F72014D51655D5}Configs/Chains/LF_Chain_Timber_Everon1989.conf";
	static const ResourceName PLANK = "{45D1B36F99DD2FC3}Prefabs/Resources/WoodCutting/WoodPlank.et";
	static const ResourceName SEASONED = "{8D93946F76010195}Prefabs/Resources/WoodCutting/LF_PlankSeasoned.et";
	static const ResourceName TIMBER_BUYER = "{7C1E5A2D9B3F460C}Prefabs/Trader/LF_TimberBuyer_Everon1989.et";
	static const ResourceName WHOLESALE = "{7C1E5A2D9B3F4608}Prefabs/Trader/LF_WholesaleBuyer_Everon1989.et";
	static const string CHAIN = "timber_seasoned";
	static const string STEP = "season";
	static const int FOUR_HOURS = 14400;
	static const int BATCH = 200;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/timber-seasoning";
	}

	//------------------------------------------------------------------------------------------------
	//! The seasoned plank is a lumber good: the wholesale curve test skips it, this one reads it.
	static bool IsSeasonedGood(ResourceName good)
	{
		return LF_Utils.SamePrefab(good, SEASONED);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReloadChains()
	{
		LF_ResourceChainCatalog.Reload();
		LF_ChainCatalog.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected int PremiumPct(int plain, int seasoned)
	{
		if (plain <= 0)
			return -1;

		return (seasoned - plain) * 100 / plain;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (header)
			ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the timber chain overlay");

		if (RedProof())
		{
			// No pack layer: an empty header as the pack source.
			LF_MissionConfigPackSource none = new LF_MissionConfigPackSource();
			none.SetHeader(new LF_MissionHeader());
			LF_ConfigService.SetPackSource(none);
		}

		ReloadChains();
		LF_BuyerDemandConfig.Reload();
		LF_MarketConfig.Reload();
		LF_ChainDef chain = LF_ChainCatalog.FindChain(CHAIN);
		LF_BuyerDemandConfig demand = LF_BuyerDemandConfig.Get();
		LF_MarketConfig market = LF_MarketConfig.Get();
		if (RedProof())
		{
			LF_ConfigService.Reset();
			ReloadChains();
			LF_BuyerDemandConfig.Reload();
			LF_MarketConfig.Reload();
		}

		ctx.NotNull(chain, "the timber_seasoned chain loads through the overlay and validates");
		if (chain)
		{
			ctx.EqualStr("", LF_ChainCatalog.Validate(chain), "the seasoned timber chain row is well formed");
			ctx.False(chain.m_bContraband, "seasoned timber is a plain good, not contraband");
			ctx.Equal(1, chain.m_aSteps.Count(), "one step: season");
			LF_ChainStepDef step = chain.FindStep(STEP);
			ctx.NotNull(step, "the season step exists");
			if (step)
			{
				ctx.EqualStr("seasoning_stack", step.m_sStationType, "the season step runs at a seasoning stack");
				ctx.Equal(FOUR_HOURS, step.m_iCureSeconds, "the stack seasons a batch for 4 hours");
				ctx.True(step.IsAging(), "the step counts real time, offline included (#5715)");
				ctx.Equal(1, step.m_aInputs.Count(), "one input");
				ctx.Equal(1, step.m_aOutputs.Count(), "one output");
				if (step.m_aInputs.Count() == 1 && step.m_aOutputs.Count() == 1)
				{
					ctx.True(LF_Utils.SamePrefab(step.m_aInputs[0].m_InputPrefab, PLANK), "the stack takes plain planks");
					ctx.True(LF_Utils.SamePrefab(step.m_aOutputs[0].m_OutputPrefab, SEASONED), "the stack gives seasoned planks");
					ctx.Equal(step.m_aInputs[0].m_iInputAmount, step.m_aOutputs[0].m_iOutputAmount, "every plank that goes in comes out seasoned");
					ctx.Equal(BATCH, step.m_aInputs[0].m_iInputAmount, "a stack takes a batch of 200 planks, a truck load worth a trip to the yard (#5726)");
				}
			}
		}

		// The timber yard buyer: it takes the seasoned plank and pays about 25 percent above the plain one.
		BaseContainerList yardRows = LF_Test_EveronMarket.TraderRows(TIMBER_BUYER);
		ctx.NotNull(yardRows, "the timber yard buyer has a price list");
		if (yardRows)
		{
			ctx.True(LF_Test_EveronMarket.TraderBuys(TIMBER_BUYER, SEASONED), "the timber yard buyer takes seasoned planks");
			int plainYard = LF_Test_EveronMarket.TraderPrice(yardRows, PLANK);
			int seasonedYard = LF_Test_EveronMarket.TraderPrice(yardRows, SEASONED);
			ctx.Equal(8, plainYard, "the plain plank still sells for 8 at the yard");
			ctx.Equal(10, seasonedYard, "the seasoned plank sells for 10 at the yard");
			int yardPct = PremiumPct(plainYard, seasonedYard);
			ctx.True(yardPct >= 20 && yardPct <= 30, string.Format("seasoned timber sells about 25 percent above plain at the yard (%1 percent)", yardPct));
		}

		// The wholesale warehouse at the dock: the same good, its own curve.
		BaseContainerList dockRows = LF_Test_EveronMarket.TraderRows(WHOLESALE);
		ctx.NotNull(dockRows, "the wholesale buyer has a price list");
		if (dockRows)
		{
			ctx.True(LF_Test_EveronMarket.TraderBuys(WHOLESALE, SEASONED), "the wholesale buyer takes seasoned planks");
			int plainDock = LF_Test_EveronMarket.TraderPrice(dockRows, PLANK);
			int seasonedDock = LF_Test_EveronMarket.TraderPrice(dockRows, SEASONED);
			ctx.Equal(6, plainDock, "the plain plank still sells for 6 at the dock");
			ctx.Equal(8, seasonedDock, "the seasoned plank sells for 8 at the dock");
		}

		ctx.NotNull(demand, "the buyer demand config loads under the pack header");
		ctx.NotNull(market, "the market config loads under the pack header");
		if (!demand || !market)
			return;

		LF_MarketGoodDef plainCurve = market.FindGood(PLANK);
		LF_MarketGoodDef curve = market.FindGood(SEASONED);
		ctx.NotNull(curve, "the market has a curve for seasoned planks");
		if (curve && plainCurve)
		{
			ctx.Equal(8, curve.m_iBase, "the wholesale base for a seasoned plank is 8");
			ctx.True(curve.m_iBase > plainCurve.m_iBase, "the seasoned base beats the plain base");
			ctx.True(curve.m_iFloor < curve.m_iBase, "the curve can fall below its base");
			ctx.Equal(plainCurve.m_iDropPerUnitPct, curve.m_iDropPerUnitPct, "it drops per unit like a plain plank");
			ctx.Equal(plainCurve.m_iRecoverPctPerHour, curve.m_iRecoverPctPerHour, "it recovers per hour like a plain plank");
		}

		LF_BuyerDemandRow plainRow;
		LF_BuyerDemandRow row;
		foreach (LF_BuyerDemandRow r : demand.m_aRows)
		{
			if (!r || r.m_sBuyer != "hardware")
				continue;

			if (LF_Utils.SamePrefab(r.m_sGood, PLANK))
				plainRow = r;
			if (LF_Utils.SamePrefab(r.m_sGood, SEASONED))
				row = r;
		}

		ctx.NotNull(row, "the hardware buyer has a demand row for seasoned planks");
		if (row && plainRow)
		{
			ctx.Equal(10, row.m_iPrice, "the hardware buyer pays 10 for a seasoned plank");
			ctx.Equal(plainRow.m_iCap, row.m_iCap, "the purse holds as many seasoned planks as plain ones");
			ctx.Equal(plainRow.m_iRefillPerHour, row.m_iRefillPerHour, "it refills at the plain rate");
			if (curve)
				ctx.True(row.m_iPrice > curve.m_iBase, "the yard premium beats the wholesale base");
		}
	}
}
