//------------------------------------------------------------------------------------------------
//! House door lock: a replicated locked flag plus a replicated house identifier that the
//! matching key must carry. The vanilla SCR_DoorUserAction gate reads this component; see
//! LF_DoorUserAction.c.
//!
//! IDENTIFIER. A door's identifier is the house it belongs to. Editor-set m_sDebugIdentifier
//! binds a whole prefab lineage (the DebugWorld fixtures); a house's LF_HouseManagerComponent
//! syncs its identifier onto every door it owns at spawn and on lock changes. An empty
//! identifier matches nothing, so an unbound door cannot be opened by a stray key.
//!
//! REPLICATION. Both RplProps are written on the server only (the manager sync and the
//! editor attributes), so a client never invents lock state. BumpMe is throttled: only when a
//! value actually changes. A changed flag does not broadcast itself; without BumpMe a locked
//! door would still read as open on every client.
//!
//! KEY MATCHING. IsValidKey goes through KeyOpens: the key's house (LF_VehicleLockComponent.IdentifiersMatch,
//! both non-empty and equal) and the house's current lock generation ("Change the locks", #5316, see
//! KEY GENERATIONS below). A house never re-keyed is generation 0, whose keys carry the plain house id.
//!
//! OWNER. m_sOwnerKey is the character key (LF_Houses.CharacterKeyOf) of the house owner, synced
//! from LF_HouseManagerComponent. The owner passes a locked door without a key. Empty on doors that
//! belong to no owned house (vaults, cells, armories), so those keep the key-only rule.
//!
//! PERSISTENCE. A door's lock state and owner come from its house (LF_HouseManagerComponent), which
//! LF_Houses saves under the house identifier (the "houses" payload). A door with no house manager
//! keeps its editor state on a restart.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "EveronLife/Feature/Houses", description: "Locks a house door to players holding a matching key.")]
class LF_LockComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_LockComponent : ScriptComponent
{
	//! The system a server switches house locks off with (#1075). Saved lock state is kept.
	static const string SYSTEM = "Houses";

	[Attribute("", desc: "Editor binding: house identifier this door belongs to. Leave empty to sync from the house manager.")]
	protected string m_sDebugIdentifier;

	[Attribute("0", desc: "Editor binding: start the door locked at spawn.")]
	protected bool m_bDebugLocked;

	[Attribute("", desc: "Sign key shown as the refusal while this door is locked and the user has no key (a jail cell door says '#LF-Cell_Locked'). Empty: the house wording.")]
	protected string m_sLockedReason;

	[RplProp()]
	protected bool m_bLocked;

	[RplProp()]
	protected string m_sHouseIdentifier;

