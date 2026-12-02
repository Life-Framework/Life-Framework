//------------------------------------------------------------------------------------------------
//! The prison outfit (#5331). The core ships it empty (no swap); a pack overlay of this class,
//! listed in the mission header's m_aLF_ConfigOverlays, names the outfit its server dresses.
[BaseContainerProps(configRoot: true)]
class LF_PrisonPropertyConfig
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Outfit a booked prisoner wears; empty = prisoners keep their own clothes", "et")]
	ResourceName m_sOutfitPrefab;

	[Attribute("", UIWidgets.Object, "Child prefabs of the outfit, each printed with its own booking number (#5662); a booking wears the one its character id picks. Empty = every prisoner wears the outfit itself")]
	ref array<ResourceName> m_aOutfitVariants;
}

//------------------------------------------------------------------------------------------------
//! Prison clothes and the property bag (#5331). At booking every worn piece of clothing comes off
//! and the prisoner wears the pack's outfit. What was in the clothes' pockets moves into the outfit
//! (or the prisoner's other storage) as the same entities; the clothes, and whatever did not fit,
//! go into the property bag. At a normal release (served, bail, zero-length) the bag comes back and
//! the outfit goes, its pocket contents moved over the same way; an escapee keeps the outfit and
//! gets the bag back at the next spawn.
//!
//! The bag is one record of the carried-inventory store (LF_StorageSnapshot, slot "prison_property",
//! owner key = the prisoner's active character id), so it is saved with every other snapshot, with
//! ammo, serials, stolen flags, house keys and tool condition, and a load replaces the store (a
//! double load adds nothing). A piece whose prefab no longer loads stays in the bag (#965).
class LF_PrisonProperty
{
	static const string FEATURE = "PrisonProperty";
	static const string SLOT = "prison_property";
	static const string OVERLAY_NAME = "prisonproperty";

	protected static ResourceName s_sOutfit;
	//! The numbered variants of the outfit (#5662); built on the first load, empty when the pack names none.
	protected static ref array<ResourceName> s_aVariants;
	protected static bool s_bLoaded;
	protected static bool s_bTestOverride;
	protected static bool s_bStandIns;
	//! Bookings that went ahead without the swap (logged LF_Debug.Error); tests read it.
	protected static int s_iUnswapped;

	//------------------------------------------------------------------------------------------------
	static int GetUnswappedCount()
	{
		return s_iUnswapped;
	}

