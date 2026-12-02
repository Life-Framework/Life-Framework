//------------------------------------------------------------------------------------------------
//! Inventory manager of a hideout stash. The items in the stash are real entities in its
//! storage; this manager is the server-side gate on them. Only members of the organization
//! that owns the hideout take an item out (HandleAccessValidation, which the engine runs on a
//! client's inventory request) or put one in (LF_HideoutStashStorageComponent.CanStoreItem).
//! Everyone else is refused and the refusal is logged. The door's lock state does not matter: a breached door does not open the stash.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Hideouts", description: "Inventory manager of a hideout stash. Only members of the owning organization move items in or out.")]
class LF_HideoutStashStorageManagerComponentClass : ScriptedInventoryStorageManagerComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_HideoutStashStorageManagerComponent : ScriptedInventoryStorageManagerComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Hideout id. Empty binds the stash to the nearest hideout base door within 30 m (#5528), else the organization hideout. Members of the organization that owns it use the stash.")]
	protected string m_sHideoutId;

	//! How far a stash with no hideout id looks for the base door of its hideout (#5528). Hideouts
	//! stand kilometres apart; a stash stands inside its building, a few metres from the door.
	static const float DOOR_REACH_M = 30; // lf-fixed: a binding radius for placed stashes, not a gameplay knob; a stash that needs another sets m_sHideoutId

	//! The hideout id found from the nearest base door; kept once found (a door never moves).
	protected string m_sBoundHideoutId;

	//------------------------------------------------------------------------------------------------
	//! Returns the stash entity of a hideout that an organization owns, else the first stash, else
	//! null. With a character id, a stash that character may use comes first (#5528), so a gang
	//! reaches its own hideout's stash and not another's. Stashes are found through the placed
	//! persistent storages (server only).
	static IEntity FindOwnedStash(string characterId = "")
	{
		array<IEntity> placed = {};
		LF_PersistentStorageComponent.GetPlaced(placed);
		IEntity first = null;
		IEntity held = null;
		foreach (IEntity entity : placed)
		{
			LF_HideoutStashStorageManagerComponent stash = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(entity);
			if (!stash)
				continue;

			if (!first)
				first = entity;

			string hideoutId = stash.GetHideoutId();
			if (!characterId.IsEmpty() && LF_Hideout.AllowsStash(characterId, hideoutId, false))
				return entity;

			if (!held && !LF_Hideout.GetOwner(hideoutId).IsEmpty())
				held = entity;
		}

		if (held)
			return held;

		return first;
	}

	//------------------------------------------------------------------------------------------------
	//! The hideout this stash belongs to: its own attribute, else the nearest base door's hideout
	//! within DOOR_REACH_M, else the organization hideout (a stash placed with no door near it).
	string GetHideoutId()
	{
		if (!m_sHideoutId.IsEmpty())
			return m_sHideoutId;

		if (m_sBoundHideoutId.IsEmpty())
			m_sBoundHideoutId = NearestDoorHideoutId(GetOwner(), DOOR_REACH_M);

		if (!m_sBoundHideoutId.IsEmpty())
			return m_sBoundHideoutId;

		return LF_Hideout.OrgHideoutId();
	}

	//------------------------------------------------------------------------------------------------
	//! The hideout id of the base door nearest to entity within reach metres, or "" (none registered
	//! yet, or all too far). Base doors register through LF_Hideout.MarkBaseDoor on the server.
	static string NearestDoorHideoutId(IEntity entity, float reach)
	{
		if (!entity)
			return "";

		array<string> ids = {};
		LF_Hideout.BaseSiteIds(ids);
		vector at = entity.GetOrigin();
		float best = reach * reach;
		string found = "";
		foreach (string hideoutId : ids)
		{
			IEntity door = LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, hideoutId);
			if (!door)
				continue;

			float distSq = vector.DistanceSq(at, door.GetOrigin());
			if (distSq > best)
				continue;

			best = distSq;
			found = hideoutId;
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: ties a stash spawned at runtime to its hideout (a placed one has the id from its layer).
	//! The stash's contents are saved under its LF_PersistentStorageComponent key (`hideout:<id>`).
	void SetHideoutId(string hideoutId)
	{
		if (!Replication.IsServer() || hideoutId.IsEmpty())
			return;

		m_sHideoutId = hideoutId;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether this character entity may use the stash.
	bool AllowsUser(IEntity user, bool report)
	{
		return LF_Hideout.AllowsStash(LF_Hideout.CharacterIdOf(user), GetHideoutId(), report);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether another manager (a player's inventory) may take items out of this stash.
	bool AllowsAccessFrom(InventoryStorageManagerComponent instigatorManager)
	{
		if (!instigatorManager || instigatorManager == this)
			return true;

		return AllowsUser(instigatorManager.GetOwner(), true);
	}

	//------------------------------------------------------------------------------------------------
	//! The engine asks this when a client's inventory request moves or removes an item the stash
	//! holds. The client has no organization data, so only the server decides.
	override protected bool HandleAccessValidation(InventoryStorageManagerComponent instigatorManager, IEntity item, EInventoryManagerOperation operation)
	{
		if (!Replication.IsServer() || AllowsAccessFrom(instigatorManager))
			return true;

		LF_Debug.Warn("Hideout", string.Format("stash %1 kept %2: the taker is not a member", GetHideoutId(), LF_Utils.GetPrefabName(item)));
		return false;
	}
}
