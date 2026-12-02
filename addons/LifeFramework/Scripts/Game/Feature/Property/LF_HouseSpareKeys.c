//------------------------------------------------------------------------------------------------
//! Spare keys and "Change the locks" at a house's sale sign (#5316, HO-15).
//!
//! CUT. "Cut a spare key ($50)" is the owner's: the fee comes from the bank account first, carried cash
//! covers the rest (LF_LicenceFeeWallet), and a key for the house's current lock lands in their pockets
//! (at their feet when full). At most three spares are out at once; a fourth is refused with the count
//! and nothing is taken. The key is made before any money moves, so a failed spawn costs nothing.
//!
//! RE-KEY. "Change the locks" is the owner's too and costs nothing in 0.4.0: the house's lock generation
//! goes up (LF_LockComponent "KEY GENERATIONS"), so every key cut before stops opening it, the owner gets
//! one fresh key and the spare count returns to zero. The owner still passes without a key.
//!
//! CHANGE OF OWNER. When an owner gives the house up or hands it on, the locks change by themselves
//! (OnOwnerChanged), so the old owner's keys and spares stop working; a buyer's purchase key is cut for the
//! current lock. Restoring a saved owner on load is no change of owner. Every key check (doors, the marker
//! gate in LF_BuildSiteComponent.IsKeyFor, furniture placement in LF_PlacementPolicy.FillHouse) goes
//! through LF_LockComponent.KeyOpens.
//!
//! WHO DECIDES. The server re-checks the owner in PerformAction and finds the house from the sign used,
//! never from an id the client sends. The generation and spare count replicate on the house manager so a
//! client's prompts and door checks match the server's.
//!
//! PERSISTENCE. Section "housekeys" (LF_HouseSpareKeySavePayload): one row per house that was ever
//! re-keyed or had a spare cut. The keys themselves are items; a carried key keeps its identifier, which
//! names its generation, through the carried snapshot.
//------------------------------------------------------------------------------------------------
class LF_HouseSpareKeyRow : Managed
{
	static const int ROW_VERSION = 1;

	//! Row format, written first. 1 is this shape.
	int m_iVersion;
	string m_sHouseId;
	int m_iGeneration;
	int m_iSpares;
}

//------------------------------------------------------------------------------------------------
class LF_HouseSpareKeys
{
	static const string FEATURE = "Property";
	static const string REASON = "house_spare_key";

	//! The plan's owner rows (0.4.0 section 2, HO-15): the fee and the spares out at once.
	static const int SPARE_FEE = 50; // lf-fixed: the 0.4.0 plan sets it (HO-15); an LF_PropertyConfig row is outside this card
	static const int MAX_SPARES = 3; // lf-fixed: the 0.4.0 plan sets it (HO-15); an LF_PropertyConfig row is outside this card

	static const string REFUSE_NOT_SERVER = "#LF-SpareKey_RefuseServer";
	static const string REFUSE_NO_HOUSE = "#LF-SpareKey_RefuseHouse";
	static const string REFUSE_NOT_OWNER = "#LF-SpareKey_RefuseOwner";
	static const string REFUSE_FULL = "#LF-SpareKey_Full";
	static const string REFUSE_NO_MONEY = "#LF-SpareKey_RefuseMoney";
	static const string REFUSE_NO_KEY = "#LF-SpareKey_RefuseKey";

	protected static ref map<string, ref LF_HouseSpareKeyRow> s_mRows;

