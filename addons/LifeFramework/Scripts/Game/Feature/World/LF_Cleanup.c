//------------------------------------------------------------------------------------------------
//! World cleanup (#690): a server sweep that removes abandoned dropped items, vehicles and bodies.
//! Rules per kind come from the config service (Configs/World/LF_CleanupConfig.conf, then the
//! owner section "cleanup"): age since a player was last near, distance to the nearest player,
//! damage state and an exempt list. An owned vehicle (a saved vehicle record), a named mission
//! entity and anything registered with Exempt() is never touched. Each sweep logs what it removed.
//------------------------------------------------------------------------------------------------
enum LF_ECleanupKind
{
	NONE,
	ITEM,
	VEHICLE,
	BODY
}

//------------------------------------------------------------------------------------------------
//! One kind's rule.
[BaseContainerProps()]
class LF_CleanupRule
{
	[Attribute("", UIWidgets.EditBox, "Kind this rule is for: item, vehicle or body")]
	string m_sKind;

	[Attribute("1", UIWidgets.CheckBox, "Sweep this kind at all")]
	bool m_bEnabled;

	[Attribute("0", UIWidgets.Auto, "Seconds an entity must have gone without a player near it before it goes", params: "0 604800")]
	int m_iMaxAgeSeconds;

	[Attribute("0", UIWidgets.Auto, "Metres to the nearest player; a closer entity is kept and its age starts over", params: "0 100000")]
	int m_iMinPlayerDistance;

	[Attribute("100", UIWidgets.Auto, "Health percent at or below which an entity may go. 100 sweeps any damage state", params: "0 100")]
	int m_iMaxHealthPercent;

	[Attribute("", UIWidgets.Auto, "Prefab name parts that are never swept")]
	ref array<string> m_aExemptPrefabs;

	//------------------------------------------------------------------------------------------------
	static LF_CleanupRule Make(string kind, int maxAge, int minDistance, int maxHealth)
	{
		LF_CleanupRule rule = new LF_CleanupRule();
		rule.m_sKind = kind;
		rule.m_bEnabled = true;
		rule.m_iMaxAgeSeconds = maxAge;
		rule.m_iMinPlayerDistance = minDistance;
		rule.m_iMaxHealthPercent = maxHealth;
		return rule;
	}

	//------------------------------------------------------------------------------------------------
	//! The rule's verdict from measured facts. Empty string: the entity goes. Otherwise the reason
	//! it stays. Pure: no world.
	string Verdict(int ageSeconds, float playerDistance, int healthPercent, string prefab)
	{
		if (!m_bEnabled)
			return "kind off";

		if (m_aExemptPrefabs)
		{
			foreach (string part : m_aExemptPrefabs)
			{
				if (!part.IsEmpty() && prefab.Contains(part))
					return "exempt prefab";
			}
		}

		if (playerDistance < m_iMinPlayerDistance)
			return "player near";

		if (ageSeconds < m_iMaxAgeSeconds)
			return "too young";

		if (healthPercent > m_iMaxHealthPercent)
			return "damage state";

		return string.Empty;
	}
}

//------------------------------------------------------------------------------------------------
//! The cleanup config: Configs/World/LF_CleanupConfig.conf with the owner's cleanup section over it.
[BaseContainerProps(configRoot: true)]
class LF_CleanupConfig
{
	static const ResourceName CONFIG_PATH = "{4C8E2B7A91D35F60}Configs/World/LF_CleanupConfig.conf";
	static const string SECTION = "cleanup";

	static const int INTERVAL_MAX = 86400;	// lf-fixed: the schema limit, one day
	static const int AGE_MAX = 604800;	// lf-fixed: the schema limit, one week
	static const int DISTANCE_MAX = 100000;	// lf-fixed: the schema limit, metres
	static const int PERCENT_MAX = 100;	// lf-fixed: the schema limit

	[Attribute("300", UIWidgets.Auto, "Seconds between sweeps. 0 turns the sweep off", params: "0 86400")]
	int m_iSweepIntervalSeconds;

	[Attribute("", UIWidgets.Object, "One rule per kind")]
	ref array<ref LF_CleanupRule> m_aRules;

	protected static ref LF_CleanupConfig s_Config;
	protected static bool s_bLoadAttempted;

