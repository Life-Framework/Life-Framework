// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_ChainAgingRealTime`: RED-OK persist/chain-aging-real-time; with the "chain_aging" section left out of the save "an aging batch set 8 hours before the restart is ready after it (expected 100, got 0)" fails. Green on --only beside LF_Test_ChainTimedRestart.
//! persist/chain-aging-real-time (#5715, D18): an aging step counts real time, server downtime included.
//! Barrel 2 of the Annex_Chains_Site runs its step as an 8-hour aging step for the test. It is loaded,
//! the store is written, the world restarts empty and the clock moves on 8 hours while the server is
//! "down"; after the real load (legacy "chainstations", then the "chain_aging" section) the output is
//! ready. The same step with aging off (the tobacco rack rule, #5519) resumes with the full 8 hours left,
//! and so does an aging batch from a save without the section. A save stamped in the future counts no
//! downtime. Unix seconds stay ints throughout.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ChainAgingRealTime : LF_Test
{
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const string SITE = "Annex_Chains_Site";
	protected static const int EIGHT_HOURS = 28800;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "persist/chain-aging-real-time";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		PureClock(ctx);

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
		int oldCure = step.m_iCureSeconds;
		bool oldAging = step.m_bAging;
		step.m_iCureSeconds = EIGHT_HOURS;

		// RedProof(): the save leaves the section out, so the downtime is not counted.
		step.m_bAging = true;
		bool omit = RedProof();
		ctx.Equal(LF_StationProgress.READY, Overnight(ctx, persistence, barrel, worker, omit, false), "an aging batch set 8 hours before the restart is ready after it");

		if (!RedProof())
			ctx.Equal(LF_StationProgress.READY, Overnight(ctx, persistence, barrel, worker, false, true), "a barrel that registers after the load ages too");

		step.m_bAging = false;
		ctx.Equal(0, Overnight(ctx, persistence, barrel, worker, false, false), "with aging off (the tobacco rack) the downtime does not count");

		step.m_bAging = true;
		if (!RedProof())
			ctx.Equal(0, Overnight(ctx, persistence, barrel, worker, true, false), "a save without the aging section counts no downtime");

		step.m_iCureSeconds = oldCure;
		step.m_bAging = oldAging;
		LF_ChainStationComponent.ResetClockSkew();
		LF_ChainAgingSavePayload.ResetStatics();
		LF_ChainStations.ApplyAll(before);
		LF_ChainSites.ClearHeat(SITE);
		LF_TestCharacterFixture.Delete(worker);
	}

	//------------------------------------------------------------------------------------------------
	//! The clock start for a restored aging batch: downtime counts, a future stamp does not hold it back.
	protected void PureClock(LF_TestContext ctx)
	{
		int now = 1800000480;
		ctx.Equal(now - EIGHT_HOURS - 600, LF_StationProgress.AgedFromUnix(now - EIGHT_HOURS, 600, now), "the clock runs from the save less the seconds it had, exact above 2^24");
		ctx.Equal(now - 600, LF_StationProgress.AgedFromUnix(now + 3600, 600, now), "a save stamped in the future counts no downtime");
		ctx.Equal(now, LF_StationProgress.AgedFromUnix(now, -5, now), "a negative restored work counts as none");
		ctx.Equal(30000, LF_StationProgress.Rescale(60000, 86400, 43200), "a 24 h step retuned to 12 h keeps its share without an int overflow");
	}

	//------------------------------------------------------------------------------------------------
	//! Loads the barrel, writes the store (without the aging section when `omitSection`), restarts the
	//! world empty, moves the clock 8 hours on and reads the store back. \return The barrel's percent.
	protected int Overnight(LF_TestContext ctx, LF_PersistenceComponent persistence, LF_ChainStationComponent barrel, IEntity worker, bool omitSection, bool late)
	{
		LF_ChainStationComponent.ResetClockSkew();
		LF_ChainStations.ApplyAll(null);
		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(worker);
		ctx.NotNull(bag, "the worker has an inventory");
		if (!bag)
			return -2;

		worker.SetOrigin(barrel.GetOwner().GetOrigin() + "0.8 0 0");
		worker.Update();
		LF_InventoryUtils.AddAmount(bag, APPLE, 4);
		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 4000), "the worker loads the barrel");
		ctx.True(barrel.IsCuring(), "the batch cures");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		if (omitSection)
		{
			array<string> omit = {LF_ChainAgingSavePayload.NAME};
			ctx.True(LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, saveContext, omit) == ESerializeResult.OK, "the store serializes without the section");
		}
		else
		{
			ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		}

		string saved = saveContext.SaveToString();

		// The server goes down: the world comes back empty, 8 hours later.
		LF_ChainStations.ApplyAll(null);
		ctx.Equal(LF_StationProgress.EMPTY, barrel.GetPercent(), "the restarted barrel is empty");
		LF_ChainStationComponent.SkipClock(EIGHT_HOURS);

		// A late station is not registered during the load; its rows wait and apply when it registers.
		if (late)
			LF_ChainStationComponent.Live().Remove(barrel.GetStationKey());

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		ctx.True(LF_PersistenceComponentSerializer.DeserializeStore(persistence, loadContext), "the store loads");
		if (late)
		{
			ctx.Equal(LF_StationProgress.EMPTY, barrel.GetPercent(), "the unregistered barrel is still empty after the load");
			LF_ChainStations.Register(barrel);
		}

		ctx.Equal(EIGHT_HOURS, barrel.GetProgress().GetNeeded(), "the batch is back with its 8-hour step");
		int percent = barrel.GetPercent();
		barrel.Import(null);
		LF_ChainStationComponent.ResetClockSkew();
		return percent;
	}
}
