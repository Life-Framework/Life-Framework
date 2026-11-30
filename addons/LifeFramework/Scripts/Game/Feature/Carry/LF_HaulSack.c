// LF_HaulSack.c: the start and the end of the haul ladder (#5397). A chain sack (LF_OreSack, LF_CoalSack) holds a
// fixed count of one loose piece (LF_ShoulderCarryComponent m_ContentPrefab x m_iContentAmount: 10 iron ore, 10 coal,
// the capacity ladder's sack unit, tools/economy/mining-assumptions.json sackUnits). A miner with that many pieces
// fills a sack at the rock (LF_SackFillAction) and it goes on the shoulder; "Take a sack from the trunk"
// (LF_VehicleUnloadAction) puts a loaded sack back on the shoulder; the buyer (LF_TraderSale) and the processor
// (LF_ProcessAction, feed from the truck) count a sack as its pieces and open it when they take it. So a sack is worth
// exactly its pieces at whatever price owner prices the piece, and nothing new is priced. A goods crate (kind `crate`:
// LF_IronBarCrate 10 iron bars, LF_PlankCrate 8 planks, LF_JuiceCrate 10 apple juice) is the same thing for a
// station's product: the furnace, smelter, sawmill and juicer pack one from the pieces held and those lying at the
// station's feet (LF_SackFillAction m_fGroundRadius). Opening never drops: pieces that do not fit leave the load
// closed (Unpack). The server decides every fill, take and open; each logs `[LFDebug:HaulSack]` and a refusal is
// said in words.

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
	FAILED,		//!< The inventory did not take or give the item; nothing changed
	NO_ROOM		//!< The pieces do not fit where the sack opens; it stays closed
}

//------------------------------------------------------------------------------------------------
//! Loose pieces of one good lying free (on the ground, in no storage) within a radius: what a station drops at its
//! feet (#5397 goods crates). Query object because QueryEntitiesBySphere takes a method.
class LF_HaulGroundQuery
{
	protected ResourceName m_Good;
	protected array<IEntity> m_aOut;

