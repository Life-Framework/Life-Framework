// LF_HaulSack.c: the start and the end of the haul ladder (#5397). A chain sack (LF_OreSack, LF_CoalSack) holds a
// fixed count of one loose piece (LF_ShoulderCarryComponent m_ContentPrefab x m_iContentAmount: 10 iron ore, 10 coal,
// the capacity ladder's sack unit, tools/economy/mining-assumptions.json sackUnits). A miner with that many pieces
// fills a sack at the rock (LF_SackFillAction) and it goes on the shoulder; "Take a sack from the trunk"
// (LF_VehicleUnloadAction) puts a loaded sack back on the shoulder; the buyer (LF_TraderSale) and the processor
// (LF_ProcessAction, feed from the truck) count a sack as its pieces and open it when they take it. So a sack is worth
// exactly its pieces at whatever price owner prices the piece, and nothing new is priced. The server decides every
// fill, take and open; each logs `[LFDebug:HaulSack]` and a refusal is said in words.

enum LF_EHaulSackRefusal
{
	NONE,
	NOT_SERVER,
	NO_USER,
	NOT_A_SACK,	//!< The sack prefab names no content
	CARRYING,	//!< Something already rides the shoulder
	SHORT,		//!< Fewer pieces than a sack holds
	NO_VEHICLE,
	TOO_FAR,
	LOCKED,
	TRUNK_EMPTY,
	FAILED		//!< The inventory did not take or give the item; nothing changed
}

//------------------------------------------------------------------------------------------------
class LF_HaulSack
{
	static const string FEATURE = "HaulSack";

	protected static int s_iFills;
	protected static int s_iOpens;
	protected static int s_iTakes;

	//------------------------------------------------------------------------------------------------
	//! \return The piece \p item holds when it is a chain sack, else empty.
	static ResourceName ContentOf(IEntity item)
	{
		if (!item)
			return ResourceName.Empty;

		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(item);
		if (!profile || profile.GetContentAmount() <= 0)
			return ResourceName.Empty;

		return profile.GetContentPrefab();
	}

