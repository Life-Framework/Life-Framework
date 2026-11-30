// LF_Watcher.c - the watchdog farmer who calls in a clearing (#5289, crime C4). A farmer resident near a
// leaf clearing who sees a player plant, water or harvest an illegal crop within 30 m phones it in: the
// on-duty police get a lead that names the clearing's area (the nearest settlement, never a place name or
// the exact spot), at most once per clearing per 30 minutes. A player out of his sight, or beyond 30 m, is
// not reported, and a legal crop is never reported.
// Server only, nothing persisted. A placed character carries LF_WatcherComponent, which registers it; the
// plant, water and harvest paths in LF_Plants call OnAct.

//------------------------------------------------------------------------------------------------
class LF_Watcher
{
	static const string FEATURE = "Residents";
	//! How far a watcher sees a crop being tended, metres.
	static const float SIGHT_M = 30;
	//! One lead per clearing in this many seconds (30 minutes).
	// lf-fixed: the card fixes one lead per clearing per 30 minutes, same as LF_ChainTrace.LEAD_COOLDOWN_S
	static const float LEAD_COOLDOWN_S = 1800;
	//! The LF_Places kind of a hidden leaf clearing (the pack registers it).
	static const string CLEARING_KIND = "LeafClearing";
	//! A clearing counts as the watcher's own within this many metres of him.
	static const float CLEARING_NEAR_M = 150;
	//! Eye height of a standing character, metres.
	static const float EYE_HEIGHT_M = 1.6;
	static const string LEAD_KEY = "#LF-Watcher_Lead";
	static const string CALLER = "watcher";

	protected static ref array<EntityID> s_aWatchers;
	protected static ref map<string, float> s_mLast;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aWatchers = null;
		s_mLast = null;
	}

	//------------------------------------------------------------------------------------------------
	//! A character becomes a watcher (idempotent).
	static void Register(IEntity watcher)
	{
		if (!watcher)
			return;

		if (!s_aWatchers)
			s_aWatchers = {};

		EntityID id = watcher.GetID();
		if (s_aWatchers.Find(id) >= 0)
			return;

		s_aWatchers.Insert(id);
		LF_Debug.Info(FEATURE, string.Format("watcher %1 posted", id));
	}

	//------------------------------------------------------------------------------------------------
	static void Unregister(IEntity watcher)
	{
		if (!watcher || !s_aWatchers)
			return;

		int at = s_aWatchers.Find(watcher.GetID());
		if (at >= 0)
			s_aWatchers.Remove(at);
	}

	//------------------------------------------------------------------------------------------------
	//! How many watchers are posted.
	static int Count()
	{
		if (!s_aWatchers)
			return 0;

		return s_aWatchers.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a watcher notices an act: the actor is inside SIGHT_M and nothing solid lies between.
	static bool Sees(float distanceM, bool lineClear)
	{
		return lineClear && distanceM <= SIGHT_M;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a lead for the clearing is due at nowSeconds (never reported, or the cooldown has run).
	protected static bool LeadDue(string clearingKey, float nowSeconds)
	{
		if (!s_mLast)
			s_mLast = new map<string, float>();

		if (s_mLast.Contains(clearingKey) && nowSeconds - s_mLast.Get(clearingKey) < LEAD_COOLDOWN_S)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The clearing a watcher guards: the nearest LeafClearing place within CLEARING_NEAR_M of him, as the
	//! key its entity gives and its position; with no place near, the watcher's own post.
	protected static string ClearingOf(notnull IEntity watcher, out vector origin)
	{
		origin = watcher.GetOrigin();
		array<IEntity> places = {};
		LF_Places.FindAll(CLEARING_KIND, places);
		float best = CLEARING_NEAR_M;
		string key = "post:" + watcher.GetID().ToString();
		foreach (IEntity place : places)
		{
			float d = vector.Distance(place.GetOrigin(), watcher.GetOrigin());
			if (d > best)
				continue;

			best = d;
			origin = place.GetOrigin();
			key = "clearing:" + place.GetID().ToString();
		}

		return key;
	}

	//------------------------------------------------------------------------------------------------
	//! True when nothing solid lies between the watcher's eyes and the actor's torso: the first thing the
	//! line hits is the actor (or something it carries).
	protected static bool HasLine(notnull IEntity watcher, notnull IEntity actor)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return false;

		TraceParam trace = new TraceParam();
		trace.Start = watcher.GetOrigin() + Vector(0, EYE_HEIGHT_M, 0);
		trace.End = actor.GetOrigin() + "0 1 0";
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.Exclude = watcher;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		float fraction = GetGame().GetWorld().TraceMove(trace, null);
		if (fraction >= 1)
			return true;

		IEntity hit = trace.TraceEnt;
		while (hit)
		{
			if (hit == actor)
				return true;

			hit = hit.GetParent();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The area a lead names: the nearest settlement of the clearing, never a place name or a spot.
	static string AreaOf(vector clearingOrigin)
	{
		string area = LF_NamedPlaces.NearestSettlement(clearingOrigin);
		if (area.IsEmpty())
			area = "#LF-Watcher_AreaUnknown";

		return area;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a character tended a crop. When it is illegal and a watcher sees it, one police lead is filed
	//! per clearing per LEAD_COOLDOWN_S.
	//! \param nowSeconds World seconds (OnAct passes the live clock; tests pass their own).
	//! \return How many leads were filed (0 or 1: the first watcher who sees it files, the rest share its clearing).
	static int Observe(IEntity actor, bool illegalCrop, float nowSeconds)
	{
		if (!illegalCrop || !actor || !Replication.IsServer() || !s_aWatchers)
			return 0;

		foreach (EntityID id : s_aWatchers)
		{
			IEntity watcher = GetGame().GetWorld().FindEntityByID(id);
			if (!watcher || watcher == actor)
				continue;

			float distance = vector.Distance(watcher.GetOrigin(), actor.GetOrigin());
			if (distance > SIGHT_M)
				continue;

			if (!Sees(distance, HasLine(watcher, actor)))
				continue;

			vector clearingOrigin;
			string key = ClearingOf(watcher, clearingOrigin);
			if (!LeadDue(key, nowSeconds))
				continue;

			s_mLast.Set(key, nowSeconds);
			string area = AreaOf(clearingOrigin);
			// A tip with no position: police learn the area, not the spot, and no caller is named (#4606).
			LF_ServiceCalls.Place(CALLER, "police", area, LEAD_KEY, vector.Zero, null, true);
			LF_Debug.Info(FEATURE, string.Format("watcher %1 saw an illegal crop tended at %2 m and called in '%3'", id, Math.Round(distance), area));
			return 1;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the plant, water and harvest paths report an act on a plant here.
	static void OnAct(IEntity actor, bool illegalCrop)
	{
		if (!illegalCrop || !s_aWatchers || !GetGame() || !GetGame().GetWorld())
			return;

		Observe(actor, true, GetGame().GetWorld().GetWorldTime() / 1000);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Watcher's statics (LF_StaticReset finds it by reflection).
class LF_Watcher_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Watcher";
	}

	override void Apply()
	{
		LF_Watcher.ResetStatics();
	}
}