	//------------------------------------------------------------------------------------------------
	void Find(vector center, float radius, ResourceName good, notnull array<IEntity> found)
	{
		if (radius <= 0 || good.IsEmpty())
			return;

		m_Good = good;
		m_aOut = found;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, Add, null, EQueryEntitiesFlags.ALL);
		m_aOut = null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Add(IEntity e)
	{
		if (!e || e.GetParent() || !LF_Utils.SamePrefab(LF_Utils.GetPrefabName(e), m_Good))
			return true;

		InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(e);
		if (item && item.GetParentSlot())
			return true;

		// The server takes only what a machine dropped, never a store shelf's stock or a placed prop (review #5397).
		// A client sees every free piece; the offer may show where the server then refuses in words.
		if (Replication.IsServer() && !LF_ProcessDrop.IsDrop(e))
			return true;

		if (m_aOut.Find(e) < 0)
			m_aOut.Insert(e);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_HaulSack
{
	static const string FEATURE = "HaulSack";
	//! How far past a station's ground radius its packer may stand (the action's own reach).
	// lf-fixed: anti-cheat reach slack, not a gameplay tunable
	static const float FILL_REACH_M = 2;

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
	//! \return True when \p item is a loaded goods crate (a sack of kind `crate`), false for an ore or coal sack.
	static bool IsCrate(IEntity item)
	{
		if (!IsSack(item))
			return false;

		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(item);
		return profile && profile.GetKind() == "crate";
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
	//! \return The load kind of \p sackPrefab ("ore", "coal", "crate"), read from the prefab; empty when none.
	static string PrefabKind(ResourceName sackPrefab)
	{
		if (sackPrefab.IsEmpty())
			return string.Empty;

		Resource resource = Resource.Load(sackPrefab);
		if (!resource || !resource.IsValid())
			return string.Empty;

		IEntityComponentSource source = SCR_BaseContainerTools.FindComponentSource(resource, LF_ShoulderCarryComponent);
		if (!source)
			return string.Empty;

		string kind;
		source.Get("m_sKind", kind);
		return kind;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsCratePrefab(ResourceName sackPrefab)
	{
		return PrefabKind(sackPrefab) == "crate";
	}

	//------------------------------------------------------------------------------------------------
	//! \return The units of \p good lying free within \p radius of \p center (a station's output at its feet).
	static int GroundUnits(vector center, float radius, ResourceName good)
	{
		array<IEntity> found = {};
		LF_HaulGroundQuery query = new LF_HaulGroundQuery();
		query.Find(center, radius, good, found);
		int units;
		foreach (IEntity e : found)
		{
			units += UnitsOf(e);
		}

		return units;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: takes up to \p needed units of \p good lying free within \p radius of \p center. \return Units taken.
	static int TakeFromGround(vector center, float radius, ResourceName good, int needed)
	{
		if (!Replication.IsServer() || needed <= 0)
			return 0;

		array<IEntity> found = {};
		LF_HaulGroundQuery query = new LF_HaulGroundQuery();
		query.Find(center, radius, good, found);
		int taken;
		foreach (IEntity e : found)
		{
			int want = needed - taken;
			if (want <= 0)
				break;

			int units = UnitsOf(e);
			LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(e);
			if (units > want && quantity)
			{
				int change;
				quantity.RemoveQuantity(want, false, change);
				taken += units - quantity.GetQuantity();
				continue;
			}

			if (units > want)
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(e);
			taken += units;
		}

		return taken;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p user can fill a \p sackPrefab now. Runs on either side; the server runs it again. A station
	//! (\p groundRadius > 0) also counts the pieces lying free at its feet within that radius of \p station.
	static LF_EHaulSackRefusal CheckFill(IEntity user, ResourceName sackPrefab, IEntity station = null, float groundRadius = 0)
	{
		int needed;
		ResourceName content = PrefabContent(sackPrefab, needed);
		int held = 0;
		if (user && !content.IsEmpty())
			held = LF_InventoryUtils.GetAmount(user, content);
		if (station && groundRadius > 0 && !content.IsEmpty())
			held += GroundUnits(station.GetOrigin(), groundRadius, content);

		return DecideFill(user != null, !content.IsEmpty(), LF_ShoulderCarry.Carried(user) != null, held, needed);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: takes a sack's pieces from \p user (then from the ground at \p station within \p groundRadius) and
	//! puts a filled \p sackPrefab on their shoulder. NONE when it did.
	static LF_EHaulSackRefusal ServerFill(IEntity user, ResourceName sackPrefab, IEntity station = null, float groundRadius = 0)
	{
		if (!Replication.IsServer())
			return LF_EHaulSackRefusal.NOT_SERVER;

		bool crate = IsCratePrefab(sackPrefab);
		// The station's pieces are taken only by someone standing at it, whatever a client says.
		if (user && station && groundRadius > 0 && vector.Distance(user.GetOrigin(), station.GetOrigin()) > groundRadius + FILL_REACH_M)
			return Refuse(user, LF_EHaulSackRefusal.TOO_FAR, "fill", sackPrefab, crate);

		LF_EHaulSackRefusal refusal = CheckFill(user, sackPrefab, station, groundRadius);
		if (refusal != LF_EHaulSackRefusal.NONE)
			return Refuse(user, refusal, "fill", sackPrefab, crate);

		int needed;
		ResourceName content = PrefabContent(sackPrefab, needed);
		int fromHand = LF_Utils.MinInt(LF_InventoryUtils.GetAmount(user, content), needed);
		int removed = 0;
		if (fromHand > 0)
			removed = LF_InventoryUtils.RemoveAmount(user, content, fromHand);
		int fromGround = 0;
		if (removed == fromHand && removed < needed && station)
			fromGround = TakeFromGround(station.GetOrigin(), groundRadius, content, needed - removed);

		if (removed + fromGround != needed)
		{
			if (removed + fromGround > 0)
				LF_InventoryUtils.AddAmount(user, content, removed + fromGround, true);
			return Refuse(user, LF_EHaulSackRefusal.FAILED, "fill: took " + (removed + fromGround).ToString() + " of " + needed.ToString() + " pieces", sackPrefab, crate);
		}

		IEntity sack = LF_Utils.SpawnEntityPrefab(sackPrefab, user.GetOrigin() + "0 0.4 0");
		if (!sack || !LF_ShoulderCarry.Hoist(user, sack))
		{
			if (sack)
				SCR_EntityHelper.DeleteEntityAndChildren(sack);
			LF_InventoryUtils.AddAmount(user, content, needed, true);
			return Refuse(user, LF_EHaulSackRefusal.FAILED, "fill: the load did not go on the shoulder", sackPrefab, crate);
		}

		s_iFills = s_iFills + 1;
		LF_Debug.Info(FEATURE, string.Format("filled %1 with %2 x%3 (%4 held, %5 from the ground; fills %6)", LF_Utils.GetPrefabName(sack), content, needed, removed, fromGround, s_iFills));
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
	//! Server: opens \p sack into all its pieces in \p manager. Nothing ever drops: when they do not fit the sack stays
	//! closed and the owner is told (#5397). \return The pieces stored, or -1 when the sack stays as it was.
	static int Open(InventoryStorageManagerComponent manager, IEntity sack, IEntity tell = null)
	{
		int pieces = PiecesOf(sack);
		if (!Unpack(manager, sack, pieces, tell))
			return -1;

		return pieces;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: removes \p sack and puts \p give of its pieces loose into \p manager (a part sale keeps the rest of a
	//! sack: give < pieces; give 0 just removes it). All or nothing: when the pieces do not fit, every piece added is
	//! taken back, the sack stays (or is put back where it was) and the owner hears "#LF-HaulSack_NoRoom".
	//! \return True when the sack is gone and the pieces are in \p manager.
	static bool Unpack(InventoryStorageManagerComponent manager, IEntity sack, int give, IEntity tell = null)
	{
		if (!Replication.IsServer() || !manager || !IsSack(sack))
			return false;

		ResourceName content = ContentOf(sack);
		ResourceName prefab = LF_Utils.GetPrefabName(sack);
		IEntity owner = manager.GetOwner();
		IEntity told = tell;
		if (!told)
			told = owner;
		bool crate = IsCratePrefab(prefab);
		if (give <= 0)
			return DeleteSack(manager, sack, prefab);

		// First with the sack still in place, so the common case (room to spare) never deletes before it knows.
		int stored = LF_InventoryUtils.AddAmount(manager, content, give, false);
		if (stored == give)
		{
			if (DeleteSack(manager, sack, prefab))
			{
				Opened(prefab, content, give);
				return true;
			}

			LF_InventoryUtils.RemoveAmount(manager, content, stored);
			Refuse(told, LF_EHaulSackRefusal.FAILED, "open: the load did not leave the inventory", prefab, crate);
			return false;
		}

		if (stored > 0)
			LF_InventoryUtils.RemoveAmount(manager, content, stored);

		// The room the sack itself takes (a trunk's volume) may be what the pieces need: take it out and try again,
		// and put it back where it was when they still do not fit.
		IEntity carrier = null;
		if (owner && LF_ShoulderCarry.Carried(owner) == sack)
			carrier = owner;
		InventoryStorageManagerComponent holder = LF_InventoryUtils.GetResponsibleStorageManager(sack);
		if (!DeleteSack(manager, sack, prefab))
		{
			Refuse(told, LF_EHaulSackRefusal.NO_ROOM, "open: no room for " + give.ToString() + " pieces", prefab, crate);
			return false;
		}

		stored = LF_InventoryUtils.AddAmount(manager, content, give, false);
		if (stored == give)
		{
			Opened(prefab, content, give);
			return true;
		}

		if (stored > 0)
			LF_InventoryUtils.RemoveAmount(manager, content, stored);
		PutBack(prefab, carrier, holder, owner);
		Refuse(told, LF_EHaulSackRefusal.NO_ROOM, "open: " + stored.ToString() + " of " + give.ToString() + " pieces fit, the load stays closed", prefab, crate);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Opened(ResourceName prefab, ResourceName content, int pieces)
	{
		s_iOpens = s_iOpens + 1;
		LF_Debug.Info(FEATURE, string.Format("opened %1: %2 x%3 stored", prefab, content, pieces));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool DeleteSack(InventoryStorageManagerComponent manager, IEntity sack, ResourceName prefab)
	{
		InventoryStorageManagerComponent holder = LF_InventoryUtils.GetResponsibleStorageManager(sack);
		bool deleted = false;
		if (holder)
			deleted = holder.TryDeleteItem(sack);
		if (!deleted)
			deleted = manager.TryDeleteItem(sack);
		if (!deleted)
			LF_Debug.Warn(FEATURE, "open refused: the load did not leave the inventory: " + prefab);

		return deleted;
	}

	//------------------------------------------------------------------------------------------------
	//! A fresh \p prefab back where the opened one was: the carrier's shoulder, else the storage that held it. Never
	//! lost: if neither takes it, it stands at the owner's feet and that is logged.
	protected static void PutBack(ResourceName prefab, IEntity carrier, InventoryStorageManagerComponent holder, IEntity owner)
	{
		vector at = "0 0 0";
		if (owner)
			at = owner.GetOrigin() + "0 0.4 0";

		IEntity sack = LF_Utils.SpawnEntityPrefab(prefab, at);
		if (!sack)
		{
			LF_Debug.Error(FEATURE, "put back failed: the load did not spawn: " + prefab);
			return;
		}

		if (carrier && LF_ShoulderCarry.Hoist(carrier, sack))
			return;

		// A character's storages are pockets and packs, where a shoulder load never goes (LF_CargoHaulingGate).
		if (holder && !LF_Component<LF_HandInventoryStorageComponent>.Find(holder.GetOwner()))
		{
			EntityID scope = LF_ServerInsertScope.Begin(sack);
			bool inserted = holder.TryInsertItem(sack);
			LF_ServerInsertScope.End(scope);
			if (inserted)
				return;
		}

		LF_Debug.Error(FEATURE, string.Format("put back: %1 stands at the feet of %2", prefab, owner));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: opens sacks of \p good in \p manager until it holds at least \p needed loose pieces (or no sack is left).
	//! A sack whose pieces do not fit stays closed and stops it, so nothing is opened onto the ground (review #5397).
	//! \return The sacks opened.
	static int OpenFor(InventoryStorageManagerComponent manager, ResourceName good, int needed, IEntity tell = null)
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

			if (Open(manager, sack, tell) < 0)
				break;

			opened++;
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
	protected static LF_EHaulSackRefusal Refuse(IEntity user, LF_EHaulSackRefusal refusal, string what, string subject, bool crate = false)
	{
		LF_Debug.Warn(FEATURE, string.Format("%1 refused (%2): %3", what, typename.EnumToString(LF_EHaulSackRefusal, refusal), subject));
		string key = RefusalKey(refusal, crate);
		if (user && !key.IsEmpty())
			LF_Utils.NotifyEntity(user, key, "#LF-HaulSack_Title", 4.0);

		return refusal;
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_EHaulSackRefusal refusal, bool crate = false)
	{
		switch (refusal)
		{
			case LF_EHaulSackRefusal.CARRYING: return "#LF-HaulSack_Carrying";
			case LF_EHaulSackRefusal.NO_ROOM: return "#LF-HaulSack_NoRoom";
		}

		if (refusal == LF_EHaulSackRefusal.SHORT && crate)
			return "#LF-HaulSack_ShortCrate";
		if (refusal == LF_EHaulSackRefusal.TOO_FAR && crate)
			return "#LF-HaulSack_TooFarStation";

		switch (refusal)
		{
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
