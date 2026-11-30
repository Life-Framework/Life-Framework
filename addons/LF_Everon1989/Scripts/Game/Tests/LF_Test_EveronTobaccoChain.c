// red-proof: 2026-11-30 `test --no-build --red LF_Test_EveronTobaccoChain` RED-OK everon/tobacco-chain (fails with the hook on, 4 assertions): with an empty header as the pack source the overlay is not read, so `the tobacco chain loads through the overlay and validates` fails; with the pack it is green. #5611 (2026-11-30): `--only` with 900 s pinned on the 1800 s data failed `the rack dries a load in 900 s (#5611) (expected 900, got 1800)`; green on the new data.
//! #5269 (0.4.0 SO-9): the pack's untaxed-tobacco chain, read through its overlay under the Everon 1989 header
//! (the pack leg). The chain validates in LF_ChainCatalog; step 1 dries 8 green leaves into 8 dried leaves at the
//! drying rack in 15 minutes with no work (#5519, a timed step; #5611 cut it from 30); step 2 rolls 4 dried leaves into 1 cigarette carton at the hideout press (HO-6); the chain is
//! contraband. Then one load runs through a rack and a press-step station and counts one carton per 4 dried
//! leaves. The press-step station is a second rack set to the press step, so the HO-6 holder gate (its own
//! test) does not refuse the test character. Deletes what it spawns.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronTobaccoChain : LF_Test
{
	static const ResourceName OVERLAY = "{4E8B2D71C6A9F503}Configs/Chains/LF_Chain_Tobacco_Everon1989.conf";
	static const ResourceName LEAF = "{5C0E83B71D49A26F}Prefabs/Items/Contraband/LF_TobaccoLeaf.et";
	static const ResourceName DRIED = "{9A2D7F4E1B65C380}Prefabs/Items/Contraband/LF_TobaccoLeafDried.et";
	static const ResourceName CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
	static const ResourceName RACK = "{58C1E9A07D3B4F26}Prefabs/Chains/LF_DryingRack.et";
	static const ResourceName PRESS = "{86E0A6D3358E7CA6}Prefabs/Hideouts/StillBarnPress.et";
	static const string CHAIN = "tobacco";
	static const string SITE = "test-tobacco-chain";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/tobacco-chain";
	}

	//------------------------------------------------------------------------------------------------
	//! Rebuilds the chain catalog from the core config and the pack overlays.
	protected void ReloadChains()
	{
		LF_ResourceChainCatalog.Reload();
		LF_ChainCatalog.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckStep(LF_TestContext ctx, LF_ChainStepDef step, string stepId, string stationType, ResourceName input, int inAmount, ResourceName output, int outAmount)
	{
		ctx.NotNull(step, "step " + stepId + " is listed");
		if (!step)
			return;

		ctx.EqualStr(stepId, step.m_sStepId, "step id " + stepId);
		ctx.EqualStr(stationType, step.m_sStationType, stepId + " runs at a " + stationType);
		ctx.Equal(1, step.m_aInputs.Count(), stepId + " takes one input");
		ctx.Equal(1, step.m_aOutputs.Count(), stepId + " makes one output");
		if (step.m_aInputs.Count() != 1 || step.m_aOutputs.Count() != 1)
			return;

		ctx.True(LF_Utils.SamePrefab(step.m_aInputs[0].m_InputPrefab, input), stepId + " eats " + input);
		ctx.Equal(inAmount, step.m_aInputs[0].m_iInputAmount, stepId + " input amount");
		ctx.True(LF_Utils.SamePrefab(step.m_aOutputs[0].m_OutputPrefab, output), stepId + " makes " + output);
		ctx.Equal(outAmount, step.m_aOutputs[0].m_iOutputAmount, stepId + " output amount");
	}

	//------------------------------------------------------------------------------------------------
	//! Loads, works to ready and collects one batch. \return The time after the last tick.
	protected float RunBatch(LF_TestContext ctx, LF_ChainStationComponent station, IEntity worker, int work, float now, string label)
	{
		ctx.Equal(LF_EChainStation.OK, station.ServerLoad(worker, now), label + ": the worker loads");
		for (int i = 0; i < work; i++)
		{
			now += 2;
			station.ServerWork(worker, now);
		}

		ctx.Equal(LF_StationProgress.READY, station.GetPercent(), label + ": the batch is ready after its work");
		ctx.Equal(LF_EChainStation.OK, station.ServerCollect(worker, now), label + ": the worker collects");
		return now + 2;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (header)
			ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the tobacco chain overlay");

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

		ctx.NotNull(chain, "the tobacco chain loads through the overlay and validates");
		if (!chain)
			return;

		ctx.EqualStr("", LF_ChainCatalog.Validate(chain), "the tobacco chain row is well formed");
		ctx.True(chain.m_bContraband, "the tobacco chain is contraband");
		ctx.Equal(2, chain.m_aSteps.Count(), "dry, then press");
		if (chain.m_aSteps.Count() != 2)
			return;

		LF_ChainStepDef dry = chain.m_aSteps[0];
		LF_ChainStepDef press = chain.m_aSteps[1];
		CheckStep(ctx, dry, "dry", "drying_rack", LEAF, 8, DRIED, 8);
		CheckStep(ctx, press, "press", "hideout_press", DRIED, 4, CARTON, 1);
		if (ctx.FailureCount() > 0)
			return;

		// The placed rack and the HO-6 press point at these two steps.
		IEntity pressProp = LF_Utils.SpawnEntityPrefab(PRESS, "0 0 0");
		ctx.NotNull(pressProp, "the hideout press spawns");
		if (pressProp)
		{
			LF_ChainStationComponent pressStation = LF_ChainStationComponent.Cast(pressProp.FindComponent(LF_ChainStationComponent));
			ctx.True(pressStation && pressStation.GetChainId() == CHAIN && pressStation.GetStepId() == "press", "the hideout press runs tobacco/press");
			ctx.True(pressProp.FindComponent(LF_HideoutMachineComponent) != null, "the hideout press is a hideout machine");
			LF_TestCharacterFixture.Delete(pressProp);
		}

		IEntity rackProp = LF_Utils.SpawnEntityPrefab(RACK, "0 0 0");
		IEntity pressBench = LF_Utils.SpawnEntityPrefab(RACK, "3 0 0");
		IEntity worker = LF_TestCharacterFixture.Spawn(ctx);
		if (!rackProp || !pressBench || !worker)
		{
			ctx.True(false, "the rack, the press bench and the worker spawn");
			LF_TestCharacterFixture.Delete(rackProp);
			LF_TestCharacterFixture.Delete(pressBench);
			LF_TestCharacterFixture.Delete(worker);
			return;
		}

		LF_ChainStationComponent rack = LF_ChainStationComponent.Cast(rackProp.FindComponent(LF_ChainStationComponent));
		LF_ChainStationComponent bench = LF_ChainStationComponent.Cast(pressBench.FindComponent(LF_ChainStationComponent));
		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(worker);
		// Eight leaves do not fit a bare jacket: the worker wears a backpack, as a grower would.
		IEntity backpack;
		if (bag)
			backpack = LF_Utils.SpawnEntityPrefab(LF_TestVaultDrillFixture.PACK_PREFAB, worker.GetOrigin());
		if (backpack && !bag.TryInsertItem(backpack, EStoragePurpose.PURPOSE_LOADOUT_PROXY))
			ctx.True(false, "the worker wears the backpack");

		if (rack && bench && bag)
		{
			rack.Configure("test-tobacco-rack", SITE, CHAIN, "dry");
			bench.Configure("test-tobacco-press", SITE, CHAIN, "press");

			LF_InventoryUtils.AddAmount(bag, LEAF, 8);
			ctx.Equal(8, LF_InventoryUtils.GetAmount(bag, LEAF), "the worker carries 8 green leaves");

			// #5519, #5611: the leaves dry 15 minutes on the rack with no work; the clock is read at the cure.
			ctx.Equal(900, dry.m_iCureSeconds, "the rack dries a load in 900 s (#5611)");
			worker.SetOrigin(rackProp.GetOrigin() + "0.8 0 0");
			float now = 5000;
			ctx.Equal(LF_EChainStation.OK, rack.ServerLoad(worker, now), "rack: the worker loads");
			ctx.Equal(LF_EChainStation.WRONG_STATE, rack.ServerWork(worker, now + 2), "rack: drying takes no work");
			int from = rack.GetCureFromUnix();
			ctx.False(rack.ServerSettleCure(from + dry.m_iCureSeconds - 1), "rack: not dry one second short");
			ctx.True(rack.ServerSettleCure(from + dry.m_iCureSeconds), "rack: dry after 15 minutes");
			ctx.Equal(LF_EChainStation.OK, rack.ServerCollect(worker, now + 4), "rack: the worker collects");
			now += 6;
			ctx.Equal(0, LF_InventoryUtils.GetAmount(bag, LEAF), "the rack took the 8 green leaves");
			ctx.Equal(8, LF_InventoryUtils.GetAmount(bag, DRIED), "8 dried leaves come off the rack");

			worker.SetOrigin(pressBench.GetOrigin() + "0.8 0 0");
			now = RunBatch(ctx, bench, worker, press.m_iWork, now, "press 1");
			now = RunBatch(ctx, bench, worker, press.m_iWork, now, "press 2");
			ctx.Equal(0, LF_InventoryUtils.GetAmount(bag, DRIED), "the press took all 8 dried leaves");
			ctx.Equal(2, LF_InventoryUtils.GetAmount(bag, CARTON), "one carton per 4 dried leaves: 2 cartons");
		}
		else
		{
			ctx.True(false, "the stations and the worker's inventory resolve");
		}

		LF_ChainSites.ClearHeat(SITE);
		LF_TestCharacterFixture.Delete(rackProp);
		LF_TestCharacterFixture.Delete(pressBench);
		LF_TestCharacterFixture.Delete(worker);
	}
}