	//------------------------------------------------------------------------------------------------
	//! The outfit the pack names, empty when no pack overlay sets one.
	static ResourceName GetOutfit()
	{
		Load();
		return s_sOutfit;
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the pack overlays once: the outfit and its numbered variants (a later overlay wins).
	protected static void Load()
	{
		if (s_bTestOverride || s_bLoaded)
			return;

		s_bLoaded = true;
		s_aVariants = new array<ResourceName>();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_PrisonPropertyConfig, OVERLAY_NAME, resources, names);
		foreach (int i, Resource resource : resources)
		{
			BaseContainer root = resource.GetResource().ToBaseContainer();
			ResourceName outfit;
			if (root && root.IsVariableSetDirectly("m_sOutfitPrefab") && root.Get("m_sOutfitPrefab", outfit))
			{
				s_sOutfit = outfit;
				LF_Debug.Info(FEATURE, string.Format("pack overlay %1 sets the prison outfit %2", names[i], outfit));
			}

			if (!root)
				continue;

			LF_PrisonPropertyConfig config = LF_PrisonPropertyConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(root));
			if (!config || !config.m_aOutfitVariants || config.m_aOutfitVariants.IsEmpty())
				continue;

			s_aVariants.Clear();
			foreach (ResourceName variant : config.m_aOutfitVariants)
			{
				if (!variant.IsEmpty())
					s_aVariants.Insert(variant);
			}

			LF_Debug.Info(FEATURE, string.Format("pack overlay %1 sets %2 numbered outfit variants", names[i], s_aVariants.Count()));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The numbered variants of the outfit, copied into `into` (none when the pack names none).
	static void GetOutfitVariants(notnull array<ResourceName> into)
	{
		Load();
		into.Clear();
		if (!s_aVariants)
			return;

		into.Copy(s_aVariants);
	}

	//------------------------------------------------------------------------------------------------
	//! The outfit a booking dresses this character key in: the numbered variant the key picks (the same
	//! one every time), the plain outfit when the pack names no variants, empty when it names no outfit.
	static ResourceName ChooseOutfit(string key)
	{
		ResourceName outfit = GetOutfit();
		if (outfit.IsEmpty() || !s_aVariants)
			return outfit;

		int index = LF_PrisonNumber.PickIndex(key, s_aVariants.Count());
		if (index < 0)
			return outfit;

		return s_aVariants[index];
	}

	//------------------------------------------------------------------------------------------------
	//! Tests name the outfit (or none) without the pack, and let the jail hand a bag back to a stand-in
	//! body no player controls. ClearOutfitOverride goes back to the pack. The pack's variants are
	//! dropped with it; SetOutfitVariantsForTests names them again.
	static void SetOutfitForTests(ResourceName outfit)
	{
		s_bTestOverride = true;
		s_bStandIns = true;
		s_sOutfit = outfit;
		s_aVariants = new array<ResourceName>();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: the numbered variants of the outfit SetOutfitForTests named.
	static void SetOutfitVariantsForTests(notnull array<ResourceName> variants)
	{
		s_aVariants = new array<ResourceName>();
		s_aVariants.Copy(variants);
	}

	//------------------------------------------------------------------------------------------------
	static void ClearOutfitOverride()
	{
		s_bTestOverride = false;
		s_bStandIns = false;
		s_bLoaded = false;
		s_sOutfit = ResourceName.Empty;
		s_aVariants = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the jail may hand the bag back to a body no connected player controls (tests only). A
	//! logout or dead body never gets it: the bag waits for the player's next spawn.
	static bool TakesStandIns()
	{
		return s_bStandIns;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		ClearOutfitOverride();
		s_iUnswapped = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The bag belongs to the character, not the account: the active character's id, else the uid
	//! (a stand-in with no character).
	static string BagKey(string playerUid)
	{
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (accounts && !playerUid.IsEmpty())
		{
			LF_PlayerAccount account = accounts.GetAccount(playerUid);
			if (account && account.GetActiveCharacter() && !account.GetActiveCharacter().GetId().IsEmpty())
				return account.GetActiveCharacter().GetId();
		}

		return playerUid;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether a property bag is held for this player's active character.
	static bool HasBag(string playerUid)
	{
		return GetBag(playerUid) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The held bag, or null.
	static LF_StorageSnapshotRecord GetBag(string playerUid)
	{
		return LF_StorageSnapshot.Get(BagKey(playerUid), SLOT);
	}

	//------------------------------------------------------------------------------------------------
	//! Drops a held bag (tests clean up with it).
	static bool ClearBag(string playerUid)
	{
		return LF_StorageSnapshot.Clear(BagKey(playerUid), SLOT);
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether the entity is a piece of clothing (worn in a loadout slot).
	static bool IsCloth(IEntity item)
	{
		return item && item.FindComponent(BaseLoadoutClothComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether the entity is the prison outfit.
	static bool IsOutfit(IEntity item)
	{
		ResourceName outfit = GetOutfit();
		if (!item || outfit.IsEmpty())
			return false;

		string prefab = LF_Utils.GetPrefabName(item);
		if (LF_Utils.SamePrefab(prefab, outfit))
			return true;

		// A numbered variant of the outfit is the outfit too (#5662).
		if (!s_aVariants)
			return false;

		foreach (ResourceName variant : s_aVariants)
		{
			if (LF_Utils.SamePrefab(prefab, variant))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The prison outfit the body wears, or null.
	static IEntity FindWornOutfit(IEntity body)
	{
		array<IEntity> worn = {};
		array<int> storageOf = {};
		array<int> slotOf = {};
		CollectWorn(body, worn, storageOf, slotOf);
		foreach (IEntity piece : worn)
		{
			if (IsOutfit(piece))
				return piece;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: books the body's clothes into the bag and dresses the outfit. With a bag already held
	//! (a respawn in custody) the body only gets the outfit, nothing is bagged twice. A missing
	//! outfit logs an error and books without the swap. \return Whether the outfit went on.
	static bool Book(string playerUid, IEntity body)
	{
		if (playerUid.IsEmpty() || !body)
			return false;

		string key = BagKey(playerUid);
		bool held = LF_StorageSnapshot.Has(key, SLOT);
		IEntity wornOutfit = FindWornOutfit(body);
		if (held && wornOutfit)
		{
			// A coverall that came back with the saved clothes (relog, restart, respawn) has lost its number: restamp it.
			if (LF_PrisonNumber.WornBy(body) <= 0)
				LF_PrisonNumber.Stamp(wornOutfit, key);

			LF_Debug.Info(FEATURE, string.Format("%1 already has a property bag and wears the outfit: no second booking", key));
			return false;
		}

		// The plain outfit, or the numbered variant this prisoner's id picks (#5662).
		ResourceName outfit = ChooseOutfit(key);
		if (outfit.IsEmpty())
		{
			// The core default: no pack names an outfit, prisoners keep their clothes.
			LF_Debug.Info(FEATURE, string.Format("booked %1 in their own clothes: no prison outfit is configured", key));
			return false;
		}

		Resource outfitResource = Resource.Load(outfit);
		if (!outfitResource || !outfitResource.IsValid())
		{
			s_iUnswapped++;
			LF_Debug.Error(FEATURE, string.Format("booked %1 without prison clothes: the outfit prefab '%2' does not load", key, outfit));
			return false;
		}

		InventoryStorageManagerComponent manager = LF_Component<InventoryStorageManagerComponent>.Find(body);
		if (!manager)
		{
			s_iUnswapped++;
			LF_Debug.Error(FEATURE, string.Format("booked %1 without prison clothes: %2 has no inventory manager", key, LF_Utils.GetPrefabName(body)));
			return false;
		}

		array<IEntity> worn = {};
		array<int> storageOf = {};
		array<int> slotOf = {};
		CollectWorn(body, worn, storageOf, slotOf);

		// Off the body with their contents, so the outfit takes the slot and the pockets can be emptied into it.
		array<IEntity> removed = {};
		array<BaseInventoryStorageComponent> removedFrom = {};
		array<int> removedSlot = {};
		foreach (IEntity piece : worn)
		{
			if (!TakeOff(manager, piece, removed, removedFrom, removedSlot))
			{
				s_iUnswapped++;
				LF_Debug.Error(FEATURE, string.Format("booked %1 without prison clothes: %2 would not come off", key, LF_Utils.GetPrefabName(piece)));
				PutBack(manager, removed, removedFrom, removedSlot);
				return false;
			}
		}

		int loadoutStorage = -1;
		if (storageOf.Count() > 0)
			loadoutStorage = storageOf[0];

		if (!Dress(manager, body, outfit, loadoutStorage))
		{
			s_iUnswapped++;
			PutBack(manager, removed, removedFrom, removedSlot);
			return false;
		}

		// The coverall carries this prisoner's own booking number (#5662).
		LF_PrisonNumber.Stamp(FindWornOutfit(body), key);

		int moved;
		int dropped;
		int left;
		LF_StorageSnapshotRecord bag;
		if (!held)
			bag = LF_StorageSnapshotRecord.Create(key, SLOT);

		for (int i = 0; i < removed.Count(); i++)
		{
			IEntity shell = removed[i];
			left += MoveContents(manager, body, shell, false, moved, dropped);
			// With a bag already held these clothes are not bagged (its slots are taken), and they are never deleted:
			// an escapee re-arrested in what they changed into, or a rejoin in custody, wears their own property. They
			// lie at the feet with what did not fit in them, as Restore leaves a piece worn on the run.
			if (held)
			{
				shell.SetOrigin(body.GetOrigin());
				continue;
			}

			AppendPiece(bag, key, shell, storageOf[i], slotOf[i]);
			SCR_EntityHelper.DeleteEntityAndChildren(shell);
		}

		// An empty bag is still a bag: release takes the outfit off again.
		if (bag)
			LF_StorageSnapshot.Set(bag);

		int bagged;
		if (bag)
			bagged = bag.m_aItems.Count();

		LF_Debug.Info(FEATURE, string.Format("booked %1: %2 worn piece(s) off, %3 pocket item(s) moved into the outfit, %4 held in the bag with the clothes, %5 record(s) in the bag (respawn in custody=%6)", key, removed.Count(), moved, left, bagged, held));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the transfer van reached the Correctional Center gate (#5660, DT-8). The property clerk
	//! keeps the bag: a prisoner booked at the station cell already wears the outfit and the bag stays
	//! as it is; one who reached the gate in their own clothes (booked while logged out, or a swap that
	//! failed at the cell) is booked here. The bag is held against the character id (BagKey), so a
	//! restart, a relog or a character switch keeps it, and release hands it back (Restore).
	//! \return Whether the prisoner now wears the outfit with a bag held.
	static bool ArriveAtGate(string playerUid, IEntity body)
	{
		if (playerUid.IsEmpty() || !body)
		{
			LF_Debug.Warn(FEATURE, string.Format("gate arrival of %1 skipped: no body in the world, the bag waits for the next spawn", playerUid));
			return false;
		}

		string key = BagKey(playerUid);
		// A body that died in the van is not stripped: its carried gear follows the death rule.
		if (!LF_StorageSnapshot.IsAlive(body))
		{
			LF_Debug.Warn(FEATURE, string.Format("gate arrival of %1 skipped: the body is dead", key));
			return false;
		}

		// A bag booked at the station stays as it is. Re-dressing someone who changed out of the
		// outfit is the station's or the next spawn's job: here, in a vehicle seat, the clothes taken
		// off would drop inside the hull.
		if (LF_StorageSnapshot.Has(key, SLOT))
		{
			IEntity worn = FindWornOutfit(body);
			LF_Debug.Info(FEATURE, string.Format("%1 at the gate: the property clerk keeps the bag booked at the station (outfit worn=%2)", key, worn != null));
			// A coverall booked before the numbers existed gets its number at the gate.
			if (worn && LF_PrisonNumber.WornBy(body) <= 0)
				LF_PrisonNumber.Stamp(worn, key);

			return worn != null;
		}

		if (!Book(playerUid, body))
			return false;

		LF_Debug.Info(FEATURE, string.Format("%1 changed into the outfit at the gate: the property clerk keeps the bag", key));
		return LF_StorageSnapshot.Has(key, SLOT);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the bag goes back on the body and the outfit comes off; what is in the outfit's pockets
	//! moves to the body as the same entities (it lands at the feet when nothing has room). No bag,
	//! no body or a dead body: nothing happens and the bag stays. \return Whether a bag was handed back.
	static bool Restore(string playerUid, IEntity body)
	{
		string key = BagKey(playerUid);
		LF_StorageSnapshotRecord bag = LF_StorageSnapshot.Get(key, SLOT);
		if (!bag || !body)
			return false;

		if (!LF_StorageSnapshot.IsAlive(body))
		{
			LF_Debug.Info(FEATURE, string.Format("property bag of %1 kept: the body is dead, it comes back at the next spawn", key));
			return false;
		}

		InventoryStorageManagerComponent manager = LF_Component<InventoryStorageManagerComponent>.Find(body);
		if (!manager)
		{
			LF_Debug.Error(FEATURE, string.Format("property bag of %1 kept: %2 has no inventory manager", key, LF_Utils.GetPrefabName(body)));
			return false;
		}

		// Off the body: the outfit, and any piece worn where a bagged piece goes back.
		array<IEntity> worn = {};
		array<int> storageOf = {};
		array<int> slotOf = {};
		CollectWorn(body, worn, storageOf, slotOf);
		array<IEntity> displaced = {};
		array<BaseInventoryStorageComponent> displacedFrom = {};
		array<int> displacedSlot = {};
		for (int w = 0; w < worn.Count(); w++)
		{
			if (!IsOutfit(worn[w]) && !BagTakesSlot(bag, storageOf[w], slotOf[w]))
				continue;

			if (!TakeOff(manager, worn[w], displaced, displacedFrom, displacedSlot))
			{
				LF_Debug.Error(FEATURE, string.Format("property bag of %1 kept: %2 would not come off", key, LF_Utils.GetPrefabName(worn[w])));
				PutBack(manager, displaced, displacedFrom, displacedSlot);
				return false;
			}
		}

		// The bag joins what the body carries now; Apply leaves each item there in place and spawns the bag's pieces.
		LF_StorageSnapshotRecord merged = LF_StorageSnapshot.Capture(key, SLOT, body);
		if (!merged)
		{
			PutBack(manager, displaced, displacedFrom, displacedSlot);
			return false;
		}

		int offset = merged.m_aItems.Count();
		foreach (LF_StorageItemRecord item : bag.m_aItems)
		{
			LF_StorageItemRecord copy = CopyRecord(item);
			if (item.m_iParent >= 0)
				copy.m_iParent = item.m_iParent + offset;

			merged.m_aItems.Insert(copy);
		}

		int spawned = LF_StorageSnapshot.Apply(body, merged);

		int moved;
		int dropped;
		int left;
		foreach (IEntity shell : displaced)
		{
			// The player's own clothes (bought or looted on the run) are never deleted: they lie at the feet.
			if (!IsOutfit(shell))
			{
				shell.SetOrigin(body.GetOrigin());
				continue;
			}

			left += MoveContents(manager, body, shell, true, moved, dropped);
			if (StillHolds(shell))
			{
				shell.SetOrigin(body.GetOrigin());
				LF_Debug.Warn(FEATURE, string.Format("the prison outfit of %1 still holds items: left at the feet, not deleted", key));
			}
			else
			{
				SCR_EntityHelper.DeleteEntityAndChildren(shell);
			}
		}

		int kept = KeepMissing(key, bag);
		LF_Debug.Info(FEATURE, string.Format("property bag of %1 handed back: %2 item(s) spawned, %3 piece(s) taken off, %4 pocket item(s) moved, %5 at the feet, %6 record(s) held for missing content", key, spawned, displaced.Count(), moved, dropped, kept));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Missing content is held, never dropped (#965): a bag record whose prefab does not load (and
	//! what sits in it) stays in the bag; the rest is done. \return Records still held.
	protected static int KeepMissing(string key, LF_StorageSnapshotRecord bag)
	{
		LF_StorageSnapshotRecord rest = LF_StorageSnapshotRecord.Create(key, SLOT);
		array<int> newIndex = {};
		newIndex.Resize(bag.m_aItems.Count());
		for (int i = 0; i < bag.m_aItems.Count(); i++)
		{
			newIndex[i] = -1;
			LF_StorageItemRecord item = bag.m_aItems[i];
			int parent = -1;
			if (item.m_iParent >= 0 && item.m_iParent < i)
				parent = newIndex[item.m_iParent];

			bool missing = parent != -1;
			if (!missing)
			{
				Resource resource;
				if (!item.m_sPrefab.IsEmpty())
					resource = Resource.Load(item.m_sPrefab);

				missing = !resource || !resource.IsValid();
			}

			if (!missing)
				continue;

			LF_StorageItemRecord copy = CopyRecord(item);
			copy.m_iParent = parent;
			rest.m_aItems.Insert(copy);
			newIndex[i] = rest.m_aItems.Count() - 1;
		}

		LF_StorageSnapshot.Clear(key, SLOT);
		if (rest.m_aItems.IsEmpty())
			return 0;

		LF_StorageSnapshot.Set(rest);
		return rest.m_aItems.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_StorageItemRecord CopyRecord(LF_StorageItemRecord item)
	{
		LF_StorageItemRecord copy = LF_StorageItemRecord.Create(item.m_sPrefab, item.m_iQuantity, -1, item.m_iStorage, item.m_iSlot);
		copy.m_iAmmo = item.m_iAmmo;
		copy.m_sSerial = item.m_sSerial;
		copy.m_bStolen = item.m_bStolen;
		copy.m_sHouseKey = item.m_sHouseKey;
		copy.m_fToolCondition = item.m_fToolCondition;
		copy.m_bBoatCrate = item.m_bBoatCrate;
		copy.m_iReserveRun = item.m_iReserveRun;
		return copy;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds a taken-off piece (and what is still in it) to the bag as a root at its old slot.
	protected static void AppendPiece(LF_StorageSnapshotRecord bag, string key, IEntity piece, int storage, int slot)
	{
		LF_StorageItemRecord root = LF_StorageItemRecord.Create(LF_Utils.GetPrefabName(piece), 1, -1, storage, slot);
		root.m_bStolen = LF_StolenGoods.IsStolen(piece);
		bag.m_aItems.Insert(root);
		int rootIndex = bag.m_aItems.Count() - 1;

		LF_StorageSnapshotRecord inside = LF_StorageSnapshot.Capture(key, SLOT, piece);
		if (!inside)
			return;

		foreach (LF_StorageItemRecord item : inside.m_aItems)
		{
			if (item.m_iParent == -1)
				item.m_iParent = rootIndex;
			else
				item.m_iParent = item.m_iParent + rootIndex + 1;

			bag.m_aItems.Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Takes a worn piece off the body (it keeps its contents). \return false when it would not come off.
	protected static bool TakeOff(InventoryStorageManagerComponent manager, IEntity piece, array<IEntity> removed, array<BaseInventoryStorageComponent> removedFrom, array<int> removedSlot)
	{
		InventoryItemComponent itemComponent = LF_Component<InventoryItemComponent>.Find(piece);
		if (!itemComponent || !itemComponent.GetParentSlot())
			return false;

		BaseInventoryStorageComponent from = itemComponent.GetParentSlot().GetStorage();
		int slotId = itemComponent.GetParentSlot().GetID();
		if (!from || !manager.TryRemoveItemFromStorage(piece, from))
			return false;

		removed.Insert(piece);
		removedFrom.Insert(from);
		removedSlot.Insert(slotId);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The worn clothes of a body, each once, with the storage index (FindComponents order, as the
	//! snapshot counts) and slot it sits in.
	protected static void CollectWorn(IEntity body, notnull array<IEntity> worn, notnull array<int> storageOf, notnull array<int> slotOf)
	{
		if (!body)
			return;

		array<Managed> components = {};
		body.FindComponents(BaseInventoryStorageComponent, components);
		array<IEntity> seen = {};
		for (int storageIndex = 0; storageIndex < components.Count(); storageIndex++)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(components[storageIndex]);
			if (!storage)
				continue;

			int slots = storage.GetSlotsCount();
			for (int slot = 0; slot < slots; slot++)
			{
				IEntity item = storage.Get(slot);
				if (!item || seen.Find(item) != -1)
					continue;

				seen.Insert(item);
				if (!IsCloth(item))
					continue;

				worn.Insert(item);
				storageOf.Insert(storageIndex);
				slotOf.Insert(slot);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool BagTakesSlot(LF_StorageSnapshotRecord bag, int storage, int slot)
	{
		foreach (LF_StorageItemRecord item : bag.m_aItems)
		{
			if (item && item.m_iParent == -1 && item.m_iStorage == storage && item.m_iSlot == slot)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Dress(InventoryStorageManagerComponent manager, IEntity body, ResourceName outfit, int loadoutStorage)
	{
		IEntity dress = LF_Utils.SpawnEntityPrefab(outfit, body.GetOrigin());
		if (!dress)
		{
			LF_Debug.Error(FEATURE, string.Format("the prison outfit '%1' did not spawn", outfit));
			return false;
		}

		EntityID scope = LF_ServerInsertScope.Begin(dress);
		bool inserted;
		if (loadoutStorage >= 0)
		{
			array<Managed> components = {};
			body.FindComponents(BaseInventoryStorageComponent, components);
			if (loadoutStorage < components.Count())
				inserted = manager.TryInsertItemInStorage(dress, BaseInventoryStorageComponent.Cast(components[loadoutStorage]), -1);
		}

		if (!inserted)
			inserted = manager.TryInsertItem(dress, EStoragePurpose.PURPOSE_LOADOUT_PROXY);

		LF_ServerInsertScope.End(scope);
		if (inserted)
			return true;

		LF_Debug.Error(FEATURE, string.Format("the prison outfit '%1' would not go on %2", outfit, LF_Utils.GetPrefabName(body)));
		SCR_EntityHelper.DeleteEntityAndChildren(dress);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A swap that cannot finish puts what it took off back on.
	protected static void PutBack(InventoryStorageManagerComponent manager, array<IEntity> pieces, array<BaseInventoryStorageComponent> from, array<int> slots)
	{
		for (int i = 0; i < pieces.Count(); i++)
		{
			if (!manager.TryInsertItemInStorage(pieces[i], from[i], slots[i]) && !manager.TryInsertItem(pieces[i], EStoragePurpose.PURPOSE_LOADOUT_PROXY))
				LF_Debug.Error(FEATURE, string.Format("%1 did not go back on; it lies at the feet", LF_Utils.GetPrefabName(pieces[i])));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Moves everything inside a taken-off piece into the body as the same entities. What finds no
	//! room is dropped at the feet when dropOverflow is set, else it stays in the piece.
	//! \return Items left in the piece.
	protected static int MoveContents(InventoryStorageManagerComponent manager, IEntity body, IEntity shell, bool dropOverflow, inout int moved, inout int dropped)
	{
		array<Managed> components = {};
		shell.FindComponents(BaseInventoryStorageComponent, components);
		array<IEntity> inside = {};
		array<BaseInventoryStorageComponent> insideStorage = {};
		foreach (Managed component : components)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(component);
			if (!storage)
				continue;

			int slots = storage.GetSlotsCount();
			for (int slot = 0; slot < slots; slot++)
			{
				IEntity item = storage.Get(slot);
				if (!item || inside.Find(item) != -1)
					continue;

				inside.Insert(item);
				insideStorage.Insert(storage);
			}
		}

		int left;
		for (int i = 0; i < inside.Count(); i++)
		{
			IEntity item = inside[i];
			BaseInventoryStorageComponent target = manager.FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT);
			if (!target)
				target = manager.FindStorageForItem(item, EStoragePurpose.PURPOSE_ANY);

			if (target && manager.TryMoveItemToStorage(item, target))
			{
				moved++;
				continue;
			}

			if (dropOverflow && manager.TryRemoveItemFromStorage(item, insideStorage[i]))
			{
				item.SetOrigin(body.GetOrigin());
				dropped++;
				LF_Debug.Warn(FEATURE, string.Format("%1 found no room and lies at the feet", LF_Utils.GetPrefabName(item)));
				continue;
			}

			left++;
		}

		return left;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool StillHolds(IEntity shell)
	{
		array<Managed> components = {};
		shell.FindComponents(BaseInventoryStorageComponent, components);
		foreach (Managed component : components)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(component);
			if (!storage)
				continue;

			int slots = storage.GetSlotsCount();
			for (int slot = 0; slot < slots; slot++)
			{
				if (storage.Get(slot))
					return true;
			}
		}

		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonProperty's statics (LF_StaticReset finds it by reflection).
class LF_PrisonProperty_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonProperty";
	}

	override void Apply()
	{
		LF_PrisonProperty.ResetStatics();
	}
}