	//------------------------------------------------------------------------------------------------
	protected static LF_HouseSpareKeyRow Row(string houseId, bool create)
	{
		if (!s_mRows)
			s_mRows = new map<string, ref LF_HouseSpareKeyRow>();

		LF_HouseSpareKeyRow row = s_mRows.Get(houseId);
		if (row || !create)
			return row;

		row = new LF_HouseSpareKeyRow();
		row.m_iVersion = LF_HouseSpareKeyRow.ROW_VERSION;
		row.m_sHouseId = houseId;
		s_mRows.Set(houseId, row);
		return row;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Server: the spares cut for this house since its last lock change.
	static int SparesOf(string houseId)
	{
		LF_HouseSpareKeyRow row = Row(houseId, false);
		if (!row)
			return 0;

		return row.m_iSpares;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Server: the house's lock generation (0 when never re-keyed).
	static int GenerationOf(string houseId)
	{
		LF_HouseSpareKeyRow row = Row(houseId, false);
		if (!row)
			return 0;

		return row.m_iGeneration;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the user is the house's owner (a key holder is not).
	static bool IsOwner(LF_HouseManagerComponent house, IEntity user)
	{
		if (!house || !user || house.GetHouseIdentifier().IsEmpty() || house.GetOwnerKey().IsEmpty())
			return false;

		return LF_VehicleLockComponent.IdentifiersMatch(LF_Houses.CharacterKeyOf(user), house.GetOwnerKey());
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the item is a house key that opens this house's current lock (no logging: per frame).
	static bool ItemOpens(IEntity item, string houseId)
	{
		if (!item)
			return false;

		LF_KeyComponent key = LF_Component<LF_KeyComponent>.Find(item);
		if (!key)
			return false;

		return LF_LockComponent.KeyOpens(key.GetHouseIdentifier(), houseId);
	}

	//------------------------------------------------------------------------------------------------
	//! Mirrors one row onto the lock rule and the live house (its replicated view for clients).
	protected static void Publish(LF_HouseSpareKeyRow row)
	{
		LF_LockComponent.SetKeyGeneration(row.m_sHouseId, row.m_iGeneration);
		LF_HouseManagerComponent house = LF_Houses.Find(row.m_sHouseId);
		if (house)
			house.LF_SetKeyState(row.m_iGeneration, row.m_iSpares);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: called when a house registers or syncs its doors, so a house streamed in after the load
	//! still carries its saved generation.
	static void PullInto(LF_HouseManagerComponent house)
	{
		if (!house || house.GetHouseIdentifier().IsEmpty())
			return;

		LF_HouseSpareKeyRow row = Row(house.GetHouseIdentifier(), false);
		if (row)
			house.LF_SetKeyState(row.m_iGeneration, row.m_iSpares);
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns a key for the house's current lock at the user. Null (logged) when the prefab failed.
	protected static IEntity MakeKey(IEntity user, string houseId, int generation)
	{
		IEntity key = LF_Utils.SpawnEntityPrefab(LF_HouseSaleComponent.KEY_PREFAB, user.GetOrigin() + Vector(0, 0.2, 0));
		LF_KeyComponent keyComponent;
		if (key)
			keyComponent = LF_Component<LF_KeyComponent>.Find(key);

		if (!keyComponent)
		{
			LF_Debug.Error(FEATURE, string.Format("house key for %1 did not spawn; nothing changed", houseId));
			if (key)
				SCR_EntityHelper.DeleteEntityAndChildren(key);

			return null;
		}

		keyComponent.SetHouseIdentifier(LF_LockComponent.KeyIdFor(houseId, generation));
		return key;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Pocket(IEntity user, IEntity key, string houseId)
	{
		SCR_InventoryStorageManagerComponent inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(user);
		if (!inventory || !inventory.TryInsertItem(key))
			LF_Debug.Warn(FEATURE, string.Format("a key to house %1 did not fit the owner's inventory; it lies at their feet", houseId));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the owner cuts a spare key for SPARE_FEE, at most MAX_SPARES out at once.
	//! \return "" when cut, else the refusal key (logged).
	static string CutSpare(LF_HouseManagerComponent house, IEntity user)
	{
		return CutSpareWith(house, user, new LF_LicenceFeeWallet(user, LF_Utils.GetPlayerUID(user), REASON));
	}

	//------------------------------------------------------------------------------------------------
	//! CutSpare paying from the given wallet (tests pass their own).
	static string CutSpareWith(LF_HouseManagerComponent house, IEntity user, notnull LF_LicenceFeeWallet wallet)
	{
		if (!Replication.IsServer())
			return REFUSE_NOT_SERVER;

		if (!house || house.GetHouseIdentifier().IsEmpty() || !user)
		{
			LF_Debug.Warn(FEATURE, "spare key refused: no house behind this sign");
			return REFUSE_NO_HOUSE;
		}

		string houseId = house.GetHouseIdentifier();
		if (!IsOwner(house, user))
		{
			LF_Debug.Warn(FEATURE, string.Format("spare key refused: %1 is not the owner of house %2", LF_Houses.CharacterKeyOf(user), houseId));
			return REFUSE_NOT_OWNER;
		}

		int spares = SparesOf(houseId);
		if (spares >= MAX_SPARES)
		{
			LF_Debug.Info(FEATURE, string.Format("spare key refused for house %1: %2 of %3 spares already out", houseId, spares, MAX_SPARES));
			return REFUSE_FULL;
		}

		if (wallet.Carried() < SPARE_FEE)
		{
			LF_Debug.Info(FEATURE, string.Format("spare key refused for house %1: costs %2, the owner has %3", houseId, SPARE_FEE, wallet.Carried()));
			return REFUSE_NO_MONEY;
		}

		// The key is made before any money moves, so a failure costs the owner nothing.
		int generation = GenerationOf(houseId);
		IEntity key = MakeKey(user, houseId, generation);
		if (!key)
			return REFUSE_NO_KEY;

		int taken = wallet.Take(SPARE_FEE);
		if (taken != SPARE_FEE)
		{
			if (taken > 0)
				wallet.Put(taken);

			SCR_EntityHelper.DeleteEntityAndChildren(key);
			LF_Debug.Error(FEATURE, string.Format("spare key refused for house %1: took %2 of %3, refunded", houseId, taken, SPARE_FEE));
			return REFUSE_NO_MONEY;
		}

		LF_HouseSpareKeyRow row = Row(houseId, true);
		row.m_iSpares = spares + 1;
		Publish(row);
		Pocket(user, key, houseId);
		LF_Debug.Info(FEATURE, string.Format("spare key %1 of %2 cut for house %3 (lock %4): fee %5 (bank %6, cash %7), now %8 left", row.m_iSpares, MAX_SPARES, houseId, generation, SPARE_FEE, wallet.FromBank(), wallet.FromCash(), wallet.Carried()));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the owner re-keys the house. Every earlier key stops opening it, the owner gets one fresh
	//! key, the spare count returns to zero. No fee in 0.4.0.
	//! \return "" when changed, else the refusal key (logged).
	static string ChangeLocks(LF_HouseManagerComponent house, IEntity user)
	{
		if (!Replication.IsServer())
			return REFUSE_NOT_SERVER;

		if (!house || house.GetHouseIdentifier().IsEmpty() || !user)
		{
			LF_Debug.Warn(FEATURE, "change the locks refused: no house behind this sign");
			return REFUSE_NO_HOUSE;
		}

		string houseId = house.GetHouseIdentifier();
		if (!IsOwner(house, user))
		{
			LF_Debug.Warn(FEATURE, string.Format("change the locks refused: %1 is not the owner of house %2", LF_Houses.CharacterKeyOf(user), houseId));
			return REFUSE_NOT_OWNER;
		}

		int generation = GenerationOf(houseId) + 1;
		IEntity key = MakeKey(user, houseId, generation);
		if (!key)
			return REFUSE_NO_KEY;

		LF_HouseSpareKeyRow row = Row(houseId, true);
		row.m_iGeneration = generation;
		row.m_iSpares = 0;
		Publish(row);
		int dropped = DropDeadKeys(user, houseId);
		Pocket(user, key, houseId);
		LF_Debug.Info(FEATURE, string.Format("locks changed on house %1: lock %2, every older key refused, %3 dead key(s) taken from the owner, one fresh key given, spares 0", houseId, generation, dropped));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: removes the owner's own keys for this house that no longer open it, so a lock change does not
	//! leave look-alike dead keys in their pockets (and repeated changes pile no items up).
	//! \return How many were removed.
	protected static int DropDeadKeys(IEntity user, string houseId)
	{
		SCR_InventoryStorageManagerComponent inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(user);
		if (!inventory)
			return 0;

		array<IEntity> items = {};
		inventory.GetItems(items);
		int dropped = 0;
		foreach (IEntity item : items)
		{
			LF_KeyComponent key = LF_Component<LF_KeyComponent>.Find(item);
			if (!key)
				continue;

			int generation;
			if (LF_LockComponent.KeyBase(key.GetHouseIdentifier(), generation) != houseId || LF_LockComponent.KeyOpens(key.GetHouseIdentifier(), houseId))
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(item);
			dropped++;
		}

		return dropped;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a change of owner changes the locks. When an owner gives the house up or hands it on (a release,
	//! a repossession, a transfer), the lock generation goes up, so the previous owner's keys and spares stop
	//! opening it, and no spares are out. A buy from the market (no previous owner) keeps the lock the release
	//! already changed; the purchase key is cut for it (LF_HouseSaleComponent.Buy). A load never comes here.
	static void OnOwnerChanged(string houseId, string previousOwner)
	{
		if (houseId.IsEmpty())
			return;

		if (previousOwner.IsEmpty())
		{
			LF_HouseSpareKeyRow known = Row(houseId, false);
			if (!known || known.m_iSpares == 0)
				return;

			known.m_iSpares = 0;
			Publish(known);
			LF_Debug.Info(FEATURE, string.Format("house %1 changed owner: spare count back to 0", houseId));
			return;
		}

		LF_HouseSpareKeyRow row = Row(houseId, true);
		row.m_iGeneration = row.m_iGeneration + 1;
		row.m_iSpares = 0;
		Publish(row);
		LF_Debug.Info(FEATURE, string.Format("house %1 left owner %2: locks changed to lock %3, every older key refused, spares 0", houseId, previousOwner, row.m_iGeneration));
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_HouseSpareKeyRow> ExportAll()
	{
		array<ref LF_HouseSpareKeyRow> rows = new array<ref LF_HouseSpareKeyRow>();
		if (!s_mRows)
			return rows;

		foreach (string houseId, LF_HouseSpareKeyRow row : s_mRows)
		{
			if (row)
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the book with the saved rows (idempotent: a live re-apply gives the same state).
	//! \return The rows kept.
	static int ApplyAll(array<ref LF_HouseSpareKeyRow> rows)
	{
		s_mRows = new map<string, ref LF_HouseSpareKeyRow>();
		int kept = 0;
		foreach (LF_HouseSpareKeyRow row : rows)
		{
			if (!row || row.m_sHouseId.IsEmpty())
				continue;

			row.m_iGeneration = LF_Utils.MaxInt(row.m_iGeneration, 0);
			row.m_iSpares = LF_Utils.ClampInt(row.m_iSpares, 0, MAX_SPARES);
			s_mRows.Set(row.m_sHouseId, row);
			Publish(row);
			kept++;
		}

		return kept;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mRows = null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HouseSpareKeys' statics (LF_StaticReset finds it by reflection).
class LF_HouseSpareKeys_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HouseSpareKeys";
	}

	override void Apply()
	{
		LF_HouseSpareKeys.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The house carries its lock generation and spare count for clients (prompts, door checks).
modded class LF_HouseManagerComponent
{
	[RplProp(onRplName: "LF_OnKeyStateRpl")]
	protected int m_iLfKeyGeneration;

	[RplProp(onRplName: "LF_OnKeyStateRpl")]
	protected int m_iLfSpareKeys;

	//------------------------------------------------------------------------------------------------
	//! Server: sets the replicated view (LF_HouseSpareKeys owns the saved values).
	void LF_SetKeyState(int generation, int spares)
	{
		if (!Replication.IsServer())
			return;

		if (m_iLfKeyGeneration == generation && m_iLfSpareKeys == spares)
			return;

		m_iLfKeyGeneration = generation;
		m_iLfSpareKeys = spares;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Client: learn the house's lock generation for the door checks.
	protected void LF_OnKeyStateRpl()
	{
		LF_LockComponent.SetKeyGeneration(GetHouseIdentifier(), m_iLfKeyGeneration);
	}

	//------------------------------------------------------------------------------------------------
	int LF_GetKeyGeneration()
	{
		return m_iLfKeyGeneration;
	}

	//------------------------------------------------------------------------------------------------
	int LF_GetSpareKeys()
	{
		return m_iLfSpareKeys;
	}

	//------------------------------------------------------------------------------------------------
	override void SyncDoors()
	{
		super.SyncDoors();
		if (Replication.IsServer())
			LF_HouseSpareKeys.PullInto(this);
	}

	//------------------------------------------------------------------------------------------------
	//! True while a saved "houses" row is applied: restoring an owner is no change of owner, so it never re-keys.
	protected bool m_bLfApplyingSaved;

	//------------------------------------------------------------------------------------------------
	override bool ApplyLockState(LF_HouseLockRecord record)
	{
		m_bLfApplyingSaved = true;
		bool applied = super.ApplyLockState(record);
		m_bLfApplyingSaved = false;
		return applied;
	}

	//------------------------------------------------------------------------------------------------
	override void SetOwner(string ownerKey)
	{
		string previous = GetOwnerKey();
		super.SetOwner(ownerKey);
		if (Replication.IsServer() && !m_bLfApplyingSaved && previous != GetOwnerKey())
			LF_HouseSpareKeys.OnOwnerChanged(GetHouseIdentifier(), previous);
	}
}

//------------------------------------------------------------------------------------------------
//! A re-keyed house's key names its house without the lock mark.
modded class LF_KeyItemUIInfo
{
	override string GetInventoryItemName(InventoryItemComponent item)
	{
		if (item && item.GetOwner())
		{
			LF_KeyComponent houseKey = LF_Component<LF_KeyComponent>.Find(item.GetOwner());
			int generation;
			if (houseKey && !houseKey.GetHouseIdentifier().IsEmpty())
				return WidgetManager.Translate("#LF-ItemName_HouseKeyOf", HouseLabel(LF_LockComponent.KeyBase(houseKey.GetHouseIdentifier(), generation)));
		}

		return super.GetInventoryItemName(item);
	}
}

//------------------------------------------------------------------------------------------------
//! Base of the two owner actions on the sale sign.
class LF_HouseSignKeyActionBase : ScriptedUserAction
{
	protected LF_HouseSaleComponent m_Sign;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Sign = LF_Component<LF_HouseSaleComponent>.Find(pOwnerEntity);
		if (!m_Sign)
			LF_Debug.Error(LF_HouseSpareKeys.FEATURE, "house key action on an entity with no LF_HouseSaleComponent; action hidden");
	}

	//------------------------------------------------------------------------------------------------
	protected LF_HouseManagerComponent House()
	{
		return LF_HouseSignOwner.FindHouse(m_Sign);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Sign || !m_Sign.IsOwned() || !LF_Systems.IsEnabled(LF_LockComponent.SYSTEM))
			return false;

		return LF_HouseSpareKeys.IsOwner(House(), user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	protected string Act(LF_HouseManagerComponent house, IEntity user)
	{
		return "";
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !m_Sign)
			return;

		if (LF_Systems.Refuses(LF_LockComponent.SYSTEM, "house key action"))
			return;

		// A refusal (no money, no house, a key that failed to spawn) answers the player, not only the log.
		string refusal = Act(House(), pUserEntity);
		if (refusal.IsEmpty() || refusal == LF_HouseSpareKeys.REFUSE_NOT_SERVER || !pUserEntity)
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		if (playerId > 0)
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-Property_Title", refusal, 6.0, LF_ENotificationType.WARNING);
	}
}

//------------------------------------------------------------------------------------------------
//! "Cut a spare key ($50, 1 of 3 out)" for the owner; greyed with the count when three are out.
class LF_HouseSignSpareKeyAction : LF_HouseSignKeyActionBase
{
	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		LF_HouseManagerComponent house = House();
		if (house && house.LF_GetSpareKeys() >= LF_HouseSpareKeys.MAX_SPARES)
		{
			SetCannotPerformReason(WidgetManager.Translate(LF_HouseSpareKeys.REFUSE_FULL, house.LF_GetSpareKeys(), LF_HouseSpareKeys.MAX_SPARES));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		int spares = 0;
		LF_HouseManagerComponent house = House();
		if (house)
			spares = house.LF_GetSpareKeys();

		outName = LF_Terms.Text("#LF-SpareKey_Cut", LF_HouseSpareKeys.SPARE_FEE.ToString(), spares.ToString(), LF_HouseSpareKeys.MAX_SPARES.ToString());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected string Act(LF_HouseManagerComponent house, IEntity user)
	{
		return LF_HouseSpareKeys.CutSpare(house, user);
	}
}

//------------------------------------------------------------------------------------------------
//! "Change the locks" for the owner: every earlier key stops working, one fresh key to the owner.
class LF_HouseSignChangeLocksAction : LF_HouseSignKeyActionBase
{
	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-SpareKey_ChangeLocks";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected string Act(LF_HouseManagerComponent house, IEntity user)
	{
		return LF_HouseSpareKeys.ChangeLocks(house, user);
	}
}
