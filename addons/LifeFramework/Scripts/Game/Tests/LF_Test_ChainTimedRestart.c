// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_ChainTimedStep,LF_Test_ChainTimedRestart`: RED-OK persist/chain-timed-restart; with the chainstations payload unread "after the load 600 s have passed (expected 600, got 0)" and "the restored batch is ready (expected 100, got -1)" fail. Green on --only.
//! persist/chain-timed-restart (#5519): a curing batch rides the real save path (the "chainstations"
//! payload, keyed by station key). Barrel 2 of the Annex_Chains_Site runs its step with a 1800 s cure set
//! for the test, is loaded and 600 s into the cure when the store is written. A restart empties it; after
//! the payload is read the batch is back with 600 s passed and about 1200 s left, still curing, and it is
//! ready once the remaining 1200 s have passed on the new clock (not before). A row saved while the step
//! was hands-on (3 of 6 Work) restores as the same share of the cure, and a finished one stays finished.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ChainTimedRestart : LF_Test
{
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const string SITE = "Annex_Chains_Site";
	protected static const int CURE = 1800;
	protected static const int PASSED = 600;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "persist/chain-timed-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		LF_ChainStationComponent barrel = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_2);
		ctx.NotNull(barrel, "barrel 2 of the site is registered");
		LF_ChainStepDef step;
		if (barrel)
			step = LF_ChainCatalog.FindStep(barrel.GetChainId(), barrel.GetStepId());

		ctx.NotNull(step, "the barrel's step exists");
		if (!persistence || !step)
			return;

		IEntity worker = LF_TestCharacterFixture.Spawn(ctx);
		if (!worker)
			return;

		array<ref LF_ChainStationRow> before = LF_ChainStations.ExportAll();
		LF_ChainStations.ApplyAll(null);
		step.m_iCureSeconds = CURE;

		RoundTrip(ctx, persistence, barrel, worker);
		OlderRows(ctx, barrel);

		step.m_iCureSeconds = 0;
		LF_ChainStations.ApplyAll(before);
		LF_ChainSites.ClearHeat(SITE);
		LF_TestCharacterFixture.Delete(worker);
	}

	//------------------------------------------------------------------------------------------------
	protected void RoundTrip(LF_TestContext ctx, LF_PersistenceComponent persistence, LF_ChainStationComponent barrel, IEntity worker)
	{
		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(worker);
		ctx.NotNull(bag, "the worker has an inventory");
		if (!bag)
			return;

		worker.SetOrigin(barrel.GetOwner().GetOrigin() + "0.8 0 0");
		worker.Update();
		LF_InventoryUtils.AddAmount(bag, APPLE, 4);
		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 4000), "the worker loads the barrel");
		int from = barrel.GetCureFromUnix();
		ctx.True(from > 0, "the load starts the clock");

		// 600 s of the cure pass before the save.
		barrel.ServerSettleCure(from + PASSED);
		ctx.Equal(PASSED, barrel.GetProgress().GetWork(), "600 s have passed before the save");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_TestAnnex.CHAINS_BARREL_2), "the save carries the curing batch under the station key");

		// A restart: the world comes back with empty stations and no clock.
		LF_ChainStations.ApplyAll(null);
		ctx.Equal(LF_StationProgress.EMPTY, barrel.GetPercent(), "the restarted barrel is empty");
		ctx.Equal(0, barrel.GetCureFromUnix(), "and has no clock");

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		int version;
		loadContext.ReadValue("version", version);
		// RedProof(): the payload is not read, so nothing comes back.
		if (!RedProof())
			LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "chainstations");

		ctx.Equal(PASSED, barrel.GetProgress().GetWork(), "after the load 600 s have passed");
		ctx.Equal(CURE, barrel.GetProgress().GetNeeded(), "of the same 1800 s cure");
		ctx.True(barrel.IsCuring(), "the restored batch cures again");
		int now = LF_ChainStationComponent.NowUnix();
		int left = barrel.CureSecondsLeft(now);
		ctx.True(left >= CURE - PASSED - 2 && left <= CURE - PASSED, string.Format("about 1200 s are left (%1)", left));
		ctx.Equal(20, barrel.CureMinutesLeft(), "the row shows 20 minutes left");

		int restartedFrom = barrel.GetCureFromUnix();
		ctx.False(barrel.ServerSettleCure(restartedFrom + CURE - 1), "one second short of the rest it is not ready");
		ctx.True(barrel.ServerSettleCure(restartedFrom + CURE), "once the remaining 1200 s pass it is ready");
		ctx.Equal(LF_StationProgress.READY, barrel.GetPercent(), "the restored batch is ready");
		barrel.Import(null);
	}

	//------------------------------------------------------------------------------------------------
	protected void OlderRows(LF_TestContext ctx, LF_ChainStationComponent barrel)
	{
		LF_ChainStationRow half = new LF_ChainStationRow();
		half.m_sStationKey = barrel.GetStationKey();
		half.m_sChainId = barrel.GetChainId();
		half.m_sStepId = barrel.GetStepId();
		half.m_iWork = 3;
		half.m_iNeeded = 6;
		barrel.Import(half);
		ctx.Equal(CURE / 2, barrel.GetProgress().GetWork(), "a row saved at 3 of 6 Work restores half the cure");
		ctx.Equal(CURE, barrel.GetProgress().GetNeeded(), "against the cure's seconds");
		ctx.True(barrel.IsCuring(), "and cures on from there");

		LF_ChainStationRow done = half.Copy();
		done.m_iWork = 6;
		barrel.Import(done);
		ctx.Equal(LF_StationProgress.READY, barrel.GetPercent(), "a finished hands-on row stays finished");
		ctx.False(barrel.IsCuring(), "and has no clock");
		barrel.Import(null);
	}
}
