// red-proof: 2026-12-01 `toolscli test --no-build --red LF_Test_ChainLoadFromVehicle`: RED PROOF OK; RedProof() leaves the step
// unaged (the old pockets-only load), so "the barrel loads from the worker and the backed-up car" and "the car gave only the
// rest of the batch (expected 1, got 4)" fail. Green with --only.
//! chains/load-from-vehicle (#5726 follow-up): an aging station loads a batch bigger than one player carries. Barrel 2 of
//! the annex runs its 4-apple step as a 2-hour aging step for the test. The worker's own apples go first and a car backed up to
//! the barrel tops up the rest, all or none; a car parked 8 m off, a locked car and a step that does not age give nothing
//! and move nothing. Goods crates in the trunk count as their pieces: two 8-plank crates feed a 12-plank batch and leave
//! the 4 left over loose in the trunk, so nothing is dropped or made twice; a crate on the shoulder plus the trunk loads
//! too, and the finished batch is collected into the backed-up car.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ChainLoadFromVehicle : LF_Test
{
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const ResourceName PLANK = "{45D1B36F99DD2FC3}Prefabs/Resources/WoodCutting/WoodPlank.et";
	protected static const ResourceName PLANK_CRATE = "{FD97763E5E2FA8D9}Prefabs/Items/Haul/LF_PlankCrate.et";
	protected static const string SITE = "Annex_Chains_Site";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "chains/load-from-vehicle";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		PureSplit(ctx);

		LF_ChainStationComponent barrel = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_2);
		ctx.NotNull(barrel, "barrel 2 of the site is registered");
		LF_ChainStepDef step;
		if (barrel)
			step = LF_ChainCatalog.FindStep(barrel.GetChainId(), barrel.GetStepId());

		ctx.NotNull(step, "the barrel's step exists");
		if (!step || step.m_aInputs.Count() != 1)
			return;

		IEntity worker = LF_TestCharacterFixture.Spawn(ctx);
		if (!worker)
			return;

		array<ref LF_ChainStationRow> before = LF_ChainStations.ExportAll();
		LF_ChainStations.ApplyAll(null);
		bool oldAging = step.m_bAging;
		int oldCure = step.m_iCureSeconds;
		step.m_iCureSeconds = 7200;
		ResourceName oldInput = step.m_aInputs[0].m_InputPrefab;
		int oldAmount = step.m_aInputs[0].m_iInputAmount;
		worker.SetOrigin(barrel.GetOwner().GetOrigin() + "0.8 0 0");
		worker.Update();

		ctx.True(LF_ChainLoad.VehicleAt(barrel.GetOwner()) == null, "fixture: no vehicle is backed up to the barrel");
		Apples(ctx, barrel, step, worker);
		Crates(ctx, barrel, step, worker);

		step.m_bAging = oldAging;
		step.m_iCureSeconds = oldCure;
		step.m_aInputs[0].m_InputPrefab = oldInput;
		step.m_aInputs[0].m_iInputAmount = oldAmount;
		barrel.Import(null);
		LF_ChainStations.ApplyAll(before);
		LF_ChainSites.ClearHeat(SITE);
		LF_TestCharacterFixture.Delete(worker);
	}

	//------------------------------------------------------------------------------------------------
	protected void PureSplit(LF_TestContext ctx)
	{
		LF_ProcessingInput input = new LF_ProcessingInput();
		input.m_InputPrefab = APPLE;
		input.m_iInputAmount = 10;
		array<ref LF_ProcessingInput> inputs = {input};
		array<int> fromOwn = {};
		array<int> fromTrunk = {};
		array<int> three = {3};
		array<int> nine = {9};
		array<int> six = {6};
		array<int> twelve = {12};
		array<int> none = {};
		array<int> zero = {0};
		ctx.True(LF_ChainLoad.Split(three, nine, inputs, fromOwn, fromTrunk), "3 carried and 9 in the trunk cover 10");
		ctx.True(fromOwn.Count() == 1 && fromOwn[0] == 3 && fromTrunk[0] == 7, "the worker's 3 go first, the trunk gives the other 7");
		ctx.True(LF_ChainLoad.Split(twelve, none, inputs, fromOwn, fromTrunk) && fromOwn[0] == 10 && fromTrunk[0] == 0, "a worker who carries the batch takes nothing from a trunk");
		ctx.False(LF_ChainLoad.Split(three, six, inputs, fromOwn, fromTrunk), "3 and 6 fall short of 10");
		ctx.Equal(0, LF_ChainLoad.WithAmounts(inputs, zero).Count(), "a share of 0 is no row");
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns \p prefab facing +Z with its rear face \p gap metres in front of \p station.
	protected IEntity SpawnBackedUp(ResourceName prefab, IEntity station, float gap)
	{
		IEntity car = LF_Utils.SpawnEntityPrefab(prefab, station.GetOrigin() + Vector(0, 0.2, gap + 8));
		if (!car)
			return null;

		vector mins, maxs;
		car.GetBounds(mins, maxs);
		vector transform[4];
		car.GetWorldTransform(transform);
		transform[3] = station.GetOrigin() + Vector(0, 0.2, gap - mins[2]);
		car.SetWorldTransform(transform);
		car.Update();
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		return car;
	}

	//------------------------------------------------------------------------------------------------
	protected void Apples(LF_TestContext ctx, LF_ChainStationComponent barrel, LF_ChainStepDef step, IEntity worker)
	{
		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(worker);
		int need = step.m_aInputs[0].m_iInputAmount;
		ctx.True(need >= 2, "fixture: the barrel's batch takes 2 apples or more");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(worker, APPLE), "fixture: the worker carries no apple");
		ctx.Equal(1, LF_InventoryUtils.AddAmount(bag, APPLE, 1), "fixture: the worker carries 1 apple");

		// A car parked 8 m off is not backed up: the worker alone is short and nothing moves.
		step.m_bAging = true;
		IEntity far = SpawnBackedUp(LF_VehicleCatalog.S105_LOCKED, barrel.GetOwner(), 8);
		ctx.NotNull(far, "the far car spawns");
		if (!far)
			return;

		InventoryStorageManagerComponent farTrunk = LF_FeedFromVehicle.StorageOf(far);
		ctx.Equal(need, LF_InventoryUtils.AddAmount(farTrunk, APPLE, need), "fixture: the far car holds a batch");
		ctx.Equal(LF_EChainStation.MISSING_INPUTS, barrel.ServerLoad(worker, 1000), "a car parked 8 m off does not top the batch up");
		ctx.Equal(need, LF_InventoryUtils.GetAmount(farTrunk, APPLE), "the far car keeps its apples");
		ctx.Equal(1, LF_InventoryUtils.GetAmount(worker, APPLE), "the worker keeps the apple");
		SCR_EntityHelper.DeleteEntityAndChildren(far);

		IEntity car = SpawnBackedUp(LF_VehicleCatalog.S105_LOCKED, barrel.GetOwner(), 1);
		ctx.NotNull(car, "the backed-up car spawns");
		if (!car)
			return;

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		ctx.True(LF_ChainLoad.VehicleAt(barrel.GetOwner()) == car, "the car backed up to the barrel is found");
		ctx.Equal(need, LF_InventoryUtils.AddAmount(trunk, APPLE, need), "fixture: the car holds a batch");

		// A step that does not age loads from the pockets only (the still, the press).
		step.m_bAging = false;
		ctx.Equal(LF_EChainStation.MISSING_INPUTS, barrel.ServerLoad(worker, 1000), "a step that does not age never reaches into the car");
		ctx.Equal(need, LF_InventoryUtils.GetAmount(trunk, APPLE), "the car keeps its apples for a plain step");

		// Locked: nothing leaves the car, whoever owns it, and the worker hears why.
		step.m_bAging = true;
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock && LF_Systems.IsEnabled("VehicleLock"))
		{
			vehicleLock.SetLocked(true);
			ctx.False(LF_ChainLoad.Covers(barrel.GetOwner(), worker, step.m_aInputs, true), "the offer does not count a locked car");
			ctx.Equal(LF_EChainStation.VEHICLE_LOCKED, barrel.ServerLoad(worker, 1000), "a locked car tops nothing up and the worker hears it is locked");
			ctx.Equal(need, LF_InventoryUtils.GetAmount(trunk, APPLE), "the locked car keeps its apples");
			ctx.EqualStr("#LF-Process_TruckLocked", LF_ChainStationComponent.RefusalKey(LF_EChainStation.VEHICLE_LOCKED), "a locked vehicle has its own words");
			vehicleLock.SetLocked(false);
		}

		// RedProof(): the step does not age, the unfixed load that reads the pockets only.
		step.m_bAging = !RedProof();
		ctx.True(LF_ChainLoad.Covers(barrel.GetOwner(), worker, step.m_aInputs, true), "the worker's apple and the car's cover the batch");
		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 1000), "the barrel loads from the worker and the backed-up car");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(worker, APPLE), "the worker's apple went first");
		ctx.Equal(1, LF_InventoryUtils.GetAmount(trunk, APPLE), "the car gave only the rest of the batch");
		ctx.True(barrel.IsCuring(), "the batch cures");

		step.m_bAging = true;
		barrel.Import(null);
		LF_InventoryUtils.RemoveAmount(trunk, APPLE, LF_InventoryUtils.GetAmount(trunk, APPLE));
		LF_InventoryUtils.RemoveAmount(bag, APPLE, LF_InventoryUtils.GetAmount(bag, APPLE));
		SCR_EntityHelper.DeleteEntityAndChildren(car);
	}

	//------------------------------------------------------------------------------------------------
	protected void Crates(LF_TestContext ctx, LF_ChainStationComponent barrel, LF_ChainStepDef step, IEntity worker)
	{
		step.m_bAging = true;
		step.m_aInputs[0].m_InputPrefab = PLANK;
		step.m_aInputs[0].m_iInputAmount = 12;
		IEntity car = SpawnBackedUp(LF_VehicleCatalog.S105_LOCKED, barrel.GetOwner(), 1);
		ctx.NotNull(car, "the crate car spawns");
		if (!car)
			return;

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		IEntity a = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, car.GetOrigin() + "0 2 0");
		IEntity b = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, car.GetOrigin() + "0 2 0");
		ctx.True(trunk && a && b && trunk.TryInsertItem(a) && trunk.TryInsertItem(b), "fixture: two plank crates in the trunk");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(worker, PLANK), "fixture: the worker carries no plank");

		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 2000), "two 8-plank crates in the trunk feed a 12-plank batch");
		ctx.Equal(0, LF_VehicleLoad.Used(car), "both crates opened");
		ctx.Equal(4, LF_InventoryUtils.GetAmount(trunk, PLANK), "the 4 planks over the batch lie loose in the trunk");
		ctx.Equal(0, LF_InventoryUtils.GetAmount(worker, PLANK), "no plank moved to the worker");

		// The finished batch is a vehicle load: it goes into the backed-up car, not loose at the worker's feet.
		LF_ChainStationComponent.SkipClock(step.m_iCureSeconds + 5);
		ctx.Equal(LF_StationProgress.READY, barrel.GetPercent(), "the batch is ready after its cure");
		ResourceName product = step.m_aOutputs[0].m_OutputPrefab;
		int made = step.m_aOutputs[0].m_iOutputAmount;
		int before = LF_InventoryUtils.GetAmount(trunk, product);
		ctx.Equal(LF_EChainStation.OK, barrel.ServerCollect(worker, 3000), "the worker collects the batch");
		int inCar = LF_InventoryUtils.GetAmount(trunk, product) - before;
		int withWorker = LF_InventoryUtils.GetAmount(worker, product);
		LF_TestLooseSweep sweep = new LF_TestLooseSweep();
		int dropped = sweep.Delete(barrel.GetOwner().GetOrigin(), 6, product);
		ctx.True(inCar > 0, string.Format("the collected batch went into the backed-up car (%1 of %2)", inCar, made));
		ctx.Equal(made, inCar + withWorker + dropped, "every piece of the batch is delivered once");
		LF_ChainStationComponent.ResetClockSkew();
		LF_InventoryUtils.RemoveAmount(trunk, product, LF_InventoryUtils.GetAmount(trunk, product));
		LF_InventoryUtils.RemoveAmount(LF_InventoryUtils.GetResponsibleStorageManager(worker), product, withWorker);
		LF_InventoryUtils.RemoveAmount(trunk, PLANK, LF_InventoryUtils.GetAmount(trunk, PLANK));

		// A crate on the shoulder and two in the trunk: the carried one goes first (or, with no room in the pockets, stays
		// closed and the trunk covers the batch); either way no plank is lost or made twice and none lies on the ground.
		IEntity c = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, car.GetOrigin() + "0 2 0");
		IEntity d = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, car.GetOrigin() + "0 2 0");
		ctx.True(trunk && c && d && trunk.TryInsertItem(c) && trunk.TryInsertItem(d), "fixture: two plank crates in the trunk again");
		IEntity carried = LF_Utils.SpawnEntityPrefab(PLANK_CRATE, worker.GetOrigin() + "0.5 0.4 0");
		ctx.True(LF_ShoulderCarry.Hoist(worker, carried), "fixture: a plank crate on the shoulder");
		ctx.Equal(24, LF_ProcessAction.HeldAmounts(LF_ChainLoad.OwnStorage(worker), step.m_aInputs)[0] + LF_ProcessAction.HeldAmounts(trunk, step.m_aInputs)[0], "fixture: 24 planks in three crates");
		ctx.Equal(LF_EChainStation.OK, barrel.ServerLoad(worker, 4000), "a carried crate and the trunk load a 12-plank batch");
		int left = LF_ProcessAction.HeldAmounts(LF_ChainLoad.OwnStorage(worker), step.m_aInputs)[0] + LF_ProcessAction.HeldAmounts(trunk, step.m_aInputs)[0];
		ctx.Equal(12, left, "the 12 planks over the batch stay with the worker or in the trunk");
		ctx.Equal(0, sweep.Delete(barrel.GetOwner().GetOrigin(), 6, PLANK), "no plank lies on the ground");

		IEntity still = LF_ShoulderCarry.Carried(worker);
		if (still)
			SCR_EntityHelper.DeleteEntityAndChildren(still);
		barrel.Import(null);
		LF_InventoryUtils.RemoveAmount(trunk, PLANK, LF_InventoryUtils.GetAmount(trunk, PLANK));
		LF_InventoryUtils.RemoveAmount(LF_InventoryUtils.GetResponsibleStorageManager(worker), PLANK, LF_InventoryUtils.GetAmount(worker, PLANK));
		SCR_EntityHelper.DeleteEntityAndChildren(car);
	}
}
