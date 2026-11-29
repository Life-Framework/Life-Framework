// red-proof: 2026-11-29 `tools/cli test --no-build --red LF_Test_VehicleLoad`: RED PROOF OK; RedProof() skips the load, so
// "the fourth sack loads", "the native storage shows 4" and "a full trunk refuses" fail. Before LF_VehicleLoad existed it did not compile.
//! Chain goods into the trunk (#5268): a server-side load of an ore sack into a car with 3 of 4 used goes in
//! and the native storage counts 4; the next is refused as a full trunk ("4 of 4") and stays on the shoulder;
//! a locked car refuses; a request naming a car out of reach is refused on the server.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_VehicleLoad : LF_Test
{
	protected static const ResourceName SACK = "{C418C6BBD8107C00}Prefabs/Items/Core/ShoulderCarryItem_Base.et";
	protected static const vector SPOT = "150 0 150";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/vehicle-load";
	}

	//------------------------------------------------------------------------------------------------
	//! An ore sack: the shoulder-carry base with its kind set (no ore sack prefab carries the profile yet).
	protected IEntity SpawnSack(vector at)
	{
		IEntity sack = LF_Utils.SpawnEntityPrefab(SACK, at);
		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(sack);
		if (profile)
			profile.LF_TestSetKind("ore");

		return sack;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnCar(vector at)
	{
		float y = GetGame().GetWorld().GetSurfaceY(at[0], at[2]);
		IEntity car = LF_Utils.SpawnEntityPrefab(LF_VehicleCatalog.S105_LOCKED, Vector(at[0], y + 0.5, at[2]));
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		return car;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity car = SpawnCar(SPOT);
		IEntity far = SpawnCar(SPOT + "40 0 0");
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
			IEntity stored = SpawnSack(car.GetOrigin() + "0 2 0");
			ctx.True(stored && trunk.TryInsertItem(stored), "fixture: sack in the trunk");
		}

		ctx.Equal(3, LF_VehicleLoad.Used(car), "fixture: 3 of 4 used");

		IEntity sack = SpawnSack(user.GetOrigin() + "0.5 0 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, sack), "fixture: the sack is on the shoulder");

		// RedProof(): the load is skipped, so the trunk stays at 3 and the sack stays on the shoulder.
		LF_EVehicleLoadRefusal result = LF_EVehicleLoadRefusal.NO_LOAD;
		if (!RedProof())
			result = LF_VehicleLoad.ServerLoad(user, car);

		ctx.Equal(LF_EVehicleLoadRefusal.NONE, result, "the fourth sack loads");
		ctx.Equal(4, LF_VehicleLoad.Used(car), "the native storage shows 4");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the shoulder is free after the load");

		IEntity next = SpawnSack(user.GetOrigin() + "0.5 0 0");
		ctx.True(LF_ShoulderCarry.Hoist(user, next), "fixture: the fifth sack is on the shoulder");
		ctx.Equal(LF_EVehicleLoadRefusal.FULL, LF_VehicleLoad.ServerLoad(user, car), "a full trunk refuses");
		ctx.EqualStr("4 of 4", LF_VehicleLoad.RefusalArg(LF_EVehicleLoadRefusal.FULL, car), "the refusal says 4 of 4");
		ctx.EqualStr("#LF-VehicleLoad_Full", LF_VehicleLoad.RefusalKey(LF_EVehicleLoadRefusal.FULL), "the full trunk has its words");
		ctx.True(LF_ShoulderCarry.Carried(user) == next, "the refused sack stays on the shoulder");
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
	}

}

//------------------------------------------------------------------------------------------------
//! Test seam: no ore sack prefab carries the shoulder profile yet, so the test sets the kind on the base.
modded class LF_ShoulderCarryComponent
{
	void LF_TestSetKind(string kind)
	{
		m_sKind = kind;
	}
}
