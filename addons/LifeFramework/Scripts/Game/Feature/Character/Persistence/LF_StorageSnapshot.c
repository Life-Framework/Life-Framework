//------------------------------------------------------------------------------------------------
//! One item in a storage snapshot. The snapshot is a flat list: m_iParent is the index of the
//! item this one sits in (-1 = the snapshot root, e.g. the character), m_iStorage is the index of
//! the storage component on that parent (FindComponents order), m_iSlot the slot id in it.
class LF_StorageItemRecord : Managed
{
	string m_sPrefab;
	int m_iQuantity = 1;
	int m_iParent = -1;
	int m_iStorage;
	int m_iSlot = -1;

	//! Rounds in a magazine, -1 for anything that is not one. Not part of the carried payload's
	//! positional format: it travels in the separate itemstate payload (save version 9).
	[NonSerialized()]
	int m_iAmmo = -1;

	//! Fence serial (#470), empty when the item has none. Travels in the separate itemserials
	//! payload (save version 22), like the ammo.
	[NonSerialized()]
	string m_sSerial;

	//! Flagged stolen (LF_StolenGoods, #1855). Travels in the separate itemstolen payload (save
	//! version 35), like the serial.
	[NonSerialized()]
	bool m_bStolen;

	//! House a key opens (LF_KeyComponent, #2410), empty for anything that is not a bound house
	//! key. Travels in the separate itemkeys payload (save version 47), like the serial.
	[NonSerialized()]
	string m_sHouseKey;

	//! Condition of a gathering tool (LF_ToolConditionComponent, #4821), -1 for anything that is not
	//! one. Travels in the separate "toolcondition" save section, like the house key.
	[NonSerialized()]
	float m_fToolCondition = -1;

	//! A crate the weekly boat landed (LF_BoatContact, #5581). Travels in the separate "boatcrate"
	//! save section, like the stolen flag.
	[NonSerialized()]
	bool m_bBoatCrate;

	//! The UTC day key of the reserve run a cash box was taken in (LF_ReserveCashBoxComponent), 0 for
	//! anything else. Travels in the "reserve" save section, like the boat crate mark.
	[NonSerialized()]
	int m_iReserveRun;

	//------------------------------------------------------------------------------------------------
	static LF_StorageItemRecord Create(string prefab, int quantity, int parent, int storage, int slot)
	{
		LF_StorageItemRecord record();
		record.m_sPrefab = prefab;
		record.m_iQuantity = quantity;
		record.m_iParent = parent;
		record.m_iStorage = storage;
		record.m_iSlot = slot;
		return record;
	}
}

//------------------------------------------------------------------------------------------------
//! Per-item state of one snapshot, parallel to its item list: magazine ammo by item index (-1 =
//! not a magazine). Its own payload so the carried record format stays positional and unchanged.
class LF_StorageItemStateRecord : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	ref array<int> m_aAmmo = {};
}

//------------------------------------------------------------------------------------------------
//! Fence serials of one snapshot, parallel to its item list ("" = unstamped). The itemserials
//! payload (save version 22), keyed by the snapshot's stable owner key and slot name.
class LF_StorageItemSerialRecord : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	ref array<string> m_aSerials = {};
}

//------------------------------------------------------------------------------------------------
//! House keys of one snapshot (#2410), parallel to its item list ("" = not a bound house key). The
//! itemkeys payload (save version 47), keyed by the snapshot's stable owner key and slot name.
class LF_StorageItemKeyRecord : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	ref array<string> m_aHouseKeys = {};
}

//------------------------------------------------------------------------------------------------
//! Stolen items of one snapshot (#1855): the item indexes flagged stolen, and the snapshot's item
//! count so a load applies them only to the same list. The itemstolen payload (save version 35),
//! keyed by the snapshot's stable owner key and slot name.
class LF_StorageItemStolenRecord : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	int m_iItemCount;
	ref array<int> m_aStolen = {};
}

//------------------------------------------------------------------------------------------------
//! A named inventory tree owned by a stable key. One owner can hold several named snapshots
//! (SLOT_CARRIED, and the duty desk's police_duty / civilian_stash pair) without a format change.
class LF_StorageSnapshotRecord : Managed
{
	static const int VERSION = 1;

	int m_iVersion = VERSION;
	string m_sOwnerKey;
	string m_sSlot;
	ref array<ref LF_StorageItemRecord> m_aItems = {};

	//------------------------------------------------------------------------------------------------
	static LF_StorageSnapshotRecord Create(string ownerKey, string slot)
	{
		LF_StorageSnapshotRecord record();
		record.m_iVersion = VERSION;
		record.m_sOwnerKey = ownerKey;
		record.m_sSlot = slot;
		record.m_aItems = {};
		return record;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Sum of quantities of the prefab across the whole tree.
	int CountPrefab(string prefab)
	{
		int total;
		foreach (LF_StorageItemRecord item : m_aItems)
		{
			if (item && LF_Utils.SamePrefab(item.m_sPrefab, prefab))
				total += item.m_iQuantity;
		}

		return total;
	}
}

//------------------------------------------------------------------------------------------------
//! Persisted inventory trees keyed by (owner key, slot name). The player's carried inventory is
//! keyed by the character persistence id under SLOT_CARRIED.
//!
//! CAPTURE. Walks every storage component of the root, slot by slot, recursively, and records
//! prefab + quantity + position in the tree. Never stores IEntity or EntityID.
//!
//! APPLY. Reconciles a live root against a snapshot: an occupant that matches a record (same
//! storage, same prefab) is kept and its quantity set; an occupant no record claims is deleted;
//! a record nothing matches is spawned and inserted. Applying twice leaves the same tree
//! (idempotent), and a prefab's default contents (a jacket's default pocket item, a weapon's
//! default magazine) never come back on top of what the player actually had. A record whose
//! prefab does not load is skipped with its children and logged once (LF_SaveIds.NoteMissing);
//! the snapshot holds it through later captures (Set, CarryHeld) until the content returns.
//!
//! DEATH. "Death drops what you carry": the body keeps the items, the account does not. The
//! carried snapshot is dropped at death and a dead character is never captured, so the restart
//! cannot hand the items back next to the lootable body.
//!
//! PERSISTENCE. ExportAll / ApplyAll are the "carried" payload of LF_PersistenceComponentSerializer
//! (save version 6+). CaptureAllPlayers runs at the start of that payload write (autosave, manual
//! and shutdown save points); the disconnect path captures the leaving player first.
//------------------------------------------------------------------------------------------------
class LF_StorageSnapshot
{
	static const string SLOT_CARRIED = "carried";
	static const string FEATURE = "CarriedInventory";