	//------------------------------------------------------------------------------------------------
	static LF_CleanupConfig Get()
	{
		if (s_bLoadAttempted)
			return s_Config;

		s_bLoadAttempted = true;
		Resource container = BaseContainerTools.LoadContainer(CONFIG_PATH);
		if (!container || !container.GetResource())
		{
			LF_Debug.Error(LF_Cleanup.FEATURE, string.Format("cleanup config does not resolve, nothing is swept: %1", CONFIG_PATH));
			return null;
		}

		s_Config = LF_CleanupConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(container.GetResource().ToBaseContainer()));
		if (!s_Config)
			LF_Debug.Error(LF_Cleanup.FEATURE, string.Format("cleanup config has an unexpected root class: %1", CONFIG_PATH));
		else
			s_Config.ApplyLayers();

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	static void Reload()
	{
		s_Config = null;
		s_bLoadAttempted = false;
	}

	//------------------------------------------------------------------------------------------------
	LF_CleanupRule Find(string kind)
	{
		if (!m_aRules)
			return null;

		foreach (LF_CleanupRule rule : m_aRules)
		{
			if (rule && rule.m_sKind == kind)
				return rule;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	void ApplyLayers()
	{
		LF_ConfigReader reader = LF_ConfigService.OpenOwnerSection(SECTION);
		if (!reader)
			return;

		ApplyOwner(reader);
		LF_Debug.Info(LF_ConfigService.FEATURE, string.Format("cleanup: owner config read %1 fields, rejected %2", reader.GetAppliedCount(), reader.GetRejectedCount()));
	}

	//------------------------------------------------------------------------------------------------
	//! rules is an object keyed by kind (item, vehicle, body).
	void ApplyOwner(notnull LF_ConfigReader reader)
	{
		array<string> ownerKeys = {"sweepIntervalSeconds", "rules"};
		reader.WarnUnknownKeys(ownerKeys);
		reader.ReadInt("sweepIntervalSeconds", m_iSweepIntervalSeconds, 0, INTERVAL_MAX);

		if (!m_aRules)
			m_aRules = new array<ref LF_CleanupRule>();

		int count = reader.BeginRecords("rules");
		for (int i = 0; i < count; i++)
		{
			string key = reader.GetRecordKey(i);
			if (!reader.BeginRecord(key))
				continue;

			if (key != "item" && key != "vehicle" && key != "body")
			{
				reader.RejectRecord("the key is not a kind the sweep knows: item, vehicle or body");
				reader.EndRecord();
				continue;
			}

			LF_CleanupRule rule = Find(key);
			if (!rule)
			{
				rule = LF_CleanupRule.Make(key, 0, 0, PERCENT_MAX);
				m_aRules.Insert(rule);
			}

			array<string> recordKeys = {"enabled", "maxAgeSeconds", "minPlayerDistance", "maxHealthPercent", "exemptPrefabs"};
			reader.WarnUnknownKeys(recordKeys);
			reader.ReadBool("enabled", rule.m_bEnabled);
			reader.ReadInt("maxAgeSeconds", rule.m_iMaxAgeSeconds, 0, AGE_MAX);
			reader.ReadInt("minPlayerDistance", rule.m_iMinPlayerDistance, 0, DISTANCE_MAX);
			reader.ReadInt("maxHealthPercent", rule.m_iMaxHealthPercent, 0, PERCENT_MAX);
			if (!rule.m_aExemptPrefabs)
				rule.m_aExemptPrefabs = new array<string>();
			reader.ReadStrings("exemptPrefabs", rule.m_aExemptPrefabs);
			reader.EndRecord();
		}

		if (count >= 0)
			reader.EndRecords();
	}
}

//------------------------------------------------------------------------------------------------
class LF_Cleanup
{
	static const string FEATURE = "Cleanup";
	//! What Consider did with one entity.
	static const int CONSIDER_SKIP = 0;
	static const int CONSIDER_KEPT = 1;
	static const int CONSIDER_REMOVED = 2;

	//! Script time one frame of the timed sweep may take before it stops and resumes next frame.
	static const int SLICE_BUDGET_MS = 2;	// lf-fixed: frame budget share, not gameplay

	protected static ref map<string, int> s_mLastNearMs;
	protected static ref set<string> s_mExempt;
	protected static bool s_bRunning;
	//! The timed sweep in progress, one slice a frame; null between sweeps.
	protected static ref LF_CleanupPass s_Pass;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mLastNearMs = null;
		s_mExempt = null;
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(SweepWorld);
			GetGame().GetCallqueue().Remove(SweepSlice);
		}
		s_bRunning = false;
		s_Pass = null;
		LF_CleanupConfig.Reload();
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Starts the periodic sweep from the game mode. Does nothing when the system is off or
	//! the interval is 0.
	static void Start()
	{
		if (!Replication.IsServer() || s_bRunning)
			return;

		if (!LF_Systems.IsEnabled("World"))
			return;

		LF_CleanupConfig config = LF_CleanupConfig.Get();
		if (!config || config.m_iSweepIntervalSeconds <= 0)
		{
			LF_Debug.Info(FEATURE, "sweep not started: no config or interval 0");
			return;
		}

		s_bRunning = true;
		GetGame().GetCallqueue().CallLater(SweepWorld, config.m_iSweepIntervalSeconds * 1000, true);
		LF_Debug.Info(FEATURE, string.Format("sweep started, every %1 s", config.m_iSweepIntervalSeconds));
	}

	//------------------------------------------------------------------------------------------------
	//! Mission code calls this for an entity the sweep must never remove.
	static void Exempt(IEntity entity)
	{
		if (!entity)
			return;

		if (!s_mExempt)
			s_mExempt = new set<string>();

		s_mExempt.Insert(entity.GetID().ToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Server, every m_iSweepIntervalSeconds: starts a sweep over the dynamic entities that runs one slice a
	//! frame (SLICE_BUDGET_MS each) until it has looked at all of them. The one-frame sweep cost 33 ms on
	//! Everon (22,000 entities) and grows with population.
	protected static void SweepWorld()
	{
		if (!LF_Systems.IsEnabled("World"))
			return;

		StartTimedPass();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: collects the candidates and starts the sliced sweep. A sweep still running is left to
	//! finish and this beat is skipped: two passes never run at once.
	//! \return False when a sweep was already running.
	static bool StartTimedPass()
	{
		if (s_Pass && !s_Pass.IsDone())
		{
			LF_Debug.Warn(FEATURE, string.Format("sweep still running (%1 of %2 looked at), this beat skipped", s_Pass.Next(), s_Pass.Count()));
			return false;
		}

		// The candidates are collected in slices too: the one-frame query plus copy cost 13 ms on Everon.
		int perfToken = LF_Perf.Begin();
		s_Pass = LF_CleanupPass.World(PlayerPositions(), System.GetTickCount());
		LF_Perf.End("Cleanup.begin", perfToken);
		GetGame().GetCallqueue().CallLater(SweepSlice, 0, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts the timed pass over the given entities without scheduling it (tests step it by hand).
	//! \return False when a timed pass is already running (one that has looked at everything does not count).
	static bool BeginTimedPass(notnull array<IEntity> entities, notnull array<vector> players, int nowMs)
	{
		if (s_Pass && !s_Pass.IsDone())
			return false;

		int perfToken = LF_Perf.Begin();
		s_Pass = new LF_CleanupPass(entities, players, nowMs);
		LF_Perf.End("Cleanup.begin", perfToken);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The timed pass in progress, or null.
	static LF_CleanupPass TimedPass()
	{
		return s_Pass;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, each frame while a timed sweep runs.
	protected static void SweepSlice()
	{
		if (!s_Pass)
		{
			GetGame().GetCallqueue().Remove(SweepSlice);
			return;
		}

		int perfToken = LF_Perf.Begin();
		bool done = s_Pass.Step(0, SLICE_BUDGET_MS);
		LF_Perf.End("Cleanup.slice", perfToken);
		if (!done)
			return;

		LF_Perf.Gauge("Cleanup.slicesPerSweep", s_Pass.Slices());
		LF_Perf.Gauge("Cleanup.entitiesPerSweep", s_Pass.Count());
		s_Pass = null;
		GetGame().GetCallqueue().Remove(SweepSlice);
	}

	//------------------------------------------------------------------------------------------------
	//! Positions of the players' controlled entities now.
	static array<vector> PlayerPositions()
	{
		array<vector> players = {};
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return players;

		array<int> ids = {};
		pm.GetPlayers(ids);
		foreach (int id : ids)
		{
			IEntity controlled = pm.GetPlayerControlledEntity(id);
			if (controlled)
				players.Insert(controlled.GetOrigin());
		}

		return players;
	}

	//------------------------------------------------------------------------------------------------
	//! What the sweep looks at. Every kind it removes (vehicle, body, loose item) is a dynamic entity, so
	//! the static world (trees, rocks, buildings: nearly all of Everon's ~295,000) is never collected;
	//! collecting it froze the server for 1.7 s each sweep (#5630).
	static array<IEntity> Candidates()
	{
		return LF_WorldResetScan.Dynamic();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one sweep over the given entities with the players' positions now, all in this frame.
	static int SweepWith(notnull array<IEntity> entities)
	{
		return Sweep(entities, PlayerPositions(), System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	//! One sweep over the given entities, all in this frame. players: player positions. nowMs: tick count.
	//! The same pass the timer runs in slices, stepped to the end at once.
	//! \return How many entities were removed. Logs each removal and one summary line.
	static int Sweep(notnull array<IEntity> entities, notnull array<vector> players, int nowMs)
	{
		LF_CleanupPass pass = new LF_CleanupPass(entities, players, nowMs);
		pass.Step(0, 0);
		return pass.Removed();
	}

	//------------------------------------------------------------------------------------------------
	//! The sweep's verdict on one entity, acted on: a doomed entity is removed here.
	//! \return CONSIDER_SKIP (not a kind with a rule), CONSIDER_KEPT or CONSIDER_REMOVED.
	static int Consider(notnull IEntity entity, notnull LF_CleanupConfig config, notnull array<vector> players, int nowMs, notnull set<string> shelf)
	{
		LF_ECleanupKind kind = KindOf(entity);
		if (kind == LF_ECleanupKind.NONE)
			return CONSIDER_SKIP;

		LF_CleanupRule rule = config.Find(KindName(kind));
		if (!rule)
			return CONSIDER_SKIP;

		if (!s_mLastNearMs)
			s_mLastNearMs = new map<string, int>();

		string stay = ProtectedReason(entity, shelf);
		if (stay.IsEmpty())
		{
			string key = entity.GetID().ToString();
			float distance = NearestPlayer(entity.GetOrigin(), players);
			if (!s_mLastNearMs.Contains(key) || distance < rule.m_iMinPlayerDistance)
				s_mLastNearMs.Set(key, nowMs);

			int ageSeconds = (nowMs - s_mLastNearMs.Get(key)) / 1000;
			stay = rule.Verdict(ageSeconds, distance, HealthPercent(entity), LF_Utils.GetPrefabName(entity));
		}

		if (!stay.IsEmpty())
			return CONSIDER_KEPT;

		LF_Debug.Info(FEATURE, string.Format("removed %1 %2 at %3", KindName(kind), entity.GetPrefabData().GetPrefabName(), entity.GetOrigin()));
		s_mLastNearMs.Remove(entity.GetID().ToString());
		SCR_EntityHelper.DeleteEntityAndChildren(entity);
		return CONSIDER_REMOVED;
	}

	//------------------------------------------------------------------------------------------------
	//! Why an entity is never swept whatever the rule says, or an empty string.
	//! shelf: the ids of every store's display copies (LF_StoreComponent.CollectShelfIds).
	static string ProtectedReason(IEntity entity, notnull set<string> shelf)
	{
		if (s_mExempt && s_mExempt.Contains(entity.GetID().ToString()))
			return "registered exempt";

		if (shelf.Contains(entity.GetID().ToString()))
			return "store shelf display";

		if (!entity.GetName().IsEmpty())
			return "named mission entity";

		if (entity.IsInherited(Vehicle) && LF_VehicleOwnership.IsOwnedEntity(entity))
			return "owned vehicle";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static LF_ECleanupKind KindOf(IEntity entity)
	{
		if (!entity || !entity.GetPrefabData())
			return LF_ECleanupKind.NONE;

		if (entity.IsInherited(Vehicle))
			return LF_ECleanupKind.VEHICLE;

		if (entity.IsInherited(ChimeraCharacter))
		{
			if (!LF_StorageSnapshot.IsAlive(entity) && !IsPlayerBody(entity))
				return LF_ECleanupKind.BODY;

			return LF_ECleanupKind.NONE;
		}

		InventoryItemComponent item = InventoryItemComponent.Cast(entity.FindComponent(InventoryItemComponent));
		if (item && !item.GetParentSlot() && !entity.GetParent())
			return LF_ECleanupKind.ITEM;

		return LF_ECleanupKind.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsPlayerBody(IEntity character)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		return pm && pm.GetPlayerIdFromControlledEntity(character) > 0;
	}

	//------------------------------------------------------------------------------------------------
	static string KindName(LF_ECleanupKind kind)
	{
		if (kind == LF_ECleanupKind.ITEM)
			return "item";
		if (kind == LF_ECleanupKind.VEHICLE)
			return "vehicle";
		if (kind == LF_ECleanupKind.BODY)
			return "body";

		return "none";
	}

	//------------------------------------------------------------------------------------------------
	static float NearestPlayer(vector origin, notnull array<vector> players)
	{
		float best = float.MAX;
		foreach (vector p : players)
			best = Math.Min(best, vector.Distance(origin, p));

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Health 0..100; full when the entity has no damage manager (nothing to compare).
	static int HealthPercent(IEntity entity)
	{
		DamageManagerComponent damage = DamageManagerComponent.Cast(entity.FindComponent(DamageManagerComponent));
		if (!damage)
			return LF_CleanupConfig.PERCENT_MAX;

		return Math.Round(damage.GetHealthScaled() * LF_CleanupConfig.PERCENT_MAX);
	}
}

//------------------------------------------------------------------------------------------------
//! One cleanup sweep over a fixed list of entities, run in slices. It keeps entity ids, not entities:
//! each is looked up again when its turn comes, so one deleted while the pass runs is skipped. The
//! players' positions, the clock and the store shelf ids are taken once, when the pass starts, as the
//! one-frame sweep did; an entity is judged and, if doomed, removed in the same slice.
class LF_CleanupPass
{
	//! Entities between two looks at the clock.
	static const int CLOCK_EVERY = 16;	// lf-fixed: loop granularity, not gameplay

	protected ref array<EntityID> m_aIds = {};
	protected ref array<vector> m_aPlayers = {};
	protected ref set<string> m_Shelf = new set<string>();
	protected int m_iNowMs;
	protected int m_iNext;
	protected int m_iRemoved;
	protected int m_iKept;
	protected int m_iSlices;
	protected bool m_bLogged;

	//! The world pass collects in TILES x TILES columns over the world's bounds, a few a frame.
	static const int TILES = 16;	// lf-fixed: collection granularity, not gameplay

	//! Next tile to collect; TILES * TILES when collection is over (or there was none to do).
	protected int m_iTile = TILES * TILES;
	protected vector m_vMins;
	protected float m_fTileX;
	protected float m_fTileZ;
	protected float m_fMinY;
	protected float m_fMaxY;

	//------------------------------------------------------------------------------------------------
	//! A pass over the given entities (tests, the one-frame Sweep).
	void LF_CleanupPass(notnull array<IEntity> entities, notnull array<vector> players, int nowMs)
	{
		foreach (IEntity entity : entities)
		{
			if (entity)
				m_aIds.Insert(entity.GetID());
		}

		m_aPlayers.Copy(players);
		m_iNowMs = nowMs;

		// Goods a store owns on its shelves are displays, not litter (#4819).
		foreach (string storeKey, LF_StoreComponent store : LF_Stores.Stores())
			store.CollectShelfIds(m_Shelf);
	}

	//------------------------------------------------------------------------------------------------
	//! A pass over every dynamic entity of the world (what LF_Cleanup.Candidates finds), collected a
	//! few tiles a frame by CollectStep before any is judged.
	static LF_CleanupPass World(notnull array<vector> players, int nowMs)
	{
		array<IEntity> none = {};
		LF_CleanupPass pass = new LF_CleanupPass(none, players, nowMs);
		pass.StartCollect();
		return pass;
	}

	//------------------------------------------------------------------------------------------------
	//! The same space LF_WorldResetScan.Query covers (the world box grown to its bounding sphere), cut
	//! into tiles. Each entity a tile query finds is kept by one tile only: the tile its origin falls in,
	//! an origin outside the grid counting for the nearest edge tile.
	protected void StartCollect()
	{
		BaseWorld world;
		if (GetGame())
			world = GetGame().GetWorld();

		if (!world)
			return;

		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		vector centre = (mins + maxs) * 0.5;
		float radius = vector.Distance(mins, maxs) * 0.5 + 100;
		m_vMins = Vector(centre[0] - radius, 0, centre[2] - radius);
		m_fTileX = radius * 2 / TILES;
		m_fTileZ = radius * 2 / TILES;
		m_fMinY = centre[1] - radius;
		m_fMaxY = centre[1] + radius;
		m_iTile = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool IsCollecting()
	{
		return m_iTile < TILES * TILES;
	}

	//------------------------------------------------------------------------------------------------
	//! Collects tiles until budgetMs have passed (0: no budget) or maxTiles are done (0: no cap); one tile at least.
	//! \return True when collection is over.
	bool CollectStep(int budgetMs, int maxTiles = 0)
	{
		BaseWorld world;
		if (GetGame())
			world = GetGame().GetWorld();

		if (!world)
			m_iTile = TILES * TILES;

		int start = System.GetTickCount();
		int done;
		while (IsCollecting())
		{
			if (budgetMs > 0 && done > 0 && System.GetTickCount(start) >= budgetMs)
				break;

			if (maxTiles > 0 && done >= maxTiles)
				break;

			int column = m_iTile % TILES;
			int row = m_iTile / TILES;
			vector lo = Vector(m_vMins[0] + column * m_fTileX, m_fMinY, m_vMins[2] + row * m_fTileZ);
			vector hi = Vector(lo[0] + m_fTileX, m_fMaxY, lo[2] + m_fTileZ);
			world.QueryEntitiesByAABB(lo, hi, CollectInTile, null, EQueryEntitiesFlags.DYNAMIC);
			m_iTile++;
			done++;
		}

		return !IsCollecting();
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectInTile(IEntity entity)
	{
		if (!entity)
			return true;

		vector origin = entity.GetOrigin();
		int column = Math.ClampInt(Math.Floor((origin[0] - m_vMins[0]) / m_fTileX), 0, TILES - 1);
		int row = Math.ClampInt(Math.Floor((origin[2] - m_vMins[2]) / m_fTileZ), 0, TILES - 1);
		if (row * TILES + column == m_iTile)
			m_aIds.Insert(entity.GetID());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The ids collected or given so far (tests).
	array<EntityID> Ids()
	{
		return m_aIds;
	}

	//------------------------------------------------------------------------------------------------
	//! One slice: collection first (a world pass), then at most maxEntities (0: no cap), stopping once
	//! budgetMs of script time have passed (0: no budget). A slice always does some work, so every pass
	//! ends.
	//! \return True when the pass has looked at every entity (the summary line is logged then).
	bool Step(int maxEntities, int budgetMs)
	{
		if (IsCollecting())
		{
			m_iSlices++;
			CollectStep(budgetMs);
			return false;
		}

		if (IsDone())
			return Finish();

		LF_CleanupConfig config = LF_CleanupConfig.Get();
		BaseWorld world;
		if (GetGame())
			world = GetGame().GetWorld();

		if (!config || !world)
		{
			m_iNext = m_aIds.Count();
			return Finish();
		}

		m_iSlices++;
		int start = System.GetTickCount();
		int looked;
		while (m_iNext < m_aIds.Count())
		{
			if (maxEntities > 0 && looked >= maxEntities)
				break;

			if (budgetMs > 0 && looked > 0 && looked % CLOCK_EVERY == 0 && System.GetTickCount(start) >= budgetMs)
				break;

			IEntity entity = world.FindEntityByID(m_aIds[m_iNext]);
			m_iNext++;
			looked++;
			if (!entity)
				continue;

			int verdict = LF_Cleanup.Consider(entity, config, m_aPlayers, m_iNowMs, m_Shelf);
			if (verdict == LF_Cleanup.CONSIDER_REMOVED)
				m_iRemoved++;
			else if (verdict == LF_Cleanup.CONSIDER_KEPT)
				m_iKept++;
		}

		if (IsDone())
			return Finish();

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Finish()
	{
		if (!m_bLogged && m_iRemoved > 0)
			LF_Debug.Info(LF_Cleanup.FEATURE, string.Format("sweep removed %1, kept %2", m_iRemoved, m_iKept));

		m_bLogged = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDone()
	{
		return !IsCollecting() && m_iNext >= m_aIds.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Entities in the pass.
	int Count()
	{
		return m_aIds.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Entities looked at so far.
	int Next()
	{
		return m_iNext;
	}

	//------------------------------------------------------------------------------------------------
	int Removed()
	{
		return m_iRemoved;
	}

	//------------------------------------------------------------------------------------------------
	int Kept()
	{
		return m_iKept;
	}

	//------------------------------------------------------------------------------------------------
	int Slices()
	{
		return m_iSlices;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Cleanup's statics (LF_StaticReset finds it by reflection).
class LF_Cleanup_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Cleanup";
	}

	override void Apply()
	{
		LF_Cleanup.ResetStatics();
	}
}
