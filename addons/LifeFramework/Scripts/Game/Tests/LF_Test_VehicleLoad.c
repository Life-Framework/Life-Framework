// red-proof: 2026-11-29 `tools/cli test --no-build --red LF_Test_VehicleLoad`: RED PROOF OK; RedProof() skips the load, so
// "the fourth sack loads", "the native storage shows 4" and "a full trunk refuses" fail. Before LF_VehicleLoad existed it did not compile.
// #5392: 2026-11-29 `tools/cli test --no-build --red LF_Test_VehicleLoad,LF_Test_VehicleLoadPersist`: RED PROOF OK; RedProof()
// skips pressing the wired "Load into the trunk", so "the fourth sack loads: the native storage shows 4" fails.
// #5727: the plain LF_GoodsCrate had no ItemPhysAttributes (volume 5000 from the heavy-load base), so the trunk never took the
// supply-run crate. Red proof 2026-12-01: `tools/cli test --no-build --no-cache --only LF_Test_VehicleLoad` with the unfixed prefab
// fails "the plain supply-run crate is a volume 100 item" (expected 100, got 5000); with the fix it passes.
//! Chain goods into the trunk (#5268, #5392): every sold vehicle prefab offers "Load into the trunk"; the ore
//! sack, coal sack and crate prefabs carry their shoulder kinds. Pressing the action on a car with 3 of 4 used
//! loads an ore sack and the native storage counts 4; the next is refused as a full trunk ("4 of 4") and stays
//! on the shoulder, and the trunk itself refuses a fifth sack inserted or dragged by any path, while the
//! inventory screen lets a chain good go into a trunk (never a pack). A locked car refuses; a request naming a
//! car out of reach is refused on the server.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_VehicleLoad : LF_Test
{
	static const ResourceName ORE_SACK = "{AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et";
	static const ResourceName COAL_SACK = "{19A40E357E849E1E}Prefabs/Items/Haul/LF_CoalSack.et";
	static const ResourceName CRATE = "{70C382293F129701}Prefabs/Items/Haul/LF_GoodsCrate.et";
	protected static const ResourceName URAL = "{2B402516452EC797}Prefabs/Vehicles/Wheeled/Ural4320/LF_Ural4320_transport_CIV.et";
	protected static const ResourceName PACK = "{06B68C58B72EAAC6}Prefabs/Items/Equipment/Backpacks/Backpack_ALICE_Medium.et";
	protected static const vector SPOT = "150 0 150";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/vehicle-load";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnCar(ResourceName prefab, vector at)
	{
		float y = GetGame().GetWorld().GetSurfaceY(at[0], at[2]);
		IEntity car = LF_Utils.SpawnEntityPrefab(prefab, Vector(at[0], y + 0.5, at[2]));
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		return car;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		CheckPrefabs(ctx);

		IEntity car = SpawnCar(LF_VehicleCatalog.S105_LOCKED, SPOT);
		IEntity far = SpawnCar(LF_VehicleCatalog.S105_LOCKED, SPOT + "40 0 0");
		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		ctx.NotNull(car, "the car spawns");
		ctx.NotNull(far, "the far car spawns");
		ctx.NotNull(user, "the hauler spawns");
		if (car && far && user)
			RunChecks(ctx, car, far, user);

		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		LF_TestCharacterFixture.Delete(user);
		SCR_EntityHelper.DeleteEntityAndChildren(car);
		SCR_EntityHelper.DeleteEntityAndChildren(far);
	}

	//------------------------------------------------------------------------------------------------
	//! The sack prefabs carry their kinds; each sold vehicle prefab carries the load action.
	protected void CheckPrefabs(LF_TestContext ctx)
	{
		ctx.EqualStr("ore", KindOf(ORE_SACK), "the ore sack is an ore shoulder load");
		ctx.EqualStr("coal", KindOf(COAL_SACK), "the coal sack is a coal shoulder load");
		ctx.EqualStr("crate", KindOf(CRATE), "the goods crate is a crate shoulder load");

		array<ResourceName> sold = {
			LF_VehicleCatalog.S105_LOCKED, LF_VehicleCatalog.SPUTNIK_T601_LOCKED, LF_VehicleCatalog.DANA2101_LOCKED,
			LF_VehicleCatalog.UAZ469_LOCKED, LF_VehicleCatalog.S1203_LOCKED, LF_VehicleCatalog.UAZ452_LOCKED,
			LF_VehicleCatalog.M923_LOCKED, URAL
		};
		foreach (int i, ResourceName prefab : sold)
		{
			IEntity vehicle = SpawnCar(prefab, SPOT + Vector(0, 0, 30 + 15 * i));
			ctx.NotNull(LF_TestActionFinder.Find(vehicle, LF_VehicleLoadAction), "the load action is on " + prefab);
			SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string KindOf(ResourceName prefab)
	{
		IEntity item = LF_Utils.SpawnEntityPrefab(prefab, SPOT + "0 2 -20");
		string kind = "none";
		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(item);
		if (profile)
			kind = profile.GetKind();

		SCR_EntityHelper.DeleteEntityAndChildren(item);
		return kind;
	}

	//------------------------------------------------------------------------------------------------
	protected void RunChecks(LF_TestContext ctx, IEntity car, IEntity far, IEntity user)
	{
		vector mins, maxs;
		car.GetBounds(mins, maxs);
		user.SetOrigin(car.CoordToParent(Vector(maxs[0] + 1, 0, 0)));
		user.Update();
		ctx.True(LF_VehicleLoad.InReach(user, car), "fixture: the hauler stands at the car");
		ctx.Equal(4, LF_VehicleLoad.Capacity(car), "the car's trunk takes 4 sacks (capacity ladder)");

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(car);
		ctx.NotNull(trunk, "the car has a native storage");
		if (!trunk)
			return;

		for (int i = 0; i < 3; i++)
		{
			IEntity stored = LF_Utils.SpawnEntityPrefab(ORE_SACK, car.GetOrigin() + "0 2 0");
			ctx.True(stored && trunk.TryInsertItem(stored), "fixture: sack in the trunk");
		}

		ctx.Equal(3, LF_VehicleLoad.Used(car), "fixture: 3 of 4 used");

		IEntity sack = LF_Utils.SpawnEntityPrefab(ORE_SACK, user.GetOrigin() + "0.5 0 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, sack), "fixture: the sack is on the shoulder");

		BaseInventoryStorageComponent cargo = BaseInventoryStorageComponent.Cast(car.FindComponent(SCR_UniversalInventoryStorageComponent));
		ctx.NotNull(cargo, "the car has a cargo storage");
		ctx.False(LF_CargoHaulingGate.Refuses(sack, cargo), "the inventory screen lets an ore sack go into the trunk");
		ctx.True(LF_CargoHaulingGate.Refuses(sack, null), "the inventory screen still keeps an ore sack out of a pack");

		// A pack lying in the trunk is a pack, not the trunk (the review's bypass: sack into it, pack on the back).
		IEntity pack = LF_Utils.SpawnEntityPrefab(PACK, car.GetOrigin() + "0 2 0");
		BaseInventoryStorageComponent packStorage;
		if (pack)
			packStorage = BaseInventoryStorageComponent.Cast(pack.FindComponent(BaseInventoryStorageComponent));

		ctx.True(pack && packStorage, "fixture: a backpack with a storage");
		if (packStorage)
		{
			// In the trunk when it fits (its storage then hangs from the car); the rule holds either way.
			if (!trunk.TryInsertItem(pack))
				LF_Debug.Info(LF_VehicleLoad.FEATURE, "test: the backpack does not fit the trunk; checking it on the ground");

			ctx.True(LF_VehicleLoadGate.VehicleOf(packStorage) == null, "a backpack's storage is not a vehicle's trunk");
			ctx.True(LF_CargoHaulingGate.Refuses(sack, packStorage), "the inventory screen keeps an ore sack out of a backpack");
		}

		SCR_EntityHelper.DeleteEntityAndChildren(pack);
		ctx.True(LF_VehicleLoadGate.VehicleOf(cargo) == car, "the car's cargo storage is the car's trunk");

		// The player presses "Load into the trunk" on the car. RedProof(): skipped, so the trunk stays at 3.
		LF_VehicleLoadAction action = LF_VehicleLoadAction.Cast(LF_TestActionFinder.Find(car, LF_VehicleLoadAction));
		ctx.NotNull(action, "the car offers Load into the trunk");
		if (action)
		{
			ctx.True(action.CanBeShownScript(user), "the action shows while an ore sack is on the shoulder");
			ctx.True(action.CanBePerformedScript(user), "the action can be performed at a car with room");
			if (!RedProof())
				action.PerformAction(car, user);
		}

		ctx.Equal(4, LF_VehicleLoad.Used(car), "the fourth sack loads: the native storage shows 4");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the shoulder is free after the load");

		IEntity next = LF_Utils.SpawnEntityPrefab(COAL_SACK, user.GetOrigin() + "0.5 0 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, next), "fixture: a coal sack is on the shoulder");
		ctx.Equal(LF_EVehicleLoadRefusal.FULL, LF_VehicleLoad.ServerLoad(user, car), "a full trunk refuses");
		ctx.EqualStr("4 of 4", LF_VehicleLoad.RefusalArg(LF_EVehicleLoadRefusal.FULL, car), "the refusal says 4 of 4");
		ctx.EqualStr("#LF-VehicleLoad_Full", LF_VehicleLoad.RefusalKey(LF_EVehicleLoadRefusal.FULL), "the full trunk has its words");
		ctx.True(LF_ShoulderCarry.Carried(user) == next, "the refused sack stays on the shoulder");

		// A drag or a scripted insert meets the trunk's own limit (server CanStoreItem).
		ctx.True(LF_VehicleLoadGate.Refuses(cargo, next), "the full trunk refuses a dragged sack");
		IEntity loose = LF_Utils.SpawnEntityPrefab(CRATE, car.GetOrigin() + "0 2 0");
		ctx.False(loose && trunk.TryInsertItem(loose), "the full trunk refuses an inserted crate");
		SCR_EntityHelper.DeleteEntityAndChildren(loose);
		ctx.Equal(4, LF_VehicleLoad.Used(car), "the full trunk still holds 4");

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		ctx.NotNull(vehicleLock, "the car has a lock");
		if (vehicleLock)
		{
			vehicleLock.SetLocked(true);
			ctx.Equal(LF_EVehicleLoadRefusal.LOCKED, LF_VehicleLoad.ServerLoad(user, car), "a locked car refuses");
			ctx.EqualStr("#LF-VehicleLoad_Locked", LF_VehicleLoad.RefusalKey(LF_EVehicleLoadRefusal.LOCKED), "the locked car has its words");
			vehicleLock.SetLocked(false);
		}

		ctx.False(LF_VehicleLoad.InReach(user, far), "fixture: the far car is out of reach");
		ctx.Equal(LF_EVehicleLoadRefusal.TOO_FAR, LF_VehicleLoad.ServerRequest(user, LF_NetworkUtils.GetRplId(far)), "a request for a car out of reach is refused on the server");
		ctx.Equal(0, LF_VehicleLoad.Used(far), "the far car took nothing");


		// Every chain good is a sack-sized item (volume 100): the plain supply-run crate once had none of its own and inherited
		// the 5000 of the heavy-load base, so no trunk had room for it (0.4.0: "load refused: the native storage did not take
		// the load"). The pack cars are not in a core test; the volume is what the trunk's storage weighs.
		ctx.Equal(100, VolumeOf(ORE_SACK), "the ore sack is a volume 100 item");
		ctx.Equal(100, VolumeOf(COAL_SACK), "the coal sack is a volume 100 item");
		ctx.Equal(100, VolumeOf(CRATE), "the plain supply-run crate is a volume 100 item, so a trunk has room for it");
	}

	//------------------------------------------------------------------------------------------------
	protected int VolumeOf(ResourceName prefab)
	{
		IEntity item = LF_Utils.SpawnEntityPrefab(prefab, SPOT + "0 2 -20");
		int volume = -1;
		InventoryItemComponent inv = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (inv)
		{
			ItemPhysicalAttributes phys = ItemPhysicalAttributes.Cast(inv.FindAttribute(ItemPhysicalAttributes));
			if (phys)
				volume = Math.Round(phys.GetVolume());
		}

		SCR_EntityHelper.DeleteEntityAndChildren(item);
		return volume;
	}
}