	protected static ref map<string, ref LF_StorageSnapshotRecord> s_mSnapshots;
	//! Depth of Apply calls running: a restore puts saved items back and no count cap refuses them.
	protected static int s_iApplying;

	//------------------------------------------------------------------------------------------------
	//! Server: whether a saved snapshot is being put back right now. A storage that caps how many
	//! items it takes lets these through: a refused restore insert is deleted and the next capture
	//! saves the cut (#5298). The cap refuses only what a player adds next.
	static bool IsApplying()
	{
		return s_iApplying > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_StorageSnapshotRecord> Snapshots()
	{
		if (!s_mSnapshots)
			s_mSnapshots = new map<string, ref LF_StorageSnapshotRecord>();

		return s_mSnapshots;
	}

	//------------------------------------------------------------------------------------------------
	protected static string MakeKey(string ownerKey, string slot)
	{
		return ownerKey + "|" + slot;
	}

	//------------------------------------------------------------------------------------------------
	static bool Has(string ownerKey, string slot)
	{
		return Get(ownerKey, slot) != null;
	}

	//------------------------------------------------------------------------------------------------
	static LF_StorageSnapshotRecord Get(string ownerKey, string slot)
	{
		if (ownerKey.IsEmpty() || slot.IsEmpty())
			return null;

		return Snapshots().Get(MakeKey(ownerKey, slot));
	}

	//------------------------------------------------------------------------------------------------
	static void Set(notnull LF_StorageSnapshotRecord record)
	{
		if (record.m_sOwnerKey.IsEmpty() || record.m_sSlot.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "snapshot refused: empty owner key or slot");
			return;
		}

		string key = MakeKey(record.m_sOwnerKey, record.m_sSlot);
		LF_StorageSnapshotRecord previous = Snapshots().Get(key);
		if (previous && previous != record)
		{
			int held = CarryHeld(previous, record);
			if (held > 0)
				LF_SaveIds.NoteHeld(key, string.Format("%1/%2 holds %3 item(s) whose content is missing (#965)", record.m_sOwnerKey, record.m_sSlot, held));
		}

		Snapshots().Set(key, record);
	}

	//------------------------------------------------------------------------------------------------
	//! Missing content is held, never dropped (#965). An item whose prefab does not load never
	//! spawned, so a fresh capture cannot see it; this copies it (and what was inside it) from the
	//! snapshot being replaced into the new one. It goes back into the container it was in when the
	//! new capture still has that container (matched by the chain of prefabs above it), otherwise
	//! onto the root. Ammo and serial ride along.
	//! \return Number of items carried over.
	static int CarryHeld(notnull LF_StorageSnapshotRecord previous, notnull LF_StorageSnapshotRecord next)
	{
		if (!previous.m_aItems || previous.m_aItems.IsEmpty())
			return 0;

		if (!next.m_aItems)
			next.m_aItems = {};

		int count = previous.m_aItems.Count();
		array<bool> held = {};
		held.Resize(count);
		bool any;
		for (int index = 0; index < count; index++)
		{
			LF_StorageItemRecord item = previous.m_aItems[index];
			if (!item)
				continue;

			bool parentHeld = item.m_iParent >= 0 && item.m_iParent < index && held[item.m_iParent];
			held[index] = parentHeld || !LF_SaveIds.PrefabLoads(item.m_sPrefab);
			if (held[index])
				any = true;
		}

		if (!any)
			return 0;

		// Only a fresh capture lacks them: one built from records (a load, a stored slot) names its
		// held items already, and carrying would copy them twice.
		foreach (LF_StorageItemRecord nextItem : next.m_aItems)
		{
			if (nextItem && !nextItem.m_sPrefab.IsEmpty() && !LF_SaveIds.PrefabLoads(nextItem.m_sPrefab))
				return 0;
		}

		// Prefab chains of both trees, to find a held item's container in the new capture.
		array<string> previousChains = {};
		BuildChains(previous.m_aItems, previousChains);
		array<string> nextChains = {};
		BuildChains(next.m_aItems, nextChains);
		array<bool> taken = {};
		taken.Resize(nextChains.Count());
		// Previous container index -> its match in the new capture, so held siblings stay together.
		map<int, int> containers = new map<int, int>();

		array<int> moved = {};
		moved.Resize(count);
		int carried;
		for (int heldIndex = 0; heldIndex < count; heldIndex++)
		{
			moved[heldIndex] = -1;
			if (!held[heldIndex])
				continue;

			LF_StorageItemRecord source = previous.m_aItems[heldIndex];
			LF_StorageItemRecord copy = LF_StorageItemRecord.Create(source.m_sPrefab, source.m_iQuantity, -1, source.m_iStorage, source.m_iSlot);
			copy.m_iAmmo = source.m_iAmmo;
			copy.m_sSerial = source.m_sSerial;
			copy.m_bStolen = source.m_bStolen;
			copy.m_sHouseKey = source.m_sHouseKey;
			copy.m_fToolCondition = source.m_fToolCondition;
			copy.m_bBoatCrate = source.m_bBoatCrate;
			copy.m_iReserveRun = source.m_iReserveRun;
			int parent = source.m_iParent;
			if (parent >= 0 && parent < heldIndex && held[parent])
			{
				copy.m_iParent = moved[parent];
			}
			else if (parent >= 0 && parent < count)
			{
				int container;
				if (!containers.Find(parent, container))
				{
					container = FindChain(nextChains, taken, previousChains[parent]);
					containers.Set(parent, container);
				}

				copy.m_iParent = container;
			}

			moved[heldIndex] = next.m_aItems.Count();
			next.m_aItems.Insert(copy);
			carried++;
		}

		return carried;
	}