	//------------------------------------------------------------------------------------------------
	//! \return The pieces \p item holds when it is a chain sack, else 0.
	static int PiecesOf(IEntity item)
	{
		if (!item)
			return 0;

		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(item);
		if (!profile || profile.GetContentPrefab().IsEmpty() || profile.GetContentAmount() <= 0)
			return 0;

		return profile.GetContentAmount();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsSack(IEntity item)
	{
		return PiecesOf(item) > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The good \p item is sold and fed as: a sack's piece, else its own prefab.
	static ResourceName GoodOf(IEntity item)
	{
		if (IsSack(item))
			return ContentOf(item);

		return LF_Utils.GetPrefabName(item);
	}

	//------------------------------------------------------------------------------------------------
	//! The units of GoodOf(\p item) it stands for: a sack's pieces, a stack's quantity, else 1.
	static int UnitsOf(IEntity item)
	{
		int pieces = PiecesOf(item);
		if (pieces > 0)
			return pieces;

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(item);
		if (quantity)
			return quantity.GetQuantity();

		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! What a sack prefab holds, read from the prefab without spawning it. \return The piece, empty when none.
	static ResourceName PrefabContent(ResourceName sackPrefab, out int amount)
	{
		amount = 0;
		if (sackPrefab.IsEmpty())
			return ResourceName.Empty;

		Resource resource = Resource.Load(sackPrefab);
		if (!resource || !resource.IsValid())
			return ResourceName.Empty;

		IEntityComponentSource source = SCR_BaseContainerTools.FindComponentSource(resource, LF_ShoulderCarryComponent);
		if (!source)
			return ResourceName.Empty;

		ResourceName content;
		source.Get("m_ContentPrefab", content);
		source.Get("m_iContentAmount", amount);
		if (amount <= 0)
		{
			amount = 0;
			return ResourceName.Empty;
		}

		return content;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the fill rule the action, the server and the test share. First refusal wins.
	static LF_EHaulSackRefusal DecideFill(bool hasUser, bool hasContent, bool carrying, int held, int needed)
	{
		if (!hasUser)
			return LF_EHaulSackRefusal.NO_USER;
		if (!hasContent || needed <= 0)
			return LF_EHaulSackRefusal.NOT_A_SACK;
		if (carrying)
			return LF_EHaulSackRefusal.CARRYING;
		if (held < needed)
			return LF_EHaulSackRefusal.SHORT;

		return LF_EHaulSackRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p user can fill a \p sackPrefab now. Runs on either side; the server runs it again.
	static LF_EHaulSackRefusal CheckFill(IEntity user, ResourceName sackPrefab)
	{
		int needed;
		ResourceName content = PrefabContent(sackPrefab, needed);
		int held = 0;
		if (user && !content.IsEmpty())
			held = LF_InventoryUtils.GetAmount(user, content);

		return DecideFill(user != null, !content.IsEmpty(), LF_ShoulderCarry.Carried(user) != null, held, needed);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: takes a sack's pieces from \p user and puts a filled \p sackPrefab on their shoulder. NONE when it did.
	static LF_EHaulSackRefusal ServerFill(IEntity user, ResourceName sackPrefab)
	{
		if (!Replication.IsServer())
			return LF_EHaulSackRefusal.NOT_SERVER;

		LF_EHaulSackRefusal refusal = CheckFill(user, sackPrefab);
		if (refusal != LF_EHaulSackRefusal.NONE)
			return Refuse(user, refusal, "fill", sackPrefab);

		int needed;
		ResourceName content = PrefabContent(sackPrefab, needed);
		int removed = LF_InventoryUtils.RemoveAmount(user, content, needed);
		if (removed != needed)
		{
			if (removed > 0)
				LF_InventoryUtils.AddAmount(user, content, removed, true);
			return Refuse(user, LF_EHaulSackRefusal.FAILED, "fill: took " + removed.ToString() + " of " + needed.ToString() + " pieces", sackPrefab);
		}

		IEntity sack = LF_Utils.SpawnEntityPrefab(sackPrefab, user.GetOrigin() + "0 0.4 0");
		if (!sack || !LF_ShoulderCarry.Hoist(user, sack))
		{
			if (sack)
				SCR_EntityHelper.DeleteEntityAndChildren(sack);
			LF_InventoryUtils.AddAmount(user, content, needed, true);
			return Refuse(user, LF_EHaulSackRefusal.FAILED, "fill: the sack did not go on the shoulder", sackPrefab);
		}

		s_iFills = s_iFills + 1;
		LF_Debug.Info(FEATURE, string.Format("filled %1 with %2 x%3 (fills %4)", LF_Utils.GetPrefabName(sack), content, needed, s_iFills));
		return LF_EHaulSackRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! The sacks \p manager's owner carries or holds (its storages and the shoulder), each once.
	static array<IEntity> SacksIn(InventoryStorageManagerComponent manager)
	{
		array<IEntity> sacks = {};
		if (!manager)
			return sacks;

		array<IEntity> items = {};
		manager.GetItems(items);
		IEntity shoulder = LF_ShoulderCarry.Carried(manager.GetOwner());
		if (shoulder)
			items.Insert(shoulder);

		foreach (IEntity item : items)
		{
			if (IsSack(item) && sacks.Find(item) < 0)
				sacks.Insert(item);
		}

		return sacks;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The pieces of \p good the sacks in \p manager hold.
	static int SackUnits(InventoryStorageManagerComponent manager, ResourceName good)
	{
		if (good.IsEmpty())
			return 0;

		int units;
		foreach (IEntity sack : SacksIn(manager))
		{
			if (LF_Utils.SamePrefab(ContentOf(sack), good))
				units += PiecesOf(sack);
		}

		return units;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: opens \p sack into its pieces in \p manager (what does not fit drops beside the owner, never lost).
	//! \return True when the sack is gone and its pieces were given.
	static int Open(InventoryStorageManagerComponent manager, IEntity sack)
	{
		if (!Replication.IsServer() || !manager || !IsSack(sack))
			return -1;

		ResourceName content = ContentOf(sack);
		int pieces = PiecesOf(sack);
		ResourceName prefab = LF_Utils.GetPrefabName(sack);
		InventoryStorageManagerComponent holder = LF_InventoryUtils.GetResponsibleStorageManager(sack);
		bool deleted = false;
		if (holder)
			deleted = holder.TryDeleteItem(sack);
		if (!deleted)
			deleted = manager.TryDeleteItem(sack);
		if (!deleted)
		{
			LF_Debug.Warn(FEATURE, "open refused: the sack did not leave the inventory: " + prefab);
			return -1;
		}

		int stored = LF_InventoryUtils.AddAmount(manager, content, pieces, true);
		s_iOpens = s_iOpens + 1;
		LF_Debug.Info(FEATURE, string.Format("opened %1: %2 x%3 (%4 stored, the rest dropped)", prefab, content, pieces, stored));
		return stored;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: opens sacks of \p good in \p manager until it holds at least \p needed loose pieces (or no sack is left).
	//! A sack whose pieces did not all fit (full pockets: the rest dropped beside the owner) stops it, so a short
	//! inventory never opens every sack onto the ground (review #5397). \return The sacks opened.
	static int OpenFor(InventoryStorageManagerComponent manager, ResourceName good, int needed)
	{
		if (!Replication.IsServer() || !manager || good.IsEmpty())
			return 0;

		int opened;
		foreach (IEntity sack : SacksIn(manager))
		{
			if (LF_InventoryUtils.GetAmount(manager, good) >= needed)
				break;

			if (!LF_Utils.SamePrefab(ContentOf(sack), good))
				continue;

			int pieces = PiecesOf(sack);
			int stored = Open(manager, sack);
			if (stored < 0)
				continue;

			opened++;
			if (stored < pieces)
			{
				LF_Debug.Warn(FEATURE, string.Format("open stopped: %1 of %2 pieces fit, the rest dropped; no further sack opened", stored, pieces));
				break;
			}
		}

		return opened;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The first sack in \p vehicle's native storage, or null.
	static IEntity FirstTrunkSack(IEntity vehicle)
	{
		InventoryStorageManagerComponent storage = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!storage)
			return null;

		array<IEntity> items = {};
		storage.GetItems(items);
		foreach (IEntity item : items)
		{
			if (LF_VehicleLoad.IsChainGood(item))
				return item;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p user can take a sack out of \p vehicle's trunk now. Runs on either side.
	static LF_EHaulSackRefusal CheckTake(IEntity user, IEntity vehicle)
	{
		if (!user)
			return LF_EHaulSackRefusal.NO_USER;
		if (!vehicle || !LF_FeedFromVehicle.StorageOf(vehicle))
			return LF_EHaulSackRefusal.NO_VEHICLE;
		if (LF_ShoulderCarry.Carried(user))
			return LF_EHaulSackRefusal.CARRYING;
		if (!LF_VehicleLoad.InReach(user, vehicle))
			return LF_EHaulSackRefusal.TOO_FAR;
		if (LF_FeedFromVehicle.IsLocked(vehicle))
			return LF_EHaulSackRefusal.LOCKED;
		if (!FirstTrunkSack(vehicle))
			return LF_EHaulSackRefusal.TRUNK_EMPTY;

		return LF_EHaulSackRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: moves the first chain good in \p vehicle's trunk onto \p user's shoulder. NONE when it did.
	static LF_EHaulSackRefusal ServerTake(IEntity user, IEntity vehicle)
	{
		if (!Replication.IsServer())
			return LF_EHaulSackRefusal.NOT_SERVER;

		LF_EHaulSackRefusal refusal = CheckTake(user, vehicle);
		if (refusal != LF_EHaulSackRefusal.NONE)
			return Refuse(user, refusal, "take", LF_Utils.GetPrefabName(vehicle));

		IEntity sack = FirstTrunkSack(vehicle);
		LF_HandInventoryStorageComponent hands = LF_Component<LF_HandInventoryStorageComponent>.Find(user);
		InventoryStorageManagerComponent userManager = LF_InventoryUtils.GetResponsibleStorageManager(user);
		InventoryStorageManagerComponent vehicleManager = LF_FeedFromVehicle.StorageOf(vehicle);
		bool moved = false;
		if (hands && userManager)
			moved = userManager.TryMoveItemToStorage(sack, hands);
		if (!moved && hands && vehicleManager)
			moved = vehicleManager.TryMoveItemToStorage(sack, hands);
		if (!moved || LF_ShoulderCarry.Carried(user) != sack)
			return Refuse(user, LF_EHaulSackRefusal.FAILED, "take: the sack did not move to the shoulder", LF_Utils.GetPrefabName(vehicle));

		s_iTakes = s_iTakes + 1;
		LF_Debug.Info(FEATURE, string.Format("took %1 from %2 (%3 of %4 left)", LF_Utils.GetPrefabName(sack), LF_Utils.GetPrefabName(vehicle), LF_VehicleLoad.Used(vehicle), LF_VehicleLoad.Capacity(vehicle, true)));
		return LF_EHaulSackRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_EHaulSackRefusal Refuse(IEntity user, LF_EHaulSackRefusal refusal, string what, string subject)
	{
		LF_Debug.Warn(FEATURE, string.Format("%1 refused (%2): %3", what, typename.EnumToString(LF_EHaulSackRefusal, refusal), subject));
		string key = RefusalKey(refusal);
		if (user && !key.IsEmpty())
			LF_Utils.NotifyEntity(user, key, "#LF-HaulSack_Title", 4.0);

		return refusal;
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_EHaulSackRefusal refusal)
	{
		switch (refusal)
		{
			case LF_EHaulSackRefusal.CARRYING: return "#LF-HaulSack_Carrying";
			case LF_EHaulSackRefusal.SHORT: return "#LF-HaulSack_Short";
			case LF_EHaulSackRefusal.NO_VEHICLE: return "#LF-VehicleLoad_NoTrunk";
			case LF_EHaulSackRefusal.TOO_FAR: return "#LF-VehicleLoad_TooFar";
			case LF_EHaulSackRefusal.LOCKED: return "#LF-VehicleLoad_Locked";
			case LF_EHaulSackRefusal.TRUNK_EMPTY: return "#LF-HaulSack_TrunkEmpty";
			case LF_EHaulSackRefusal.FAILED: return "#LF-HaulSack_Failed";
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static int GetFills()
	{
		return s_iFills;
	}

	//------------------------------------------------------------------------------------------------
	static int GetOpens()
	{
		return s_iOpens;
	}

	//------------------------------------------------------------------------------------------------
	static int GetTakes()
	{
		return s_iTakes;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iFills = 0;
		s_iOpens = 0;
		s_iTakes = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HaulSack's statics (LF_StaticReset finds it by reflection).
class LF_HaulSack_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HaulSack";
	}

	override void Apply()
	{
		LF_HaulSack.ResetStatics();
	}
}
