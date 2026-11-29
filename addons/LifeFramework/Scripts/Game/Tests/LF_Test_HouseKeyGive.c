// red-proof: 2026-11-29 (bug fix) `tools\cli test --no-build --only LF_Test_HouseKeyGive` on the unfixed HouseKeyItem.et
// (gauze graph, m_eAnimVariable LF_ITEM): `[LFTEST] FAIL houses/key-give`, `- the key's hold is not the LF_ITEM scaffold no
// pose matches (10)`, `- the key's hold is a vanilla gadget pose (10)`. Green with the MX991 hold.
//! houses/key-give (#5314): a house key can be taken into the hands and handed over. It carries a gadget
//! with a hold pose the vanilla character graph plays (the MX991 fist, like the lockpick and the cuffs), not
//! the gauze scaffold's LF_ITEM variable no pose matches (commit 2e60a06c3), so "Give item", which hands
//! over what the hands hold, can pick it up. The move GiveItem makes (the receiver's deposit storage) keeps
//! the binding: the receiver is a key holder of the house and the giver is not. GiveItem itself needs two
//! player characters (CheckPair), so the move is the one it makes; the hand-to-hand give is a manual step.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseKeyGive : LF_Test
{
	protected static const ResourceName DOOR = "{99D61E9EDBDF3CC8}Prefabs/Structures/BuildingParts/Doors/EL_Door_Base.et";
	protected static const ResourceName KEY = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";
	protected static const string HOUSE = "key-give-house";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/key-give";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity door = LF_Utils.SpawnEntityPrefab(DOOR, "66 0 64");
		IEntity giver = LF_TestCharacterFixture.Spawn(ctx);
		IEntity receiver = LF_TestCharacterFixture.Spawn(ctx);
		IEntity key = LF_Utils.SpawnEntityPrefab(KEY, "66 0 65");
		ctx.NotNull(door, "a house door spawns");
		ctx.NotNull(key, "a house key spawns");
		if (door && giver && receiver && key)
			RunGive(ctx, door, giver, receiver, key);

		LF_TestCharacterFixture.Delete(giver);
		LF_TestCharacterFixture.Delete(receiver);
		LF_TestCharacterFixture.Delete(door);
		LF_TestCharacterFixture.Delete(key);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunGive(LF_TestContext ctx, IEntity door, IEntity giver, IEntity receiver, IEntity key)
	{
		LF_LockComponent doorLock = LF_Component<LF_LockComponent>.Find(door);
		LF_KeyComponent keyComponent = LF_Component<LF_KeyComponent>.Find(key);
		SCR_GadgetComponent gadget = LF_Component<SCR_GadgetComponent>.Find(key);
		ctx.NotNull(doorLock, "the door carries a lock");
		ctx.NotNull(keyComponent, "the key carries LF_KeyComponent");
		ctx.NotNull(gadget, "the key carries a gadget component, so it can go to the hands");
		if (!doorLock || !keyComponent || !gadget)
			return;

		// Holding: the take-in-hand animation runs on the gadget's anim variable; LF_ITEM (a modded value)
		// has no pose in the character graph, so the take never finished and the hands stayed empty.
		ctx.True(gadget.CanBeHeld(), "the key can be held in the hands");
		int animVariable = gadget.GetAnimVariable();
		ctx.False(animVariable == EGadgetAnimVariable.LF_ITEM, "the key's hold is not the LF_ITEM scaffold no pose matches (" + animVariable.ToString() + ")");
		ctx.True(animVariable > EGadgetAnimVariable.NONE && animVariable <= EGadgetAnimVariable.MAP, "the key's hold is a vanilla gadget pose (" + animVariable.ToString() + ")");

		InventoryStorageManagerComponent giverInventory = LF_Component<InventoryStorageManagerComponent>.Find(giver);
		InventoryStorageManagerComponent receiverInventory = LF_Component<InventoryStorageManagerComponent>.Find(receiver);
		ctx.True(giverInventory && receiverInventory, "both characters have an inventory");
		if (!giverInventory || !receiverInventory)
			return;

		ctx.True(giverInventory.TryInsertItem(key, EStoragePurpose.PURPOSE_DEPOSIT), "the key goes into the giver's pockets");
		keyComponent.SetHouseIdentifier(HOUSE);
		doorLock.SetHouseIdentifier(HOUSE);
		ctx.True(doorLock.UserHasValidKey(giver), "the giver is a key holder of the house");
		ctx.False(doorLock.UserHasValidKey(receiver), "the receiver is not a key holder before the give");

		// The move LF_PlayerInteraction.GiveItem makes: the receiver's deposit storage, else any.
		BaseInventoryStorageComponent storage = receiverInventory.FindStorageForItem(key, EStoragePurpose.PURPOSE_DEPOSIT);
		if (!storage)
			storage = receiverInventory.FindStorageForItem(key, EStoragePurpose.PURPOSE_ANY);
		ctx.NotNull(storage, "the receiver has room for the key");
		if (!storage)
			return;

		ctx.True(giverInventory.TryMoveItemToStorage(key, storage), "the inventory moves the key to the receiver");
		ctx.True(LF_InventoryUtils.GetStorageHierachyRoot(key) == receiver, "the key now sits in the receiver's inventory");
		ctx.EqualStr(HOUSE, keyComponent.GetHouseIdentifier(), "the binding travels with the key");
		ctx.True(doorLock.UserHasValidKey(receiver), "the receiver is a key holder of the house at once");
		ctx.False(doorLock.UserHasValidKey(giver), "the giver is no longer a key holder");
	}
}
