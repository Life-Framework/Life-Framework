// red-proof: 2026-11-30 (bug fix) the live run, not a headless one: on the island `node agent-box/session.mjs house-keys`
// with the single TryMoveItemToStorage logged `[LFDebug:Interaction] give item failed: move from player 1 to player 2
// refused by the inventory` and `receiver can insert any 0` (the base game's HandleAccessValidation, which only checks
// a player-owned manager); with the take-out/put-in pair it logs `player 1 gave ...HouseKeyItem... to player 2`. The test
// characters here are no players, so a direct move passes on the old code too; `--red` skips the hand-over.
//! houses/key-give-held (#5318): "Give item" hands over the key a character holds. The key sits in the giver's hands
//! (a gadget taken to the left hand, as a quick-slot press does); LF_PlayerInteraction.MoveItemToCharacter, the move
//! behind "Give item", takes it out of the giver's inventory and puts it into the receiver's. The key then rides with
//! the receiver: its house id opens the house door for the receiver and no longer for the giver, and the giver's hands
//! let go of it. A receiver with no room gives nothing and keeps nothing: the key stays with the giver.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseKeyHeldGive : LF_Test
{
	protected static const ResourceName DOOR = "{99D61E9EDBDF3CC8}Prefabs/Structures/BuildingParts/Doors/EL_Door_Base.et";
	protected static const ResourceName KEY = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";
	protected static const string HOUSE = "key-give-held-house";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/key-give-held";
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
		InventoryStorageManagerComponent giverInventory = LF_Component<InventoryStorageManagerComponent>.Find(giver);
		ChimeraCharacter giverCharacter = ChimeraCharacter.Cast(giver);
		ctx.True(doorLock && keyComponent && gadget && giverInventory && giverCharacter, "the door lock, the key, its gadget and the giver's inventory all resolve");
		if (!doorLock || !keyComponent || !gadget || !giverInventory || !giverCharacter)
			return;

		ctx.True(giverInventory.TryInsertItem(key, EStoragePurpose.PURPOSE_DEPOSIT), "the key goes into the giver's pockets");
		keyComponent.SetHouseIdentifier(HOUSE);
		doorLock.SetHouseIdentifier(HOUSE);

		// The key in the giver's hands, as the quick slot puts it (no animation: one frame).
		CharacterControllerComponent controller = giverCharacter.GetCharacterController();
		ctx.True(controller.TakeGadgetInLeftHand(key, gadget.GetAnimVariable(), false, true), "the giver takes the key in hand");
		ctx.True(LF_PlayerInteraction.ItemInHand(giver) == key, "the key is the item in the giver's hands");
		ctx.True(doorLock.UserHasValidKey(giver), "the giver is a key holder of the house");
		ctx.False(doorLock.UserHasValidKey(receiver), "the receiver is not a key holder before the give");

		bool handed;
		if (!RedProof())
			handed = LF_PlayerInteraction.MoveItemToCharacter(giver, receiver, key);

		ctx.True(handed, "the held key moves to the receiver");
		ctx.True(LF_InventoryUtils.GetStorageHierachyRoot(key) == receiver, "the key now sits in the receiver's inventory");
		ctx.True(LF_PlayerInteraction.ItemInHand(giver) != key, "the key left the giver's hands");
		ctx.EqualStr(HOUSE, keyComponent.GetHouseIdentifier(), "the binding travels with the key");
		ctx.True(doorLock.UserHasValidKey(receiver), "the receiver is a key holder of the house at once");
		ctx.False(doorLock.UserHasValidKey(giver), "the giver is no longer a key holder");
	}
}
