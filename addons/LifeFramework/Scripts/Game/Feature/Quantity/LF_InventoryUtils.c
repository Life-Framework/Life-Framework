modded class LF_InventoryUtils
{
	//------------------------------------------------------------------------------------------------
	//! Returns the total amount or -1 on faulty opertations.
	static int GetAmount(InventoryStorageManagerComponent target, ResourceName prefab)
	{
		if (!target) return -1;
		if (prefab.IsEmpty()) return 0; // an empty prefab slot (LF_PrefabSlots) counts nothing

		// Every item counts its quantity, or 1 without a quantity component. One FindItemsByPrefab walks the
		// storages; what it misses (the hands, the gadget slot, the weapon storage) is CarriedAmount's.
		// Never the engine's GetDepositItemCountByResource: called on a client whose last stack had just gone
		// (paying a fine, depositing all cash) it answered -1 and the engine then held the game thread for
		// 15-30 s (#4824, #4870). validate-no-deposit-count keeps it out.
		array<IEntity> foundItems = FindItemsByPrefab(target, prefab);
		int totalAmount;
		foreach (IEntity item : foundItems)
		{
			int amount = 1;
			LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(item);
			if (quantity) amount = quantity.GetQuantity();
			totalAmount += amount;
		}

		return totalAmount + CarriedAmount(target, prefab, foundItems);
	}

	//------------------------------------------------------------------------------------------------
	//! \ref GetAmount(InventoryStorageManagerComponent, ResourceName)
	static int GetAmount(IEntity target, ResourceName prefab)
	{
		InventoryStorageManagerComponent invManager = LF_InventoryUtils.GetResponsibleStorageManager(target);
		return GetAmount(invManager, prefab);
	}

	//------------------------------------------------------------------------------------------------
	//! Returns actual amount added or 0 on faulty operations.
	static int AddAmount(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount, bool dropOverflow = false)
	{
		if (!storageManager || amount <= 0 || prefab.IsEmpty()) return 0;
		if (!Replication.IsServer()) return 0;

		int remainingAmount = amount;

		bool isQuantityPrefab = SCR_BaseContainerTools.FindComponentSource(Resource.Load(prefab), LF_QuantityComponent) != null;
		if (isQuantityPrefab)
		{
			// Try fill up existing quantity components first
			array<IEntity> prefabItems = FindItemsByPrefab(storageManager, prefab);
			array<LF_QuantityComponent> quantityComponents = LF_QuantityComponent.ExtractQuantityComponents(prefabItems);
			array<LF_QuantityComponent> sortedQuantityComponents = LF_QuantityComponent.SortByQuantity(quantityComponents);
			foreach (LF_QuantityComponent quantityComponent : sortedQuantityComponents)
			{
				// A stack weighs what it holds (#5401): top it up only as far as its storage's weight cap.
				int topUp = remainingAmount;
				int room = LF_QuantityComponent.RoomFor(quantityComponent, quantityComponent.UnitWeight(), topUp);
				if (room == 0)
					continue;
				if (room > 0)
					topUp = room;

				int added;
				quantityComponent.AddQuantity(topUp, true, added);
				remainingAmount -= added;
				if (remainingAmount <= 0) return amount;
			}
		}

		int dropped;
		while (remainingAmount > 0)
		{
			int remainingBefore = remainingAmount;
			IEntity item = LF_Utils.SpawnEntityPrefab(prefab, storageManager.GetOwner().GetOrigin());
			if (!item)
			{
				LF_Debug.Error("Quantity", string.Format("add failed: spawn returned nothing for %1", prefab));
				break;
			}

			// The server's own insert: a restricted storage (hideout stash) takes this carrier-less item (#2584).
			EntityID scope = LF_ServerInsertScope.Begin(item);
			bool inserted = storageManager.TryInsertItem(item);
			LF_ServerInsertScope.End(scope);
			if (!inserted && !dropOverflow)
			{
				LF_Debug.Error("Quantity", string.Format("add failed: inventory rejected %1", prefab));
				SCR_EntityHelper.DeleteEntityAndChildren(item);
				break;
			}

			if (isQuantityPrefab)
			{
				LF_QuantityComponent quantityComponent = LF_Component<LF_QuantityComponent>.Find(item);
				if (!quantityComponent)
				{
					remainingAmount--;
				}
				else
				{
					// A fresh item already holds its configured init quantity, not 1, so its
					// spawn counts towards the total before anything is added on top.
					int spawnedQuantity = quantityComponent.GetQuantity();
					if (remainingAmount > spawnedQuantity)
					{
						// In a storage, grow the new stack only to the weight cap; the rest goes round again (another
						// storage, the feet, or the refusal). On the ground it takes everything.
						int grow = remainingAmount - spawnedQuantity;
						if (inserted)
						{
							int growRoom = LF_QuantityComponent.RoomFor(quantityComponent, quantityComponent.UnitWeight(), grow);
							if (growRoom >= 0)
								grow = growRoom;
						}

						int added;
						quantityComponent.AddQuantity(grow, true, added);
						remainingAmount -= added + spawnedQuantity;
					}
					else
					{
						quantityComponent.SetQuantity(remainingAmount);
						remainingAmount = 0;
					}
				}
			}
			else
			{
				remainingAmount--;
			}

			// The item stays where it spawned, at the owner's feet: count what it holds so the player is told (N1).
			if (!inserted)
				dropped += remainingBefore - remainingAmount;
		}

		if (dropped > 0)
			ReportDropped(storageManager.GetOwner(), prefab, dropped);

		return amount - remainingAmount;
	}

	//------------------------------------------------------------------------------------------------
	//! "No room on you: Apple Juice x1 is on the ground at your feet."
	static string DroppedText(ResourceName prefab, int dropped)
	{
		string name = "#LF-Gather_Unknown";
		UIInfo uiInfo = LF_UIInfoUtils.GetInfo(prefab);
		if (uiInfo && !uiInfo.GetName().IsEmpty())
			name = uiInfo.GetName();

		return LF_Terms.Text("#LF-Inventory_DroppedAtFeet", LF_Terms.Text(name), dropped.ToString());
	}

	//------------------------------------------------------------------------------------------------
	//! A give that did not fit was left on the ground: log it and tell the owner, if a player, where it is.
	protected static void ReportDropped(IEntity owner, ResourceName prefab, int dropped)
	{
		LF_Debug.Warn("Quantity", string.Format("inventory refused %1 x%2: dropped at the feet of %3", prefab, dropped, owner));
		LF_Utils.NotifyEntity(owner, DroppedText(prefab, dropped), "", 6.0);
	}

	//------------------------------------------------------------------------------------------------
	//! \ref AddAmount(InventoryStorageManagerComponent, ResourceName, int, bool)
	static int AddAmount(IEntity target, ResourceName prefab, int amount, bool dropOverflow = false)
	{
		InventoryStorageManagerComponent invManager = LF_InventoryUtils.GetResponsibleStorageManager(target);
		return AddAmount(invManager, prefab, amount, dropOverflow);
	}

	//------------------------------------------------------------------------------------------------
	//! Returns acutal amount removed or 0 on faulty opertations.
	static int RemoveAmount(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount)
	{
		if (!storageManager || amount <= 0 || prefab.IsEmpty()) return 0;
		if (!Replication.IsServer()) return 0;

		int remainingAmount = amount;

		array<IEntity> prefabItems = FindItemsByPrefab(storageManager, prefab);

		if (SCR_BaseContainerTools.FindComponentSource(Resource.Load(prefab), LF_QuantityComponent))
		{
			// Remove lowest quantity first
			array<LF_QuantityComponent> quantityComponents = LF_QuantityComponent.ExtractQuantityComponents(prefabItems);
			array<LF_QuantityComponent> sortedQuantityComponents = LF_QuantityComponent.SortByQuantity(quantityComponents, false);
			foreach (LF_QuantityComponent quantityComponent : sortedQuantityComponents)
			{
				if (remainingAmount <= 0) return amount;
				if (!quantityComponent) continue;

				int quantityChange;
				quantityComponent.AddQuantity(-remainingAmount, true, quantityChange);
				remainingAmount += quantityChange;
				if (remainingAmount <= 0) return amount;
			}
		}
		else
		{
			foreach (IEntity item : prefabItems)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(item);
				if (--remainingAmount <= 0) return amount;
			}
		}

		if (remainingAmount > 0)
			remainingAmount = ConsumeCarried(storageManager, prefab, remainingAmount);

		return amount - remainingAmount;
	}
	
	//------------------------------------------------------------------------------------------------
	//! \ref RemoveAmount(InventoryStorageManagerComponent, ResourceName, int)
	static int RemoveAmount(IEntity target, ResourceName prefab, int amount)
	{
		InventoryStorageManagerComponent invManager = LF_InventoryUtils.GetResponsibleStorageManager(target);
		return RemoveAmount(invManager, prefab, amount);
	}

	//------------------------------------------------------------------------------------------------
	//! Items in the hands are not always in the storage FindItems walks. A log
	//! the player is carrying still counts as an input for a processor.
	static int CarriedAmount(InventoryStorageManagerComponent storageManager, ResourceName prefab, array<IEntity> alreadyFound)
	{
		if (!storageManager || prefab.IsEmpty())
			return 0;

		IEntity owner = storageManager.GetOwner();
		if (!owner)
			return 0;

		int total;
		array<IEntity> carried = CollectCarried(owner);
		foreach (IEntity item : carried)
			total += AmountOfCarried(item, prefab, alreadyFound);

		return total;
	}

	//------------------------------------------------------------------------------------------------
	//! Every item the character holds outside the storages FindItems walks, each once: right hand,
	//! left gadget, the hand storage, and the equipped-weapon storage (a pickaxe is a weapon-slot
	//! item that GetDepositItemCountByResource never searches).
	static array<IEntity> CollectCarried(IEntity owner)
	{
		array<IEntity> carried = {};
		if (!owner)
			return carried;

		CharacterControllerComponent controller = LF_Component<CharacterControllerComponent>.Find(owner);
		if (controller)
		{
			AddUnique(carried, controller.GetRightHandItem());
			AddUnique(carried, controller.GetAttachedGadgetAtLeftHandSlot());
		}

		array<IEntity> stored = {};
		LF_HandInventoryStorageComponent hands = LF_Component<LF_HandInventoryStorageComponent>.Find(owner);
		if (hands)
			hands.GetAll(stored);

		EquipedWeaponStorageComponent weaponStorage = LF_Component<EquipedWeaponStorageComponent>.Find(owner);
		if (weaponStorage)
			weaponStorage.GetAll(stored);

		foreach (IEntity storedItem : stored)
			AddUnique(carried, storedItem);

		return carried;
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddUnique(array<IEntity> list, IEntity item)
	{
		if (item && list.Find(item) < 0)
			list.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	static int AmountOfCarried(IEntity item, ResourceName prefab, array<IEntity> alreadyFound)
	{
		if (!item || !LF_Utils.SamePrefab(LF_Utils.GetPrefabName(item), prefab))
			return 0;

		if (alreadyFound)
		{
			foreach (IEntity found : alreadyFound)
			{
				if (found == item)
					return 0;
			}
		}

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(item);
		if (quantity)
			return quantity.GetQuantity();
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	static int ConsumeCarried(InventoryStorageManagerComponent storageManager, ResourceName prefab, int remainingAmount)
	{
		if (!storageManager || remainingAmount <= 0)
			return remainingAmount;

		IEntity owner = storageManager.GetOwner();
		if (!owner)
			return remainingAmount;

		CharacterControllerComponent controller = LF_Component<CharacterControllerComponent>.Find(owner);
		if (!controller)
			return remainingAmount;

		array<IEntity> carried = CollectCarried(owner);
		foreach (IEntity item : carried)
		{
			remainingAmount = ConsumeOneCarried(controller, item, prefab, remainingAmount);
			if (remainingAmount <= 0)
				return 0;
		}

		return remainingAmount;
	}

	//------------------------------------------------------------------------------------------------
	static int ConsumeOneCarried(CharacterControllerComponent controller, IEntity item, ResourceName prefab, int remainingAmount)
	{
		if (!item || remainingAmount <= 0 || !LF_Utils.SamePrefab(LF_Utils.GetPrefabName(item), prefab))
			return remainingAmount;

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(item);
		if (quantity)
		{
			int quantityChange;
			quantity.AddQuantity(-remainingAmount, true, quantityChange);
			remainingAmount += quantityChange;
			return remainingAmount;
		}

		if (controller.GetAttachedGadgetAtLeftHandSlot() == item)
			controller.RemoveGadgetFromHand(true);

		SCR_EntityHelper.DeleteEntityAndChildren(item);
		remainingAmount--;
		return remainingAmount;
	}
}
