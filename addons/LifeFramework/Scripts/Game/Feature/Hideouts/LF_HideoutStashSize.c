//------------------------------------------------------------------------------------------------
//! How many items a hideout stash holds (#5298, HO-4, D4). The base stash takes BASE_ITEMS items (a
//! stack of cash or ammo is one item); a stash whose hideout offers LF_EHideoutPerk.BIG_STASH, read
//! from LF_HideoutRegistry.PerkOf, takes BIG_FACTOR times that. The map maker sets the perk on the
//! door and nothing else: the stash looks its perk up by its hideout id, so no stash prefab changes.
class LF_HideoutStashSize
{
	//! Items of the base stash. A stack counts once; the prefab's own volume and weight limits still apply.
	static const int BASE_ITEMS = 40;	// lf-fixed: D4 stash size, the bunker's perk is measured against it
	//! The BIG_STASH perk multiplies the base.
	static const int BIG_FACTOR = 3;	// lf-fixed: D4 "three times the base"

	//------------------------------------------------------------------------------------------------
	//! The most items the stash of this hideout holds.
	static int CapacityOf(string hideoutId)
	{
		if (LF_HideoutRegistry.PerkOf(hideoutId) == LF_EHideoutPerk.BIG_STASH)
			return BASE_ITEMS * BIG_FACTOR;

		return BASE_ITEMS;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether a stash of this hideout holding `held` items takes one more.
	static bool HasRoom(string hideoutId, int held)
	{
		return held < CapacityOf(hideoutId);
	}
}

//------------------------------------------------------------------------------------------------
//! The stash storage refuses an item past the hideout's capacity, after its own member and carrier rules.
modded class LF_HideoutStashStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!super.CanStoreItem(item, slotID))
			return false;

		// The client has no perk data; the server decides.
		if (!Replication.IsServer() || !item)
			return true;

		LF_HideoutStashStorageManagerComponent stash = LF_HideoutStashStorageManagerComponent.Cast(GetOwner().FindComponent(LF_HideoutStashStorageManagerComponent));
		if (!stash)
			return true;

		// An item already inside this stash moves within it and adds nothing.
		InventoryItemComponent itemComponent = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (itemComponent)
		{
			InventoryStorageSlot slot = itemComponent.GetParentSlot();
			if (slot && slot.GetStorage() == this)
				return true;
		}

		// A restore puts saved items back whatever the perk is now: a refused restore insert is deleted
		// and the next capture saves the cut. The cap refuses only new items.
		if (LF_StorageSnapshot.IsApplying())
			return true;

		array<IEntity> held = {};
		GetAll(held, false);
		string hideoutId = stash.GetHideoutId();
		if (LF_HideoutStashSize.HasRoom(hideoutId, held.Count()))
			return true;

		LF_Debug.Warn("Hideout", string.Format("stash %1 refused %2: it holds %3 of %4 items", hideoutId, LF_Utils.GetPrefabName(item), held.Count(), LF_HideoutStashSize.CapacityOf(hideoutId)));
		return false;
	}
}
