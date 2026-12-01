// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_EveronJuiceAging`: with the empty-header pack source the chain overlay never loads, so `the juice_aged chain loads through the overlay and validates` fails (the trader rows are read from the prefab and stay). Batch (#5726 follow-up): the run on the old batch of 6 failed the batch assert (RED), with the tuned confs it passes.
//! #5717 (0.5.0 SC-3, D18): apple juice ferments 2 real hours in a barrel, and the aged bottle sells about 25%
//! above fresh juice at the market stall (the pack leg). The pack chain `juice_aged` has one step, `ferment` at a
//! barrel: it takes a batch of 40 apple juice (about 24 kg, a pack's load; one barrel adds about $100 an hour over
//! selling it fresh, #5726) and, 7200 s later with no work, hands back 40 aged juice. The step is an aging
//! step (#5715): its clock counts server downtime too. The stall trader pays $18 for a fresh bottle and $23 for an
//! aged one (+28 percent, the nearest whole dollar to the +25 percent of D18 is 22.5).
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronJuiceAging : LF_Test
{
	static const ResourceName OVERLAY = "{B4792C8D2140A84E}Configs/Chains/LF_Chain_Juice_Everon1989.conf";
	static const ResourceName TRADER = "{3A9F6E21C47D8B71}Prefabs/Trader/LF_UniversalTrader_Everon1989.et";
	static const ResourceName JUICE = "{1DBD99E6347DE1AD}Prefabs/Items/Drinks/AppleJuice.et";
	static const ResourceName AGED = "{5C2A7E94B1D03F68}Prefabs/Items/Drinks/LF_AppleJuiceAged.et";
	static const string CHAIN = "juice_aged";
	static const string STEP = "ferment";
	static const int TWO_HOURS = 7200;
	static const int BATCH = 40;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/juice-aging";
	}

	//------------------------------------------------------------------------------------------------
	protected void ReloadChains()
	{
		LF_ResourceChainCatalog.Reload();
		LF_ChainCatalog.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (header)
			ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the juice chain overlay");

		if (RedProof())
		{
			// No pack layer: an empty header as the pack source.
			LF_MissionConfigPackSource none = new LF_MissionConfigPackSource();
			none.SetHeader(new LF_MissionHeader());
			LF_ConfigService.SetPackSource(none);
		}

		ReloadChains();
		LF_ChainDef chain = LF_ChainCatalog.FindChain(CHAIN);
		if (RedProof())
		{
			LF_ConfigService.Reset();
			ReloadChains();
		}

		ctx.NotNull(chain, "the juice_aged chain loads through the overlay and validates");
		if (chain)
		{
			ctx.EqualStr("", LF_ChainCatalog.Validate(chain), "the aged juice chain row is well formed");
			ctx.False(chain.m_bContraband, "aged juice is a plain drink, not contraband");
			ctx.Equal(1, chain.m_aSteps.Count(), "one step: ferment");
			LF_ChainStepDef step = chain.FindStep(STEP);
			ctx.NotNull(step, "the ferment step exists");
			if (step)
			{
				ctx.EqualStr("barrel", step.m_sStationType, "the ferment step runs at a barrel");
				ctx.Equal(TWO_HOURS, step.m_iCureSeconds, "the barrel ferments a batch for 2 hours");
				ctx.True(step.IsAging(), "the step counts real time, offline included (#5715)");
				ctx.Equal(1, step.m_aInputs.Count(), "one input");
				ctx.Equal(1, step.m_aOutputs.Count(), "one output");
				if (step.m_aInputs.Count() == 1 && step.m_aOutputs.Count() == 1)
				{
					ctx.True(LF_Utils.SamePrefab(step.m_aInputs[0].m_InputPrefab, JUICE), "the barrel takes fresh apple juice");
					ctx.True(LF_Utils.SamePrefab(step.m_aOutputs[0].m_OutputPrefab, AGED), "the barrel gives aged apple juice");
					ctx.Equal(step.m_aInputs[0].m_iInputAmount, step.m_aOutputs[0].m_iOutputAmount, "every bottle that goes in comes out aged");
					ctx.Equal(BATCH, step.m_aInputs[0].m_iInputAmount, "a barrel takes a batch of 40 bottles, worth a trip to the orchard (#5726)");
				}
			}
		}

		// The stall trader: it takes the aged bottle and pays about 25 percent above the fresh one.
		BaseContainerList rows = LF_Test_EveronMarket.TraderRows(TRADER);
		ctx.NotNull(rows, "the pack trader has a price list");
		if (!rows)
			return;

		ctx.True(LF_Test_EveronMarket.TraderBuys(TRADER, JUICE), "the pack trader takes fresh apple juice");
		ctx.True(LF_Test_EveronMarket.TraderBuys(TRADER, AGED), "the pack trader takes aged apple juice");
		int fresh = LF_Test_EveronMarket.TraderPrice(rows, JUICE);
		int aged = LF_Test_EveronMarket.TraderPrice(rows, AGED);
		ctx.Equal(18, fresh, "the fresh bottle still sells for 18");
		ctx.Equal(23, aged, "the aged bottle sells for 23");
		if (fresh > 0)
		{
			int premium = (aged - fresh) * 100 / fresh;
			ctx.True(premium >= 20 && premium <= 30, string.Format("aged juice sells about 25 percent above fresh (%1 percent)", premium));
		}
	}
}
