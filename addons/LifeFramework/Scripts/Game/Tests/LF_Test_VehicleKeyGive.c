// red-proof: 2026-11-29 (bug fix) `tools\cli test --no-build --only LF_Test_VehicleKeyGive` on the unfixed VehicleKey.et
// (gauze graph, m_eAnimVariable LF_ITEM): the "hold is not the LF_ITEM scaffold" and "hold is a vanilla gadget pose" lines
// failed for the plain key and the police car key. Green with the MX991 hold.
//! vehicles/key-give (#5337): a car key can be taken into the hands and handed over, like the house key
//! (#5314). It carries a gadget with a hold pose the vanilla character graph plays (the MX991 fist, like the
//! lockpick and the cuffs), not the gauze scaffold's LF_ITEM variable no pose matches (commit 2e60a06c3), so
//! "Give item", which hands over what the hands hold, can pick it up. The move GiveItem makes (the receiver's
//! deposit storage) keeps the binding: the receiver is a key holder of the car and the giver is not.
//! GiveItem itself needs two player characters (CheckPair), so the move is the one it makes; the hand-to-hand
//! give is a manual step.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_VehicleKeyGive : LF_Test
{
	protected static const ResourceName LOCK_FIXTURE = "{EA882144DF2D4BEC}Prefabs/Vehicles/Test/VehicleLockFixture.et";
	protected static const ResourceName KEY = "{9D94B834AF514B4A}Prefabs/Items/Roleplay/VehicleKey.et";
	protected static const ResourceName POLICE_KEY = "{976BD4B5B482A8D9}Prefabs/Items/Roleplay/LF_PoliceCarKey.et";
	protected static const string CAR = "key-give-car";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/key-give";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity vehicle = LF_Utils.SpawnEntityPrefab(LOCK_FIXTURE, "66 0 64");
		IEntity giver = LF_TestCharacterFixture.Spawn(ctx);
		IEntity receiver = LF_TestCharacterFixture.Spawn(ctx);
		IEntity key = LF_Utils.SpawnEntityPrefab(KEY, "66 0 65");
		IEntity policeKey = LF_Utils.SpawnEntityPrefab(POLICE_KEY, "66 0 66");
		ctx.NotNull(vehicle, "a lockable car spawns");
		ctx.NotNull(key, "a car key spawns");
		ctx.NotNull(policeKey, "a police car key spawns");
		if (policeKey)
			CheckHold(ctx, policeKey, "the police car key");
		if (vehicle && giver && receiver && key)
			RunGive(ctx, vehicle, giver, receiver, key);

		LF_TestCharacterFixture.Delete(giver);
		LF_TestCharacterFixture.Delete(receiver);
		LF_TestCharacterFixture.Delete(vehicle);
		LF_TestCharacterFixture.Delete(key);
		LF_TestCharacterFixture.Delete(policeKey);
	}

	//------------------------------------------------------------------------------------------------
	// Holding: the take-in-hand animation runs on the gadget's anim variable; LF_ITEM (a modded value)
	// has no pose in the character graph, so the take never finished and the hands stayed empty.
	protected void CheckHold(LF_TestContext ctx, IEntity key, string what)
	{
		SCR_GadgetComponent gadget = LF_Component<SCR_GadgetComponent>.Find(key);
		ctx.NotNull(gadget, what + " carries a gadget component, so it can go to the hands");
		if (!gadget)
			return;

		ctx.True(gadget.CanBeHeld(), what + " can be held in the hands");
		int animVariable = gadget.GetAnimVariable();
		ctx.False(animVariable == EGadgetAnimVariable.LF_ITEM, what + "'s hold is not the LF_ITEM scaffold no pose matches (" + animVariable.ToString() + ")");
		ctx.True(animVariable > EGadgetAnimVariable.NONE && animVariable <= EGadgetAnimVariable.MAP, what + "'s hold is a vanilla gadget pose (" + animVariable.ToString() + ")");
	}

	//------------------------------------------------------------------------------------------------
	protected void RunGive(LF_TestContext ctx, IEntity vehicle, IEntity giver, IEntity receiver, IEntity key)
	{
		LF_VehicleLockComponent carLock = LF_Component<LF_VehicleLockComponent>.Find(vehicle);
		LF_VehicleKeyComponent keyComponent = LF_Component<LF_VehicleKeyComponent>.Find(key);
		ctx.NotNull(carLock, "the car carries a lock");
		ctx.NotNull(keyComponent, "the key carries LF_VehicleKeyComponent");
		if (!carLock || !keyComponent)
			return;

		CheckHold(ctx, key, "the car key");

		InventoryStorageManagerComponent giverInventory = LF_Component<InventoryStorageManagerComponent>.Find(giver);
		InventoryStorageManagerComponent receiverInventory = LF_Component<InventoryStorageManagerComponent>.Find(receiver);
		ctx.True(giverInventory && receiverInventory, "both characters have an inventory");
		if (!giverInventory || !receiverInventory)
			return;

		ctx.True(giverInventory.TryInsertItem(key, EStoragePurpose.PURPOSE_DEPOSIT), "the key goes into the giver's pockets");
		carLock.SetVehicleIdentifier(CAR);
		keyComponent.BindToVehicleIdentifier(CAR);
		ctx.True(carLock.UserHasValidKey(giver), "the giver is a key holder of the car");
		ctx.False(carLock.UserHasValidKey(receiver), "the receiver is not a key holder before the give");

		// The move LF_PlayerInteraction.GiveItem makes: the receiver's deposit storage, else any.
		BaseInventoryStorageComponent storage = receiverInventory.FindStorageForItem(key, EStoragePurpose.PURPOSE_DEPOSIT);
		if (!storage)
			storage = receiverInventory.FindStorageForItem(key, EStoragePurpose.PURPOSE_ANY);
		ctx.NotNull(storage, "the receiver has room for the key");
		if (!storage)
			return;

		ctx.True(giverInventory.TryMoveItemToStorage(key, storage), "the inventory moves the key to the receiver");
		ctx.True(LF_InventoryUtils.GetStorageHierachyRoot(key) == receiver, "the key now sits in the receiver's inventory");
		ctx.EqualStr(CAR, keyComponent.GetVehicleIdentifier(), "the binding travels with the key");
		ctx.True(carLock.UserHasValidKey(receiver), "the receiver is a key holder of the car at once");
		ctx.False(carLock.UserHasValidKey(giver), "the giver is no longer a key holder");
	}
}
