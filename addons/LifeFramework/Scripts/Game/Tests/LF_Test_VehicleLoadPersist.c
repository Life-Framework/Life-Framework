// red-proof: 2026-11-29 `tools/cli test --no-build --red LF_Test_VehicleLoad,LF_Test_VehicleLoadPersist`: RED PROOF OK; RedProof()
// skips the carried payload read: "both ore sacks are back in the car after the restart (expected 2, got 0)". Restart: `tools/cli wt e2e slice-5392`.
//! A loaded car keeps its sacks across a restart (#5392, 0.4.0 WW-6). Chain goods in a trunk are ordinary items
//! of the vehicle's native storage, so the "carried" payload (#2809) captures them: an owned car on the street
//! holds two ore sacks and a coal sack; the save point writes them; after a restart (records back, snapshots
//! gone) the car is at the impound and collecting it puts the three sacks back once, each still a shoulder load
//! of its kind, and the trunk still counts them against its rung (3 of 4). Across a restart (`tools\cli wt
//! e2e`): the save boot leaves the loaded car on the street; the reload boot collects it with its sacks.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_VehicleLoadPersist : LF_Test
{
	protected static const string OWNER = "vehicle-load-owner";
	protected static const string VEHICLE = "vehicle-load-car";
	protected static const string PLATE = "VL OD 5392";
	//! The e2e car (this test's save boot seeds it on the street, the reload boot collects it).
	static const string E2E_ID = "e2e-vehicle-load-car";
	static const string E2E_OWNER = "e2e-vehicle-load-owner";
	static const string E2E_PLATE = "EE VL 5392";
	protected static const ResourceName HEAVY_PREFAB = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const int HEAVY_STACK = 60;
	//! Where the seeded car is parked from the pad slot it was collected on (clear of the pad and its desk).
	protected static const vector E2E_PARK_OFFSET = "0 0 -40";

	override string GetName()
	{
		return "vehicles/vehicle-load-persist";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

#ifdef LF_E2E_LOAD_BOOT
		// The reload boot: the e2e car comes back from the real save with its sacks.
		VerifyE2E(ctx);
		return;
#endif

		array<ref LF_VehicleRecord> before = LF_VehicleOwnership.ExportAll();
		array<ref LF_StorageSnapshotRecord> snapshotsBefore = LF_StorageSnapshot.ExportAll();
		IEntity owner = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		if (!owner)
			return;

		LF_VehicleOwnership.Register(VEHICLE, OWNER, VEHICLE, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "grid-lot", PLATE, "#EL-Vehicle_S105", true);
		int fee = LF_GarageConfig.ImpoundFee();
		LF_MoneyUtils.AddCash(owner, fee);
		string reasonKey;
		ctx.True(LF_VehicleOwnership.CollectFromImpound(VEHICLE, OWNER, owner, fee, LF_TestAnnex.IMPOUND_PAD_ID, reasonKey), "the owner collects the car");
		ctx.True(LoadSacks(ctx, VEHICLE), "two ore sacks and a coal sack go in the car on the street");

		// The save point captures the street car into the carried payload.
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();

		// Restart: the car and its snapshot are gone; the load brings the record and the sacks back.
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(VEHICLE));
		LF_VehicleOwnership.ApplyAll(before);
		LF_StorageSnapshot.ApplyAll(snapshotsBefore);
		ctx.True(LF_VehicleOwnership.GetVehicle(VEHICLE) == null, "the restarted session has no car in the world");

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "vehicles");
		// RedProof(): the carried payload is not read, so no sack comes back (`--red`).
		if (!RedProof())
			LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "carried");

		LF_VehicleOwnership.ImpoundStreetVehicles();
		ctx.True(LF_VehicleOwnership.IsImpounded(VEHICLE), "the street car is at the impound after the load");
		LF_MoneyUtils.AddCash(owner, fee);
		ctx.True(LF_VehicleOwnership.CollectFromImpound(VEHICLE, OWNER, owner, fee, LF_TestAnnex.IMPOUND_PAD_ID, reasonKey), "the owner collects the car after the restart");
		LF_VehicleOwnership.ApplyCargo(VEHICLE);
		CheckSacks(ctx, VEHICLE, "");
		ctx.Equal(0, LF_VehicleOwnership.ApplyCargo(VEHICLE), "applying the cargo again spawns nothing");

		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(VEHICLE));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(VEHICLE));
		LF_TestCharacterFixture.Delete(owner);
		LF_VehicleOwnership.ApplyAll(before);
		LF_StorageSnapshot.ApplyAll(snapshotsBefore);
		LF_LicensePlateRegistry.Release(PLATE);

		// Only the e2e save boot leaves the loaded car on the street for the shutdown save.