	//------------------------------------------------------------------------------------------------
	//! Each item's chain of prefab GUIDs from the root ("/A/B"), parallel to the list.
	protected static void BuildChains(array<ref LF_StorageItemRecord> items, notnull array<string> chains)
	{
		chains.Clear();
		if (!items)
			return;

		for (int index = 0; index < items.Count(); index++)
		{
			LF_StorageItemRecord item = items[index];
			string parentChain;
			if (item && item.m_iParent >= 0 && item.m_iParent < index)
				parentChain = chains[item.m_iParent];

			string prefab;
			if (item)
				prefab = LF_Utils.PrefabGuid(item.m_sPrefab);

			chains.Insert(parentChain + "/" + prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return The first item of the chain, preferring one no held item went into yet; -1 for none.
	protected static int FindChain(array<string> chains, array<bool> taken, string chain)
	{
		int fallback = -1;
		for (int index = 0; index < chains.Count(); index++)
		{
			if (chains[index] != chain)
				continue;

			if (!taken[index])
			{
				taken[index] = true;
				return index;
			}

			if (fallback == -1)
				fallback = index;
		}

		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	static bool Clear(string ownerKey, string slot)
	{
		if (!s_mSnapshots || ownerKey.IsEmpty())
			return false;

		string key = MakeKey(ownerKey, slot);
		if (!s_mSnapshots.Contains(key))
			return false;

		s_mSnapshots.Remove(key);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Drops every snapshot of one slot (the carried-gear persistence switch, #689).
	//! \return How many snapshots were dropped.
	static int ClearSlot(string slot)
	{
		if (!s_mSnapshots)
			return 0;

		array<string> keys = {};
		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (record && record.m_sSlot == slot)
				keys.Insert(key);
		}

		foreach (string dropKey : keys)
		{
			s_mSnapshots.Remove(dropKey);
		}

		return keys.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Removes every item of one prefab that holds nothing from the snapshots of one slot (the cash
	//! persistence switch, #689). The items after a removed one move up, so their parent indexes are
	//! remapped; their ammo and serial travel on the item record and stay with it.
	//! \return The total quantity removed.
	static int StripPrefab(string slot, ResourceName prefab)
	{
		if (!s_mSnapshots || prefab.IsEmpty())
			return 0;

		int removed;
		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || record.m_sSlot != slot || !record.m_aItems)
				continue;

			removed += StripPrefabFrom(record, prefab);
		}

		return removed;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The quantity of the prefab removed from one record (only items nothing sits in).
	//! \param[in] limit At most this many (a bigger stack is cut by the part needed); 0 removes them all.
	static int StripPrefabFrom(notnull LF_StorageSnapshotRecord record, ResourceName prefab, int limit = 0)
	{
		int count = record.m_aItems.Count();
		array<bool> holds = {};
		holds.Resize(count);
		foreach (LF_StorageItemRecord held : record.m_aItems)
		{
			if (held && held.m_iParent >= 0 && held.m_iParent < count)
				holds[held.m_iParent] = true;
		}

		int removed;
		array<int> newIndex = {};
		newIndex.Resize(count);
		array<ref LF_StorageItemRecord> kept = {};
		for (int index = 0; index < count; index++)
		{
			LF_StorageItemRecord entry = record.m_aItems[index];
			bool wanted = entry && !holds[index] && LF_Utils.SamePrefab(entry.m_sPrefab, prefab);
			if (wanted && limit > 0 && removed >= limit)
				wanted = false;

			if (wanted && limit > 0 && entry.m_iQuantity > limit - removed)
			{
				// A stack bigger than what is still to go: cut it and keep the rest.
				entry.m_iQuantity = entry.m_iQuantity - (limit - removed);
				removed = limit;
				wanted = false;
			}

			if (wanted)
			{
				removed += entry.m_iQuantity;
				newIndex[index] = -1;
				continue;
			}

			newIndex[index] = kept.Count();
			kept.Insert(entry);
		}

		if (kept.Count() == count)
			return removed;

		foreach (LF_StorageItemRecord moved : kept)
		{
			if (moved && moved.m_iParent >= 0 && moved.m_iParent < count)
				moved.m_iParent = newIndex[moved.m_iParent];
		}

		record.m_aItems = kept;
		return removed;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes the items whose \p drop entry is true from one record, keeping each kept item's parent.
	//! An item something sits in stays. \p drop is indexed like the record's items.
	//! \return The quantity removed.
	static int StripAt(notnull LF_StorageSnapshotRecord record, notnull array<bool> drop)
	{
		int count = record.m_aItems.Count();
		array<bool> holds = {};
		holds.Resize(count);
		foreach (LF_StorageItemRecord held : record.m_aItems)
		{
			if (held && held.m_iParent >= 0 && held.m_iParent < count)
				holds[held.m_iParent] = true;
		}

		int removed;
		array<int> newIndex = {};
		newIndex.Resize(count);
		array<ref LF_StorageItemRecord> kept = {};
		for (int index = 0; index < count; index++)
		{
			LF_StorageItemRecord entry = record.m_aItems[index];
			if (entry && !holds[index] && index < drop.Count() && drop[index])
			{
				removed += entry.m_iQuantity;
				newIndex[index] = -1;
				continue;
			}

			newIndex[index] = kept.Count();
			kept.Insert(entry);
		}

		if (kept.Count() == count)
			return removed;

		foreach (LF_StorageItemRecord moved : kept)
		{
			if (moved && moved.m_iParent >= 0 && moved.m_iParent < count)
				moved.m_iParent = newIndex[moved.m_iParent];
		}

		record.m_aItems = kept;
		return removed;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes one item of the prefab from one stored snapshot (a held cargo the restart refunds, #2481).
	//! \return How many were removed (0 or 1); 0 when the snapshot is not stored or holds none.
	static int StripOne(string ownerKey, string slot, ResourceName prefab)
	{
		if (ownerKey.IsEmpty() || prefab.IsEmpty())
			return 0;

		LF_StorageSnapshotRecord record = Get(ownerKey, slot);
		if (!record || !record.m_aItems)
			return 0;

		return StripPrefabFrom(record, prefab, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Death drops what you carry: the account loses the carried snapshot, the body keeps the items.
	static void OnCharacterDied(string characterId)
	{
		if (characterId.IsEmpty())
			return;

		if (Clear(characterId, SLOT_CARRIED))
			LF_Debug.Info(FEATURE, string.Format("carried snapshot dropped at death for character %1", characterId));
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_StorageSnapshotRecord> ExportAll()
	{
		array<ref LF_StorageSnapshotRecord> records = new array<ref LF_StorageSnapshotRecord>();
		if (!s_mSnapshots)
			return records;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (record)
				records.Insert(record);
		}

		return records;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the whole store (idempotent).
	static void ApplyAll(array<ref LF_StorageSnapshotRecord> records)
	{
		s_mSnapshots = new map<string, ref LF_StorageSnapshotRecord>();
		if (!records)
			return;

		foreach (LF_StorageSnapshotRecord record : records)
		{
			if (!record || record.m_sOwnerKey.IsEmpty() || record.m_sSlot.IsEmpty())
			{
				LF_Debug.Error(FEATURE, "load skipped a snapshot without owner key or slot");
				continue;
			}

			if (!record.m_aItems)
				record.m_aItems = {};

			Snapshots().Set(MakeKey(record.m_sOwnerKey, record.m_sSlot), record);
		}

		// Placed storage (a hideout stash) reads its record from this store; put it back a frame later.
		LF_PersistentStorageComponent.ScheduleRestoreAllPlaced();
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mSnapshots = null;
		s_iApplying = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether the character entity is alive (a dead body is never captured).
	static bool IsAlive(IEntity character)
	{
		if (!character)
			return false;

		// The damage manager is destroyed the moment the character dies; the controller's life
		// state follows a frame later. Either one means dead.
		DamageManagerComponent damage = DamageManagerComponent.Cast(character.FindComponent(DamageManagerComponent));
		if (damage && damage.IsDestroyed())
			return false;

		CharacterControllerComponent controller = CharacterControllerComponent.Cast(character.FindComponent(CharacterControllerComponent));
		if (controller && controller.GetLifeState() == ECharacterLifeState.DEAD)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Captures a living character's carried inventory under its character id. A dead character
	//! drops the snapshot instead.
	//! \return True when a snapshot was stored.
	static bool CaptureCarried(string characterId, IEntity character)
	{
		if (characterId.IsEmpty() || !character)
			return false;

		if (!IsAlive(character))
		{
			OnCharacterDied(characterId);
			return false;
		}

		LF_StorageSnapshotRecord record = Capture(characterId, SLOT_CARRIED, character);
		if (!record)
			return false;

		Set(record);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: refreshes the carried snapshot of every connected player with a living character.
	//! \return Number of characters captured.
	static int CaptureAllPlayers()
	{
		if (!Replication.IsServer() || !GetGame())
			return 0;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!playerManager || !accounts)
			return 0;

		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);
		int captured;
		foreach (int playerId : playerIds)
		{
			if (CapturePlayer(playerId))
				captured++;
		}

		return captured;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: captures one player's carried inventory (disconnect, save point).
	static bool CapturePlayer(int playerId)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!playerManager || !accounts)
			return false;

		IEntity controlled = playerManager.GetPlayerControlledEntity(playerId);
		if (!controlled || !SCR_ChimeraCharacter.Cast(controlled))
			return false;

		string uid = LF_Utils.GetPlayerUID(playerId);
		if (uid.IsEmpty())
			return false;

		LF_PlayerAccount account = accounts.GetAccount(uid);
		if (!account || !account.GetActiveCharacter())
			return false;

		return CaptureCarried(account.GetActiveCharacter().GetId(), controlled);
	}

	//------------------------------------------------------------------------------------------------
	//! Builds a snapshot of the root's storage tree without storing it.
	static LF_StorageSnapshotRecord Capture(string ownerKey, string slot, IEntity root)
	{
		if (!root)
		{
			LF_Debug.Error(FEATURE, string.Format("capture refused for %1/%2: no entity", ownerKey, slot));
			return null;
		}

		LF_StorageSnapshotRecord record = LF_StorageSnapshotRecord.Create(ownerKey, slot);
		array<IEntity> visited = {};
		CaptureChildren(root, -1, record.m_aItems, visited);
		return record;
	}

	//------------------------------------------------------------------------------------------------
	protected static void CollectStorages(IEntity owner, notnull array<BaseInventoryStorageComponent> storages)
	{
		array<Managed> components = {};
		owner.FindComponents(BaseInventoryStorageComponent, components);
		foreach (Managed component : components)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(component);
			if (storage)
				storages.Insert(storage);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void CaptureChildren(IEntity owner, int parentIndex, notnull array<ref LF_StorageItemRecord> items, notnull array<IEntity> visited)
	{
		array<BaseInventoryStorageComponent> storages = {};
		CollectStorages(owner, storages);
		for (int storageIndex = 0; storageIndex < storages.Count(); storageIndex++)
		{
			BaseInventoryStorageComponent storage = storages[storageIndex];
			int slots = storage.GetSlotsCount();
			for (int slot = 0; slot < slots; slot++)
			{
				IEntity item = storage.Get(slot);
				if (!item || visited.Find(item) != -1)
					continue;

				visited.Insert(item);
				string prefab = LF_Utils.GetPrefabName(item);
				if (prefab.IsEmpty())
				{
					LF_Debug.Warn(FEATURE, string.Format("capture skipped an item without a prefab in %1", LF_Utils.GetPrefabName(owner)));
					continue;
				}

				int quantity = 1;
				LF_QuantityComponent quantityComponent = LF_QuantityComponent.Cast(item.FindComponent(LF_QuantityComponent));
				if (quantityComponent)
					quantity = quantityComponent.GetQuantity();

				LF_StorageItemRecord record = LF_StorageItemRecord.Create(prefab, quantity, parentIndex, storageIndex, slot);
				BaseMagazineComponent magazine = BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent));
				if (magazine)
					record.m_iAmmo = magazine.GetAmmoCount();

				LF_SerialComponent serialComponent = LF_SerialComponent.Cast(item.FindComponent(LF_SerialComponent));
				if (serialComponent)
					record.m_sSerial = serialComponent.GetSerial();

				record.m_bStolen = LF_StolenGoods.IsStolen(item);
				record.m_bBoatCrate = LF_BoatContact.IsBoatCrate(item);
				record.m_iReserveRun = LF_ReserveCashBox.RunOf(item);

				LF_KeyComponent houseKey = LF_KeyComponent.Cast(item.FindComponent(LF_KeyComponent));
				if (houseKey)
					record.m_sHouseKey = houseKey.GetHouseIdentifier();

				LF_ToolConditionComponent toolCondition = LF_ToolConditionComponent.Of(item);
				if (toolCondition)
					record.m_fToolCondition = toolCondition.GetCondition();

				items.Insert(record);
				CaptureChildren(item, items.Count() - 1, items, visited);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: makes the root's storage tree equal the snapshot. Safe to call twice.
	//! \return Number of items spawned (0 on a second apply of the same snapshot).
	static int Apply(IEntity root, LF_StorageSnapshotRecord record)
	{
		if (!root || !record || !record.m_aItems)
		{
			LF_Debug.Error(FEATURE, "apply refused: no entity or no snapshot");
			return 0;
		}

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(root);
		if (!manager)
		{
			LF_Debug.Error(FEATURE, string.Format("apply refused for %1/%2: %3 has no inventory storage manager", record.m_sOwnerKey, record.m_sSlot, LF_Utils.GetPrefabName(root)));
			return 0;
		}

		array<IEntity> resolved = {};
		resolved.Resize(record.m_aItems.Count());
		s_iApplying++;
		int spawned = ApplyChildren(manager, root, -1, record.m_aItems, resolved);
		s_iApplying--;
		LF_Debug.Info(FEATURE, string.Format("applied %1/%2: %3 record(s), %4 spawned", record.m_sOwnerKey, record.m_sSlot, record.m_aItems.Count(), spawned));
		return spawned;
	}

	//------------------------------------------------------------------------------------------------
	protected static int ApplyChildren(InventoryStorageManagerComponent manager, IEntity owner, int parentIndex, array<ref LF_StorageItemRecord> items, array<IEntity> resolved)
	{
		array<BaseInventoryStorageComponent> storages = {};
		CollectStorages(owner, storages);

		// Current occupants of the owner's storages.
		array<IEntity> occupants = {};
		array<int> occupantStorage = {};
		array<int> occupantSlot = {};
		for (int storageIndex = 0; storageIndex < storages.Count(); storageIndex++)
		{
			BaseInventoryStorageComponent storage = storages[storageIndex];
			int slots = storage.GetSlotsCount();
			for (int slot = 0; slot < slots; slot++)
			{
				IEntity occupant = storage.Get(slot);
				if (!occupant || occupants.Find(occupant) != -1)
					continue;

				occupants.Insert(occupant);
				occupantStorage.Insert(storageIndex);
				occupantSlot.Insert(slot);
			}
		}

		array<bool> claimed = {};
		claimed.Resize(occupants.Count());
		array<int> children = {};
		array<int> pending = {};
		for (int index = 0; index < items.Count(); index++)
		{
			LF_StorageItemRecord item = items[index];
			if (!item || item.m_iParent != parentIndex)
				continue;

			children.Insert(index);
			int match = FindOccupant(item, occupants, occupantStorage, occupantSlot, claimed, true);
			if (match == -1)
				match = FindOccupant(item, occupants, occupantStorage, occupantSlot, claimed, false);

			if (match == -1)
			{
				pending.Insert(index);
				continue;
			}

			claimed[match] = true;
			resolved[index] = occupants[match];
			SetQuantity(occupants[match], item);
			SetAmmo(occupants[match], item);
			SetSerial(occupants[match], item);
			SetStolen(occupants[match], item);
			SetHouseKey(occupants[match], item);
			SetToolCondition(occupants[match], item);
			SetBoatCrate(occupants[match], item);
			LF_ReserveCashBox.RestoreRun(occupants[match], item.m_iReserveRun);
		}

		// What the snapshot does not list is not carried: default prefab contents included.
		for (int occupantIndex = 0; occupantIndex < occupants.Count(); occupantIndex++)
		{
			if (claimed[occupantIndex])
				continue;

			IEntity extra = occupants[occupantIndex];
			if (!manager.TryDeleteItem(extra))
				SCR_EntityHelper.DeleteEntityAndChildren(extra);
		}

		int spawned;
		foreach (int pendingIndex : pending)
		{
			IEntity created = SpawnInto(manager, owner, storages, items[pendingIndex]);
			if (!created)
				continue;

			resolved[pendingIndex] = created;
			spawned++;
		}

		foreach (int childIndex : children)
		{
			IEntity child = resolved[childIndex];
			if (child)
				spawned += ApplyChildren(manager, child, childIndex, items, resolved);
		}

		return spawned;
	}

	//------------------------------------------------------------------------------------------------
	protected static int FindOccupant(LF_StorageItemRecord item, array<IEntity> occupants, array<int> occupantStorage, array<int> occupantSlot, array<bool> claimed, bool exactSlot)
	{
		for (int index = 0; index < occupants.Count(); index++)
		{
			if (claimed[index] || occupantStorage[index] != item.m_iStorage)
				continue;

			if (exactSlot && occupantSlot[index] != item.m_iSlot)
				continue;

			if (LF_Utils.SamePrefab(LF_Utils.GetPrefabName(occupants[index]), item.m_sPrefab))
				return index;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetQuantity(IEntity entity, LF_StorageItemRecord item)
	{
		LF_QuantityComponent quantity = LF_QuantityComponent.Cast(entity.FindComponent(LF_QuantityComponent));
		if (!quantity || item.m_iQuantity < 1 || quantity.GetQuantity() == item.m_iQuantity)
			return;

		int amount = item.m_iQuantity;
		int max = quantity.GetMaxQuantity();
		if (max > 0 && amount > max)
		{
			LF_Debug.Warn(FEATURE, string.Format("restored %1 quantity %2 clamped to max %3", item.m_sPrefab, amount, max));
			amount = max;
		}

		quantity.SetQuantity(amount);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a magazine gets back the rounds it held. SetAmmoCount runs on the master only.
	protected static void SetAmmo(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_iAmmo < 0)
			return;

		BaseMagazineComponent magazine = BaseMagazineComponent.Cast(entity.FindComponent(BaseMagazineComponent));
		if (!magazine || magazine.GetAmmoCount() == item.m_iAmmo)
			return;

		int ammo = Math.ClampInt(item.m_iAmmo, 0, magazine.GetMaxAmmoCount());
		magazine.SetAmmoCount(ammo);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a house key gets back the house it opens (#2410). An item without the component is
	//! skipped with a warning.
	protected static void SetHouseKey(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_sHouseKey.IsEmpty())
			return;

		LF_KeyComponent key = LF_KeyComponent.Cast(entity.FindComponent(LF_KeyComponent));
		if (!key)
		{
			LF_Debug.Warn(FEATURE, string.Format("house key %1 not restored: %2 has no key component", item.m_sHouseKey, item.m_sPrefab));
			return;
		}

		key.SetHouseIdentifier(item.m_sHouseKey);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a gathering tool gets back its condition (#4821). A record without one (-1) leaves the
	//! tool as it is; an item without the component is skipped.
	protected static void SetToolCondition(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_fToolCondition < 0)
			return;

		LF_ToolConditionComponent tool = LF_ToolConditionComponent.Of(entity);
		if (!tool)
		{
			LF_Debug.Warn(FEATURE, string.Format("tool condition %1 not restored: %2 has no tool condition component", item.m_fToolCondition, item.m_sPrefab));
			return;
		}

		tool.SetCondition(item.m_fToolCondition);
	}

	//------------------------------------------------------------------------------------------------
	//! The "toolcondition" section (#4821): one row per stored snapshot that holds a gathering tool,
	//! its conditions parallel to the item list (-1 = not a tool).
	static array<ref LF_StorageToolConditionRecord> ExportToolConditions()
	{
		array<ref LF_StorageToolConditionRecord> rows = new array<ref LF_StorageToolConditionRecord>();
		if (!s_mSnapshots)
			return rows;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageToolConditionRecord row = new LF_StorageToolConditionRecord();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			bool any;
			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				float condition = -1;
				if (item)
					condition = item.m_fToolCondition;

				if (condition >= 0)
					any = true;

				row.m_aConditions.Insert(condition);
			}

			if (any)
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. Replacement: every item of a matched
	//! snapshot takes the row's value. A row whose snapshot is gone or whose item count differs is
	//! skipped with a warning (those tools come back at full).
	//! \return Number of snapshots that took their tool conditions.
	static int ApplyToolConditions(array<ref LF_StorageToolConditionRecord> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_StorageToolConditionRecord row : rows)
		{
			if (!row || !row.m_aConditions)
				continue;

			LF_StorageSnapshotRecord record = Get(row.m_sOwnerKey, row.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != row.m_aConditions.Count())
			{
				LF_Debug.Warn(FEATURE, string.Format("tool conditions for %1/%2 skipped: no matching snapshot", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				if (record.m_aItems[index])
					record.m_aItems[index].m_fToolCondition = row.m_aConditions[index];
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a stamped item gets its serial back. An item without the component is skipped.
	protected static void SetSerial(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_sSerial.IsEmpty())
			return;

		LF_SerialComponent serial = LF_SerialComponent.Cast(entity.FindComponent(LF_SerialComponent));
		if (!serial)
		{
			LF_Debug.Warn(FEATURE, string.Format("serial %1 not restored: %2 has no serial component", item.m_sSerial, item.m_sPrefab));
			return;
		}

		if (serial.GetSerial() != item.m_sSerial)
			serial.RestoreSerial(item.m_sSerial);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a restored item that was stolen is flagged again, so a restart or a reconnect does not
	//! launder it (#1855). A record that is not stolen never clears a live flag.
	protected static void SetStolen(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_bStolen && !LF_StolenGoods.IsStolen(entity))
			LF_StolenGoods.Mark(entity);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a restored boat crate is a boat crate again (#5581), so a relog or a restart does not turn
	//! it into a plain crate the outpost buyer refuses. The record decides: a live crate a plain record
	//! claims (matched by prefab) loses its mark, so a mark is never copied onto a second crate.
	protected static void SetBoatCrate(IEntity entity, LF_StorageItemRecord item)
	{
		if (item.m_bBoatCrate)
			LF_BoatContact.MarkBoatCrate(entity);
		else
			LF_BoatContact.UnmarkBoatCrate(entity);
	}

	//------------------------------------------------------------------------------------------------
	//! The itemstolen payload: one record per stored snapshot that holds a stolen item.
	static array<ref LF_StorageItemStolenRecord> ExportItemStolen()
	{
		array<ref LF_StorageItemStolenRecord> rows = new array<ref LF_StorageItemStolenRecord>();
		if (!s_mSnapshots)
			return rows;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageItemStolenRecord row = new LF_StorageItemStolenRecord();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			row.m_iItemCount = record.m_aItems.Count();
			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				LF_StorageItemRecord item = record.m_aItems[index];
				if (item && item.m_bStolen)
					row.m_aStolen.Insert(index);
			}

			if (!row.m_aStolen.IsEmpty())
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. A row whose snapshot is gone or whose
	//! item count differs is skipped with a warning (those items come back unflagged).
	//! \return Number of snapshots that took their stolen flags.
	static int ApplyItemStolen(array<ref LF_StorageItemStolenRecord> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_StorageItemStolenRecord row : rows)
		{
			if (!row || !row.m_aStolen)
				continue;

			LF_StorageSnapshotRecord record = Get(row.m_sOwnerKey, row.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != row.m_iItemCount)
			{
				LF_Debug.Warn(FEATURE, string.Format("stolen flags for %1/%2 skipped: no matching snapshot", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			foreach (int index : row.m_aStolen)
			{
				if (index >= 0 && index < record.m_aItems.Count() && record.m_aItems[index])
					record.m_aItems[index].m_bStolen = true;
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! The itemkeys payload (#2410): one record per stored snapshot that holds a bound house key.
	static array<ref LF_StorageItemKeyRecord> ExportItemKeys()
	{
		array<ref LF_StorageItemKeyRecord> rows = new array<ref LF_StorageItemKeyRecord>();
		if (!s_mSnapshots)
			return rows;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageItemKeyRecord row = new LF_StorageItemKeyRecord();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			bool any;
			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				string houseKey;
				if (item)
					houseKey = item.m_sHouseKey;
				else
					houseKey = "";

				if (!houseKey.IsEmpty())
					any = true;

				row.m_aHouseKeys.Insert(houseKey);
			}

			if (any)
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. A row whose snapshot is gone or whose item
	//! count differs is skipped with a warning (those keys come back unbound).
	//! \return Number of snapshots that took their house keys.
	static int ApplyItemKeys(array<ref LF_StorageItemKeyRecord> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_StorageItemKeyRecord row : rows)
		{
			if (!row || !row.m_aHouseKeys)
				continue;

			LF_StorageSnapshotRecord record = Get(row.m_sOwnerKey, row.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != row.m_aHouseKeys.Count())
			{
				LF_Debug.Warn(FEATURE, string.Format("house keys for %1/%2 skipped: no matching snapshot", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				if (record.m_aItems[index])
					record.m_aItems[index].m_sHouseKey = row.m_aHouseKeys[index];
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! The itemserials payload: one record per stored snapshot that holds a stamped item.
	static array<ref LF_StorageItemSerialRecord> ExportItemSerials()
	{
		array<ref LF_StorageItemSerialRecord> rows = new array<ref LF_StorageItemSerialRecord>();
		if (!s_mSnapshots)
			return rows;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageItemSerialRecord row = new LF_StorageItemSerialRecord();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			bool any;
			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				string serial;
				if (item)
					serial = item.m_sSerial;
				else
					serial = "";

				if (!serial.IsEmpty())
					any = true;

				row.m_aSerials.Insert(serial);
			}

			if (any)
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. A row whose snapshot is gone or whose
	//! item count differs is skipped with a warning (those items come back unstamped).
	//! \return Number of snapshots that took their serials.
	static int ApplyItemSerials(array<ref LF_StorageItemSerialRecord> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_StorageItemSerialRecord row : rows)
		{
			if (!row || !row.m_aSerials)
				continue;

			LF_StorageSnapshotRecord record = Get(row.m_sOwnerKey, row.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != row.m_aSerials.Count())
			{
				LF_Debug.Warn(FEATURE, string.Format("item serials for %1/%2 skipped: no matching snapshot", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				if (record.m_aItems[index])
					record.m_aItems[index].m_sSerial = row.m_aSerials[index];
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! The itemstate payload: one record per stored snapshot that holds a magazine.
	static array<ref LF_StorageItemStateRecord> ExportItemState()
	{
		array<ref LF_StorageItemStateRecord> states = new array<ref LF_StorageItemStateRecord>();
		if (!s_mSnapshots)
			return states;

		foreach (string key, LF_StorageSnapshotRecord record : s_mSnapshots)
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageItemStateRecord state = new LF_StorageItemStateRecord();
			state.m_sOwnerKey = record.m_sOwnerKey;
			state.m_sSlot = record.m_sSlot;
			bool any;
			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				int ammo = -1;
				if (item)
					ammo = item.m_iAmmo;

				if (ammo >= 0)
					any = true;

				state.m_aAmmo.Insert(ammo);
			}

			if (any)
				states.Insert(state);
		}

		return states;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. A state whose snapshot is gone, or
	//! whose item count differs, is skipped with a warning (the magazines keep prefab ammo).
	//! \return Number of snapshots that took their state.
	static int ApplyItemState(array<ref LF_StorageItemStateRecord> states)
	{
		if (!states)
			return 0;

		int matched;
		foreach (LF_StorageItemStateRecord state : states)
		{
			if (!state || !state.m_aAmmo)
				continue;

			LF_StorageSnapshotRecord record = Get(state.m_sOwnerKey, state.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != state.m_aAmmo.Count())
			{
				LF_Debug.Warn(FEATURE, string.Format("item state for %1/%2 skipped: no matching snapshot", state.m_sOwnerKey, state.m_sSlot));
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				if (record.m_aItems[index])
					record.m_aItems[index].m_iAmmo = state.m_aAmmo[index];
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! A restored stack no storage could take: its units go onto a carried stack of the same prefab (uncapped).
	//! \return That stack, or null when there is none (the caller then deletes the item as before).
	protected static LF_QuantityComponent JoinCarriedStack(InventoryStorageManagerComponent manager, LF_StorageItemRecord item)
	{
		if (item.m_iQuantity < 1)
			return null;

		array<IEntity> carried = LF_InventoryUtils.FindItemsByPrefab(manager, item.m_sPrefab);
		foreach (IEntity other : carried)
		{
			LF_QuantityComponent stack = LF_Component<LF_QuantityComponent>.Find(other);
			if (!stack || stack.GetRemainingCapacity() < item.m_iQuantity)
				continue;

			stack.AddQuantity(item.m_iQuantity);
			LF_Debug.Warn(FEATURE, string.Format("restore: no storage took %1 x%2 under its weight cap; joined a carried stack", item.m_sPrefab, item.m_iQuantity));
			return stack;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity SpawnInto(InventoryStorageManagerComponent manager, IEntity owner, array<BaseInventoryStorageComponent> storages, LF_StorageItemRecord item)
	{
		Resource resource = Resource.Load(item.m_sPrefab);
		if (item.m_sPrefab.IsEmpty() || !resource || !resource.IsValid())
		{
			// Held, not dropped (#965): the record stays in the snapshot (Set carries it over) and the
			// item comes back once its content or an alias for it does. Logged once per id.
			LF_SaveIds.NoteMissing(LF_SaveIds.KIND_PREFAB, item.m_sPrefab, " (restore skipped it and anything inside it)");
			return null;
		}

		EntitySpawnParams spawnParams();
		spawnParams.Transform[3] = owner.GetOrigin();
		IEntity entity = GetGame().SpawnEntityPrefabEx(item.m_sPrefab, false, null, spawnParams);
		if (!entity)
		{
			LF_Debug.Error(FEATURE, string.Format("restore skipped '%1': spawn returned nothing", item.m_sPrefab));
			return null;
		}

		SetAmmo(entity, item);
		SetSerial(entity, item);
		SetStolen(entity, item);
		SetHouseKey(entity, item);
		SetToolCondition(entity, item);
		SetBoatCrate(entity, item);
		LF_ReserveCashBox.RestoreRun(entity, item.m_iReserveRun);

		// A restored stack keeps its own slot instead of merging into a neighbour. It goes in as one unit and takes its
		// saved quantity after the insert: a stack weighs what it holds (#5401), and a save from before that must
		// come back whole, never refused by a weight cap and deleted.
		LF_QuantityComponent stack = LF_QuantityComponent.Cast(entity.FindComponent(LF_QuantityComponent));
		bool isStack = stack != null;
		if (isStack)
		{
			LF_QuantityComponent.SetTransferIntent(entity, true);
			// A record with no quantity keeps the spawn's own (SetQuantity below ignores it), as before.
			if (item.m_iQuantity >= 1)
				stack.SetQuantity(1);
		}

		// The server's own insert: a restricted storage (hideout stash) takes this carrier-less item (#2584).
		EntityID scope = LF_ServerInsertScope.Begin(entity);
		bool inserted;
		if (item.m_iStorage >= 0 && item.m_iStorage < storages.Count())
		{
			BaseInventoryStorageComponent storage = storages[item.m_iStorage];
			inserted = manager.TryInsertItemInStorage(entity, storage, item.m_iSlot);
			if (!inserted)
				inserted = manager.TryInsertItemInStorage(entity, storage, -1);
		}

		if (!inserted)
			inserted = manager.TryInsertItem(entity);

		LF_ServerInsertScope.End(scope);

		if (!inserted)
		{
			if (isStack)
			{
				LF_QuantityComponent.RemoveTransferIntent(entity);

				// Every storage is at its weight cap (a save from before stacks weighed their quantity, #5401): join
				// a carried stack of the same item rather than lose the units. The cap only refuses what comes next.
				LF_QuantityComponent joined = JoinCarriedStack(manager, item);
				if (joined)
				{
					SCR_EntityHelper.DeleteEntityAndChildren(entity);
					return joined.GetOwner();
				}
			}

			LF_Debug.Warn(FEATURE, string.Format("restore could not insert '%1' into %2 - deleting", item.m_sPrefab, LF_Utils.GetPrefabName(owner)));
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			return null;
		}

		SetQuantity(entity, item);
		return entity;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_StorageSnapshot's statics (LF_StaticReset finds it by reflection).
class LF_StorageSnapshot_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_StorageSnapshot";
	}

	override void Apply()
	{
		LF_StorageSnapshot.ResetStatics();
	}
}
