//------------------------------------------------------------------------------------------------
//! Harness name `LockDoor_<EntityName>` (stand, use): a door of the building a house marker locked, found through the
//! lock registry (the marker's building, or a door's own LF_LockComponent), not by prefab name, so a proof reaches the
//! building's doors instead of whatever door stands nearest the marker (#5318). Each candidate is logged with whether an
//! open place's marker keeps the building open (then no door of it is held shut).
class LF_LockDoorHarness
{
	static const string PREFIX = "LockDoor_";
	//! Metres around the named entity the search looks (a marker stands a few metres from its door).
	static const float REACH_M = 12; // lf-fixed: a harness search cap

	protected static vector s_vFrom;
	protected static IEntity s_pAnchor;
	protected static IEntity s_pFound;
	protected static float s_fBest;

	//------------------------------------------------------------------------------------------------
	//! The lockable door nearest the named entity, or null when the name is not `LockDoor_<name>`, the named entity is
	//! not in the world, or no door with a lock stands within REACH_M of it.
	static IEntity Named(string entityName)
	{
		if (!entityName.StartsWith(PREFIX) || !GetGame().GetWorld())
			return null;

		string inner = entityName.Substring(PREFIX.Length(), entityName.Length() - PREFIX.Length());
		IEntity anchor = GetGame().GetWorld().FindEntityByName(inner);
		if (!anchor)
		{
			LF_Debug.Error("AgentHarness", "lockdoor: " + inner + " is not in the world");
			return null;
		}

		s_vFrom = anchor.GetOrigin();
		s_pAnchor = anchor;
		s_pFound = null;
		s_fBest = REACH_M + 1;
		GetGame().GetWorld().QueryEntitiesBySphere(s_vFrom, REACH_M, Visit, null, EQueryEntitiesFlags.ALL);
		IEntity found = s_pFound;
		s_pFound = null;
		s_pAnchor = null;
		if (!found)
			LF_Debug.Error("AgentHarness", string.Format("lockdoor: no gated door within %1 m of %2", REACH_M, inner));

		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Visit(IEntity entity)
	{
		if (!entity || !LF_Component<BaseDoorComponent>.Find(entity))
			return true;

		// A door the lock gates: it carries its own lock with a house id, or it stands in the building the named lock marker
		// locked (the marker's own building, not the house next door).
		LF_LockComponent doorLock = LF_Component<LF_LockComponent>.Find(entity);
		bool ownLock = doorLock && !doorLock.GetHouseIdentifier().IsEmpty();
		bool inBuilding = LF_BuildingLocks.MarkerHoldsDoor(s_pAnchor, entity);
		float distance = vector.Distance(entity.GetOrigin(), s_vFrom);
		LF_Debug.Log("AgentHarness", string.Format("lockdoor candidate %1 at %2 m: own lock %3, in the marker's building %4, reason '%5', kept open %6", LF_Utils.GetPrefabName(entity), distance, ownLock, inBuilding, LF_BuildingLocks.ReasonFor(entity), LF_BuildingLocks.KeptOpenAbove(entity)));
		if (!ownLock && !inBuilding)
			return true;

		if (distance < s_fBest)
		{
			s_fBest = distance;
			s_pFound = entity;
		}

		return true;
	}
}