#ifdef LF_E2E_HOST_STOP
		SeedE2E(ctx);
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! Puts two ore sacks and a coal sack in the car's trunk (unlocked for the insert, locked again after).
	protected static bool LoadSacks(LF_TestContext ctx, string vehicleId)
	{
		IEntity car = LF_VehicleOwnership.GetVehicle(vehicleId);
		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		if (!car || !trunk)
			return false;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		array<ResourceName> sacks = {LF_Test_VehicleLoad.ORE_SACK, LF_Test_VehicleLoad.ORE_SACK, LF_Test_VehicleLoad.COAL_SACK};
		bool all = true;
		foreach (ResourceName prefab : sacks)
		{
			IEntity sack = LF_Utils.SpawnEntityPrefab(prefab, car.GetOrigin() + "0 2 0");
			if (!sack || !trunk.TryInsertItem(sack))
			{
				all = false;
				LF_TestCharacterFixture.Delete(sack);
			}
		}

		if (vehicleLock)
			vehicleLock.SetLocked(true);

		ctx.Equal(3, LF_VehicleLoad.Used(car), "fixture: the trunk holds 3 sacks before the save");
		return all;
	}

	//------------------------------------------------------------------------------------------------
	//! #5401: a stack weighs its quantity. One stack of 60 sandbags (600 weight) in a trunk capped at 400, made the
	//! way an old save holds it (in as one unit, then topped up), so the restart must bring it back whole.
	protected static bool LoadHeavyStack(LF_TestContext ctx, string vehicleId)
	{
		IEntity car = LF_VehicleOwnership.GetVehicle(vehicleId);
		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		if (!car || !trunk)
			return false;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		bool ok;
		IEntity stack = LF_Utils.SpawnEntityPrefab(HEAVY_PREFAB, car.GetOrigin() + "0 2 0");
		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(stack);
		if (stack && quantity && trunk.TryInsertItem(stack))
			ok = quantity.SetQuantity(HEAVY_STACK);
		else
			LF_TestCharacterFixture.Delete(stack);

		if (vehicleLock)
			vehicleLock.SetLocked(true);

		return ok;
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckSacks(LF_TestContext ctx, string vehicleId, string prefix)
	{
		IEntity car = LF_VehicleOwnership.GetVehicle(vehicleId);
		ctx.Equal(2, LF_Test_VehicleStoreCargo.CountInCar(vehicleId, LF_Test_VehicleLoad.ORE_SACK), prefix + "both ore sacks are back in the car after the restart");
		ctx.Equal(1, LF_Test_VehicleStoreCargo.CountInCar(vehicleId, LF_Test_VehicleLoad.COAL_SACK), prefix + "the coal sack is back in the car after the restart");
		ctx.Equal(3, LF_VehicleLoad.Used(car), prefix + "the trunk counts 3 of its 4 chain-good sacks after the restart");
	}

	//------------------------------------------------------------------------------------------------
	//! The impound pad the e2e car uses: the annex one the grid leg has, else the town's, "" when none.
	protected static string E2EPad()
	{
		if (LF_VehicleSpawnPointComponent.CountForShop(LF_TestAnnex.IMPOUND_PAD_ID) > 0)
			return LF_TestAnnex.IMPOUND_PAD_ID;

		if (LF_VehicleSpawnPointComponent.CountForShop("roadmap-impound") > 0)
			return "roadmap-impound";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e save boot: an owned car on the street holds three sacks; the shutdown save captures them.
	static void SeedE2E(LF_TestContext ctx)
	{
		string pad = E2EPad();
		if (pad.IsEmpty())
		{
			LF_Debug.Info(LF_VehicleLoad.FEATURE, "e2e loaded car not seeded: this world has no grid or roadmap impound pad");
			return;
		}

		IEntity payer = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		if (!payer)
			return;

		LF_VehicleOwnership.Register(E2E_ID, E2E_OWNER, E2E_ID, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "grid-lot", E2E_PLATE, "#EL-Vehicle_S105", true);
		int fee = LF_GarageConfig.ImpoundFee();
		LF_MoneyUtils.AddCash(payer, fee);
		string reasonKey;
		ctx.True(LF_VehicleOwnership.CollectFromImpound(E2E_ID, E2E_OWNER, payer, fee, pad, reasonKey), "e2e loaded car is put on the street");
		ctx.True(LoadSacks(ctx, E2E_ID), "e2e loaded car holds its sacks before the save");
		ctx.True(LoadHeavyStack(ctx, E2E_ID), "e2e loaded car holds a stack heavier than its trunk cap before the save");

		// Off the pad: the impound has three slots and the other e2e seeds (the cargo-bed truck, restart-one-car)
		// collect there after this test. A pad is taken by a car near its origin; the car stays on the street.
		IEntity car = LF_VehicleOwnership.GetVehicle(E2E_ID);
		if (car)
			car.SetOrigin(car.GetOrigin() + E2E_PARK_OFFSET);

		LF_TestCharacterFixture.Delete(payer);
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e reload boot: the car is at the impound; collecting it brings the three sacks back.
	static void VerifyE2E(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSeed("loaded car (#5392)", !LF_VehicleOwnership.GetOwner(E2E_ID).IsEmpty()))
			return;

		ctx.True(LF_VehicleOwnership.IsImpounded(E2E_ID), "e2e loaded car is at the impound after the restart");
		ctx.True(LF_StorageSnapshot.Has(E2E_ID, LF_VehicleOwnership.SLOT_CARGO), "e2e loaded car's snapshot is back after the restart");
		IEntity payer = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		if (!payer)
			return;

		int fee = LF_GarageConfig.ImpoundFee();
		LF_MoneyUtils.AddCash(payer, fee);
		string reasonKey;
		ctx.True(LF_VehicleOwnership.CollectFromImpound(E2E_ID, E2E_OWNER, payer, fee, E2EPad(), reasonKey), "e2e loaded car collected after the restart");
		LF_VehicleOwnership.ApplyCargo(E2E_ID);
		CheckSacks(ctx, E2E_ID, "e2e ");
		ctx.Equal(HEAVY_STACK, LF_Test_VehicleStoreCargo.CountInCar(E2E_ID, HEAVY_PREFAB), "e2e the 60-sack stack (over the trunk's weight cap) is back whole after the restart");
		LF_Debug.Info(LF_VehicleLoad.FEATURE, string.Format("e2e restart: %1 collected with %2 chain-good sack(s) in its trunk", E2E_ID, LF_VehicleLoad.Used(LF_VehicleOwnership.GetVehicle(E2E_ID))));
		LF_VehicleOwnership.Store(E2E_ID, E2E_OWNER);
		LF_TestCharacterFixture.Delete(payer);
	}
}
