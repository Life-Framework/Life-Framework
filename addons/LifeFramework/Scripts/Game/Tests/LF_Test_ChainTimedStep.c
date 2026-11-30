// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_ChainTimedStep,LF_Test_ChainTimedRestart`: RED-OK chains/timed-step; with the clock never read at the cure "the batch is ready after its time (expected 100, got 99)" and "the bus hears ready once (expected 1, got 0)" fail. Green on --only.
//! chains/timed-step (#5519): a step with m_iCureSeconds is timed. Barrel 1 of the Annex_Chains_Site runs
//! the cider press step with a 1800 s cure set for the test: the load takes the apples and starts the
//! clock, Work is refused, one second short of the cure the batch is not ready and a collect is refused,
//! at the cure it is ready, the bus hears "ready" once, and the collect gives the juice. The WORK row
//! shows the minutes left. With the cure back at 0 the barrel is a hands-on step again.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ChainTimedStep : LF_Test
{
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const ResourceName JUICE = "{1DBD99E6347DE1AD}Prefabs/Items/Drinks/AppleJuice.et";
	protected static const string SITE = "Annex_Chains_Site";
	protected static const int CURE = 1800;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "chains/timed-step";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ChainStationComponent barrel = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_1);
		ctx.NotNull(barrel, "barrel 1 of the site is registered");
		LF_ChainStepDef step;
		if (barrel)
			step = LF_ChainCatalog.FindStep(barrel.GetChainId(), barrel.GetStepId());

		ctx.NotNull(step, "the barrel's step exists");
		if (!step)
			return;

		ctx.False(step.IsTimed(), "the cider press is a hands-on step in config");
		IEntity worker = LF_TestCharacterFixture.Spawn(ctx);
		if (!worker)
			return;

		LF_TestChainStepRecorder recorder = new LF_TestChainStepRecorder();
		LF_EventBus.Subscribe(LF_OnChainStep, recorder);
		barrel.Import(null);
		step.m_iCureSeconds = CURE;

		Cure(ctx, barrel, worker, recorder);

		step.m_iCureSeconds = 0;
		ctx.False(barrel.IsTimedStep(), "with the cure back at 0 the barrel is a hands-on step");

		LF_EventBus.Unsubscribe(LF_OnChainStep, recorder);
		barrel.Import(null);
		LF_ChainSites.ClearHeat(SITE);
		LF_TestCharacterFixture.Delete(worker);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cure(LF_TestContext ctx, LF_ChainStationComponent barrel, IEntity worker, LF_TestChainStepRecorder recorder)
	{
		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(worker);
		ctx.NotNull(bag, "the worker has an inventory");
		if (!bag)
			return;

		worker.SetOrigin(barrel.GetOwner().GetOrigin() + "0.8 0 0");
		worker.Update();
		LF_InventoryUtils.AddAmount(bag, APPLE, 4);
		int juiceBefore = LF_InventoryUtils.GetAmount(bag, JUICE);

		ctx.True(barrel.IsTimedStep(), "the barrel's step is timed");
		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 3000), "the worker loads the barrel");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(bag, APPLE), "the load took the apples");
		int from = barrel.GetCureFromUnix();
		ctx.True(from > 0, "the load starts the clock");
		ctx.Equal(CURE, barrel.GetProgress().GetNeeded(), "the batch needs the cure's seconds");
		ctx.True(barrel.IsCuring(), "the batch cures");

		ctx.Equal(LF_EChainStation.WRONG_STATE, barrel.ServerWork(worker, 3002), "a timed batch takes no work");
		ctx.Equal(0, barrel.GetProgress().GetWork(), "the refused work adds nothing");
		ctx.Equal(30, barrel.CureMinutesLeft(), "the row shows 30 minutes left");

		ctx.False(barrel.ServerSettleCure(from + CURE / 2), "half the cure does not finish it");
		ctx.Equal(50, barrel.GetPercent(), "half way is 50 percent");
		ctx.Equal(15, barrel.CureMinutesLeft(), "the row shows 15 minutes left");
		ctx.Equal(CURE / 2, barrel.CureSecondsLeft(from + CURE / 2), "900 seconds are left");

		ctx.False(barrel.ServerSettleCure(from + CURE - 1), "one second short it is not ready");
		ctx.True(barrel.GetPercent() < LF_StationProgress.READY, "one second short the batch is not ready");
		ctx.Equal(LF_EChainStation.WRONG_STATE, barrel.ServerCollect(worker, 3004), "a curing batch cannot be collected");
		ctx.Equal(juiceBefore, LF_InventoryUtils.GetAmount(bag, JUICE), "and gives nothing");

		int readyBefore = recorder.CountKind("ready");
		// RedProof(): the clock is never read at the cure, so the batch stays curing.
		if (!RedProof())
			ctx.True(barrel.ServerSettleCure(from + CURE), "at the cure the batch is ready");

		ctx.Equal(LF_StationProgress.READY, barrel.GetPercent(), "the batch is ready after its time");
		ctx.False(barrel.IsCuring(), "a ready batch no longer cures");
		ctx.Equal(readyBefore + 1, recorder.CountKind("ready"), "the bus hears ready once");
		ctx.False(barrel.ServerSettleCure(from + CURE + 10), "a later clock read changes nothing");
		ctx.Equal(readyBefore + 1, recorder.CountKind("ready"), "and is not heard twice");

		ctx.Equal(LF_EChainStation.OK, barrel.ServerCollect(worker, 3006), "the worker collects the ready batch");
		ctx.True(LF_InventoryUtils.GetAmount(bag, JUICE) > juiceBefore, "the collect gives the juice");
		ctx.Equal(LF_StationProgress.EMPTY, barrel.GetPercent(), "the collect empties the barrel");
		ctx.Equal(0, barrel.GetCureFromUnix(), "the clock stops with the collect");
	}
}

//------------------------------------------------------------------------------------------------
//! Counts LF_OnChainStep events by kind for the timed-step tests.
class LF_TestChainStepRecorder : LF_EventSubscriber
{
	ref array<string> m_aKinds = new array<string>();

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnChainStep step = LF_OnChainStep.Cast(busEvent);
		if (step)
			m_aKinds.Insert(step.m_sKind);

		return true;
	}

	int CountKind(string kind)
	{
		int count = 0;
		foreach (string seen : m_aKinds)
		{
			if (seen == kind)
				count++;
		}

		return count;
	}
}
