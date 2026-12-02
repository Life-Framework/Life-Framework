// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_EveronMoonshineAging`: with the empty-header pack source the overlays never load, so `the moonshine_aged chain loads through the overlay and validates` and the 100 price fail. Restart leg: `wt e2e slice-5716`, the batch set in pass 1 is further along in pass 2. Batch (#5726 follow-up): 64 since the barrel loads from a backed-up vehicle; the run on the old batch of 6 failed the batch assert (RED), with the tuned confs it passes.
//! #5716 (0.5.0 SC-2, D18): moonshine ages 8 real hours in a barrel, and aged moonshine sells about 25% above
//! unaged at its buyers (the pack leg). The pack chain `moonshine_aged` has one step, `age` at a barrel: it takes
//! 64 moonshine bottles (a car trunk: the barrel loads from a vehicle backed up to it, LF_ChainLoad; one barrel adds
//! about $100 an hour clean over selling them plain, #5726) and, 28800 s later with no work, hands back 64 aged bottles. The step is an aging step
//! (#5715): its clock counts server downtime too. The buyer pays $100 for an aged bottle against $80 for a
//! plain one (+25%). Restart leg (`wt e2e`): pass 1 leaves a batch in the aging barrel of the debug annex; after
//! the reload the batch is further along than the seconds it had at the save, because the downtime counts.
[LF_TestInfo(LF_TestTier.PERSISTENCE, pack: true)]
class LF_Test_EveronMoonshineAging : LF_Test
{
	static const ResourceName OVERLAY = "{D8054EF981CF8E1D}Configs/Chains/LF_Chain_Moonshine_Everon1989.conf";
	static const ResourceName MOONSHINE = "{5280F09CEB005042}Prefabs/Items/Drinks/Moonshine.et";
	static const ResourceName AGED = "{5B8E2618D680654C}Prefabs/Items/Contraband/LF_MoonshineAged.et";
	static const string CHAIN = "moonshine_aged";
	static const string STEP = "age";
	static const string E2E_BARREL = "Annex_Chains_Aging_Barrel";
	static const int EIGHT_HOURS = 28800;
	static const int BATCH = 64;
	static const int E2E_WORK = 600;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/moonshine-aging";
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
#ifdef LF_E2E_LOAD_BOOT
		CheckAfterRestart(ctx);
		return;
#endif

		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (header)
		{
			ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the moonshine chain overlay");
			ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(LF_Test_EveronDirtyMoney.PRICES_OVERLAY) != -1, "the header lists the buyer price overlay");
		}

		if (RedProof())
		{
			// No pack layer: an empty header as the pack source.
			LF_MissionConfigPackSource none = new LF_MissionConfigPackSource();
			none.SetHeader(new LF_MissionHeader());
			LF_ConfigService.SetPackSource(none);
		}

		ReloadChains();
		LF_BuyerPrices.ResetStatics();
		LF_ChainDef chain = LF_ChainCatalog.FindChain(CHAIN);
		int unaged = LF_BuyerPrices.PriceOf(MOONSHINE);
		int aged = LF_BuyerPrices.PriceOf(AGED);
		if (RedProof())
		{
			LF_ConfigService.Reset();
			ReloadChains();
			LF_BuyerPrices.ResetStatics();
		}

		ctx.NotNull(chain, "the moonshine_aged chain loads through the overlay and validates");
		if (chain)
		{
			ctx.EqualStr("", LF_ChainCatalog.Validate(chain), "the aged moonshine chain row is well formed");
			ctx.True(chain.m_bContraband, "aged moonshine is contraband like the plain bottle");
			ctx.Equal(1, chain.m_aSteps.Count(), "one step: age");
			LF_ChainStepDef step = chain.FindStep(STEP);
			ctx.NotNull(step, "the age step exists");
			if (step)
			{
				ctx.EqualStr("barrel", step.m_sStationType, "the age step runs at a barrel");
				ctx.Equal(EIGHT_HOURS, step.m_iCureSeconds, "the barrel ages a batch for 8 hours");
				ctx.True(step.IsAging(), "the step counts real time, offline included (#5715)");
				ctx.Equal(1, step.m_aInputs.Count(), "one input");
				ctx.Equal(1, step.m_aOutputs.Count(), "one output");
				if (step.m_aInputs.Count() == 1 && step.m_aOutputs.Count() == 1)
				{
					ctx.True(LF_Utils.SamePrefab(step.m_aInputs[0].m_InputPrefab, MOONSHINE), "the barrel takes plain moonshine");
					ctx.True(LF_Utils.SamePrefab(step.m_aOutputs[0].m_OutputPrefab, AGED), "the barrel gives aged moonshine");
					ctx.Equal(step.m_aInputs[0].m_iInputAmount, step.m_aOutputs[0].m_iOutputAmount, "every bottle that goes in comes out aged");
					ctx.Equal(BATCH, step.m_aInputs[0].m_iInputAmount, "a barrel takes a batch of 64 bottles, a trunk load worth a trip to the still barn (#5726)");
				}
			}
		}

		ctx.Equal(80, unaged, "the plain bottle still sells for 80");
		ctx.Equal(100, aged, "the aged bottle sells for 100");
		if (unaged > 0)
		{
			int premium = (aged - unaged) * 100 / unaged;
			ctx.True(premium >= 20 && premium <= 30, string.Format("aged moonshine sells about 25 percent above plain (%1 percent)", premium));
		}

		// Restart leg: the aging barrel of the annex holds a batch with 600 s on its clock, left in the world
		// for the shutdown save of `wt e2e` pass 1.
		LF_ChainStationComponent barrel = LF_ChainStations.Find(E2E_BARREL);
		ctx.NotNull(barrel, "the annex aging barrel is placed");
		if (barrel && chain)
		{
			LF_ChainStationRow row = new LF_ChainStationRow();
			row.m_sStationKey = E2E_BARREL;
			row.m_sChainId = CHAIN;
			row.m_sStepId = STEP;
			row.m_iWork = E2E_WORK;
			row.m_iNeeded = EIGHT_HOURS;
			barrel.Import(row);
			ctx.True(barrel.IsCuring(), "the aging barrel holds a curing batch");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Pass 2 of `wt e2e`: the batch is back and the downtime counts.
	protected void CheckAfterRestart(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSection(LF_ChainAgingSavePayload.NAME))
			return;

		LF_ChainStationComponent barrel = LF_ChainStations.Find(E2E_BARREL);
		ctx.NotNull(barrel, "the annex aging barrel is placed after the restart");
		if (!barrel)
			return;

		ctx.True(barrel.IsCuring(), "the aging batch survives the restart");
		ctx.Equal(EIGHT_HOURS, barrel.GetProgress().GetNeeded(), "the batch is back with its 8-hour step");
		int passed;
		if (barrel.GetCureFromUnix() > 0)
			passed = LF_ChainStationComponent.NowUnix() - barrel.GetCureFromUnix();

		// 600 s at the save, plus the seconds the server was down (a boot takes far more than 10 s).
		ctx.True(passed >= E2E_WORK + 10, string.Format("the batch is further along after the restart (%1 s, it had %2 s at the save)", passed, E2E_WORK));
		ctx.True(passed < EIGHT_HOURS, "and not yet ready");
	}
}