	//! Character key of the house owner, empty when nobody owns it. Replicated so a client's prompt
	//! matches the server's decision; the server still decides.
	[RplProp()]
	protected string m_sOwnerKey;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// EOnInit only fires for a component that asks for it; without this m_bDebugLocked was never applied.
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		// Direct field writes: the initial RplProp values broadcast on registration, so BumpMe
		// (which marks a CHANGE) is not needed here. Same pattern as LF_VehicleLockComponent.
		if (Replication.IsServer())
		{
			if (!m_sDebugIdentifier.IsEmpty())
				m_sHouseIdentifier = m_sDebugIdentifier;

			// Only raises the flag, so a lock set earlier (house manager, load) is not cleared.
			if (m_bDebugLocked)
				m_bLocked = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the editor set this door to start locked (read before its own init ran).
	bool StartsLocked()
	{
		return m_bDebugLocked;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the door is locked.
	bool IsLocked()
	{
		return m_bLocked;
	}

	//------------------------------------------------------------------------------------------------
	void Lock()
	{
		SetLocked(true);
	}

	//------------------------------------------------------------------------------------------------
	void Unlock()
	{
		SetLocked(false);
	}

	//------------------------------------------------------------------------------------------------
	void ToggleLock()
	{
		SetLocked(!m_bLocked);
	}

	//------------------------------------------------------------------------------------------------
	//! Server-authoritative: only the server changes lock state. The door action gate reads this
	//! state on client and server; a client write would only corrupt its own proxy.
	//! \param locked The new lock state.
	void SetLocked(bool locked)
	{
		if (!Replication.IsServer())
			return;

		if (m_bLocked == locked)
			return;

		m_bLocked = locked;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! \return The identifier of the house this door belongs to, empty when unbound.
	string GetHouseIdentifier()
	{
		return m_sHouseIdentifier;
	}

	//------------------------------------------------------------------------------------------------
	//! Server-authoritative: only the house manager (or the server) assigns a house identifier.
	//! \param identifier The house identifier the matching key must carry.
	void SetHouseIdentifier(string identifier)
	{
		if (!Replication.IsServer())
			return;

		if (m_sHouseIdentifier == identifier)
			return;

		m_sHouseIdentifier = identifier;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! \return The sign key this door answers a user with no key: the house wording unless the door sets its own.
	string GetLockedReason()
	{
		if (m_sLockedReason.IsEmpty())
			return "#EL-HouseLock_Reason";

		return m_sLockedReason;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The character key of the house owner, empty when nobody owns it.
	string GetOwnerKey()
	{
		return m_sOwnerKey;
	}

	//------------------------------------------------------------------------------------------------
	//! Server-authoritative: only the house manager assigns the owner.
	//! \param ownerKey Character key of the owner, empty for none.
	void SetOwnerKey(string ownerKey)
	{
		if (!Replication.IsServer())
			return;

		if (m_sOwnerKey == ownerKey)
			return;

		m_sOwnerKey = ownerKey;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! \param user The character to test.
	//! \return True when the door's house has an owner and the user is that character.
	bool IsOwner(IEntity user)
	{
		if (m_sOwnerKey.IsEmpty())
			return false;

		return LF_VehicleLockComponent.IdentifiersMatch(LF_Houses.CharacterKeyOf(user), m_sOwnerKey);
	}

	//------------------------------------------------------------------------------------------------
	//! Who may pass this door while it is locked: the house owner and anyone holding a matching key.
	//! Passing never unlocks the door (#2410).
	//! \param user The character at the door.
	//! \return True when the user may open the locked door.
	bool UserMayEnter(IEntity user)
	{
		if (IsOwner(user))
			return true;

		return UserHasValidKey(user);
	}

	//------------------------------------------------------------------------------------------------
	//! \param key The item to test.
	//! \return True when the key carries an LF_KeyComponent whose identifier matches this door's
	//! house identifier. Door actions run this every frame, so it does not log (#2411).
	bool IsValidKey(IEntity key)
	{
		if (!key)
			return false;

		LF_KeyComponent keyComponent = LF_Component<LF_KeyComponent>.Find(key);
		if (!keyComponent)
			return false;

		return KeyOpens(keyComponent.GetHouseIdentifier(), m_sHouseIdentifier);
	}

	//------------------------------------------------------------------------------------------------
	//! KEY GENERATIONS (#5316). "Change the locks" re-keys a house: its generation goes up and only a key
	//! cut for the new generation opens it. A key's identifier is the house id for generation 0 (every key
	//! made before re-keying existed) and "<house id>#k<generation>" after, so the identifier alone, which
	//! the carried snapshot already saves, says which lock it was cut for. LF_HouseSpareKeys owns and saves
	//! the generations and writes them here; a client learns them from the house's replicated generation.
	static const string GENERATION_MARK = "#k";

	protected static ref map<string, int> s_mKeyGenerations;

	//------------------------------------------------------------------------------------------------
	//! \return The identifier a key cut for this house's lock generation carries.
	static string KeyIdFor(string houseId, int generation)
	{
		if (houseId.IsEmpty() || generation <= 0)
			return houseId;

		return houseId + GENERATION_MARK + generation.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \param generation Set to the generation the key was cut for (0 for a plain house id).
	//! \return The house id a key identifier was cut for, without its generation mark.
	static string KeyBase(string keyId, out int generation)
	{
		generation = 0;
		int mark = keyId.LastIndexOf(GENERATION_MARK);
		if (mark <= 0)
			return keyId;

		string digits = keyId.Substring(mark + GENERATION_MARK.Length(), keyId.Length() - mark - GENERATION_MARK.Length()); // lf-bounded: a key identifier is a short house id
		int parsed = digits.ToInt();
		if (parsed <= 0 || parsed.ToString() != digits)
			return keyId;

		generation = parsed;
		return keyId.Substring(0, mark); // lf-bounded: a key identifier is a short house id
	}

	//------------------------------------------------------------------------------------------------
	//! Records a house's current lock generation (the server's saved value, or a client's replicated view).
	static void SetKeyGeneration(string houseId, int generation)
	{
		if (houseId.IsEmpty())
			return;

		if (!s_mKeyGenerations)
			s_mKeyGenerations = new map<string, int>();

		s_mKeyGenerations.Set(houseId, LF_Utils.MaxInt(generation, 0));
	}

	//------------------------------------------------------------------------------------------------
	//! \return The house's current lock generation; 0 when it was never re-keyed.
	static int KeyGenerationOf(string houseId)
	{
		int generation;
		if (s_mKeyGenerations && s_mKeyGenerations.Find(houseId, generation))
			return generation;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The one rule for whether a key identifier opens a house's lock: the same house and, on the server, the
	//! house's current generation. A client that has not received the house's generation yet matches on the
	//! house alone (its prompt only; the server decides). Runs every frame from door actions, so no logging.
	static bool KeyOpens(string keyId, string houseId)
	{
		int generation;
		string houseOfKey = KeyBase(keyId, generation);
		if (!LF_VehicleLockComponent.IdentifiersMatch(houseOfKey, houseId))
			return false;

		int current;
		if (s_mKeyGenerations && s_mKeyGenerations.Find(houseId, current))
			return generation == current;

		if (!Replication.IsServer())
			return true;

		return generation == 0;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetKeyGenerations()
	{
		s_mKeyGenerations = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param user The character to search.
	//! \return True when the user holds a matching key anywhere in their inventory or in the
	//! left-hand gadget slot. Mirrors LF_VehicleLockComponent.UserHasValidKey so a key holder can
	//! open a locked door.
	bool UserHasValidKey(IEntity user)
	{
		if (!user)
			return false;

		CharacterControllerComponent characterController = LF_Component<CharacterControllerComponent>.Find(user);
		if (characterController && IsValidKey(characterController.GetAttachedGadgetAtLeftHandSlot()))
			return true;

		SCR_InventoryStorageManagerComponent inventoryManager = LF_Component<SCR_InventoryStorageManagerComponent>.Find(user);
		if (!inventoryManager)
			return false;

		array<IEntity> inventoryItems = {};
		inventoryManager.GetItems(inventoryItems);
		foreach (IEntity item : inventoryItems)
		{
			if (IsValidKey(item))
				return true;
		}

		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_LockComponent's key generations (LF_StaticReset finds it by reflection).
class LF_LockComponent_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_LockComponent";
	}

	override void Apply()
	{
		LF_LockComponent.ResetKeyGenerations();
	}
}
