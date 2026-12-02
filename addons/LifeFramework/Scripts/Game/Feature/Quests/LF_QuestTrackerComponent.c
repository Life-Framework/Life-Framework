// LF_QuestTrackerComponent.c - per-player quest state on the character.
//
// Wraps the pure LF_QuestTracker and owns everything world-facing:
//   - server-side accept/turn-in with prerequisite and reward logic,
//   - an authoritative collect recount at turn-in (never trusts a client count),
//   - per-character FRAME tick for timed expiry and area-entry detection,
//   - quest-log pushes to the owning client (RpcDo_Log) and result hints.
// All state changes flow through LF_Debug.Log("Quests", ...).

[ComponentEditorProps(category: "LifeFramework/Feature/Quests", description: "Per-player quest tracker attached to the character")]
class LF_QuestTrackerComponentClass : ScriptComponentClass
{
}

class LF_QuestTrackerComponent : ScriptComponent
{
	protected ref LF_QuestTracker m_Tracker = new LF_QuestTracker();
	//! Set for the length of one ConverseSpoken call: story slips are collected here.
	protected ref array<string> m_aSpoken;
	protected ref map<string, bool> m_mInsideAreas = new map<string, bool>();
	protected float m_fTickAccumulator;
	protected string m_sClientLogCache;
	protected int m_iLogPushes;
	//! Test fixtures only: a stand-in player uid for a body no player controls (SetUidForTests).
	protected string m_sTestUid;

	protected ref ScriptInvoker m_OnLogReceived;

	//! Reentrancy guard: a turn-in inside SettleChain settles again at its end.
	protected bool m_bSettling;
	// lf-fixed: loop guard against a runaway turn-in chain, not a balance value
	static const int MAX_CHAIN_PASSES = 16;
	static const string HANDOVER_SOUND = "SOUND_PICK_UP";

	//! How long a chain step's errand or the giver's turn-in line stays up: long enough to read.
	static const float STORY_SECONDS = 12.0;
	//! The "you received" slip: under STORY_SECONDS so a conversation never swallows it.
	static const float RECEIVED_SECONDS = 10.0; // lf-fixed: reading time of one slip, under STORY_SECONDS
	static const int GREET_DELAY_MS = 5000;

	//! How close (meters) a reader must stand to a sign for its read to count. The Read action
	//! shows within a few meters; the extra room covers stepping back while the card is open.
	static const float SIGN_READ_RADIUS = 6.0;

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!Replication.IsServer())
			return;

		m_fTickAccumulator += timeSlice;
		if (m_fTickAccumulator < 0.5)
			return;
		m_fTickAccumulator = 0;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		float now = GetGame().GetWorld().GetWorldTime() / 1000.0;

		TickTimedQuests(now);
		CheckAreas(manager, owner);
		RefreshFrameMask();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the timed check runs only while this body holds a quest that can expire or fire an
	//! area (ACTIVE or COMPLETED). Every other body, with no quest or only turned-in ones, does no
	//! frame work and allocates nothing. Called wherever a quest starts or ends (#2537).
	protected void RefreshFrameMask()
	{
		if (!Replication.IsServer() || !GetOwner())
			return;

		bool live = false;
		foreach (string questId, LF_QuestState state : m_Tracker.GetStates())
		{
			if (state.GetStatus() == LF_EQuestStatus.ACTIVE || state.GetStatus() == LF_EQuestStatus.COMPLETED)
			{
				live = true;
				break;
			}
		}

		bool ticking = (GetEventMask() & EntityEvent.FRAME) != 0;
		if (live && !ticking)
		{
			m_fTickAccumulator = 0;
			SetEventMask(GetOwner(), EntityEvent.FRAME);
		}
		else if (!live && ticking)
		{
			ClearEventMask(GetOwner(), EntityEvent.FRAME);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether the timed check is running on this body (a test reads it; no gameplay use).
	bool IsTicking()
	{
		return (GetEventMask() & EntityEvent.FRAME) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Expire timed quests, notifying and pushing the log once per expiry.
	protected void TickTimedQuests(float now)
	{
		map<string, int> before = new map<string, int>();
		foreach (string questId, LF_QuestState state : m_Tracker.GetStates())
			before.Set(questId, state.GetStatusValue());

		m_Tracker.Tick(now);

		bool anyExpired = false;
		foreach (string questId, LF_QuestState state : m_Tracker.GetStates())
		{
			int prior;
			if (!before.Find(questId, prior))
				continue;
			if (prior == LF_EQuestStatus.ACTIVE && state.GetStatus() == LF_EQuestStatus.FAILED)
			{
				anyExpired = true;
				LF_Debug.Log("Quests", string.Format("quest=%1 expired", questId));
				Notify("#LF-Quest_Expired", "#LF-Quest_Title");
			}
		}
		if (anyExpired)
			PushLog();
	}

	//------------------------------------------------------------------------------------------------
	//! Fires AREA_ENTER once per entry (edge detection): progress must not grow
	//! while the player simply stands inside the area.
	protected void CheckAreas(LF_QuestManager manager, IEntity owner)
	{
		if (!manager || !owner)
			return;

		map<string, ref LF_QuestDefinition> defs = manager.GetDefinitions();
		vector playerPos = owner.GetOrigin();

		foreach (string questId, LF_QuestState state : m_Tracker.GetStates())
		{
			if (state.GetStatus() != LF_EQuestStatus.ACTIVE && state.GetStatus() != LF_EQuestStatus.COMPLETED)
				continue;

			LF_QuestDefinition def = defs.Get(questId);
			if (!def)
				continue;

			for (int i = 0; i < def.GetObjectiveCount(); i++)
			{
				LF_QuestObjective objective = def.GetObjective(i);
				if (!objective || objective.m_eType != LF_EQuestEventType.AREA_ENTER || objective.m_fRadius <= 0)
					continue;

				string key = questId + "#" + i.ToString();
				bool inside = vector.Distance(playerPos, objective.m_vPosition) <= objective.m_fRadius;

				bool wasInside = false;
				if (!m_mInsideAreas.Find(key, wasInside))
				{
					m_mInsideAreas.Set(key, inside);
					if (inside)
						manager.ReportArea(owner, objective.m_sFilter);
					continue;
				}

				if (inside && !wasInside)
				{
					m_mInsideAreas.Set(key, true);
					manager.ReportArea(owner, objective.m_sFilter);
				}
				else if (!inside)
				{
					m_mInsideAreas.Set(key, false);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Recompute every collect objective from the player's actual inventory
	//! (server-generated, authoritative) and push the log if anything changed.
	//! Called on menu open (live display) and before turn-in (completion gate).
	void RecountCollect()
	{
		if (!Replication.IsServer())
			return;
		LF_QuestManager.GetInstance().ReportCollect(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! Server-side accept: prerequisite snapshot, fail-safe guards, notification.
	//! \param chained True for a chain step accepted on its own: the player hears the next
	//! errand (the step's description) instead of the generic "accepted" hint.
	bool AcceptQuest(string questId, bool chained = false, bool quiet = false)
	{
		if (!Replication.IsServer())
			return false;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		LF_QuestDefinition def = manager.GetDefinition(questId);
		if (!def)
		{
			LF_Debug.Warn("Quests", string.Format("accept rejected quest=%1 (unknown id)", questId));
			Notify("#LF-Quest_Rejected", "#LF-Quest_Title");
			return false;
		}

		// Fail-safe: a quest with no objectives is a misconfiguration and must not be accepted.
		if (!def.HasObjectives())
		{
			LF_Debug.Error("Quests", string.Format("accept rejected quest=%1 (no objectives, misconfigured)", questId));
			return false;
		}

		LF_QuestOwnerStanding standing = new LF_QuestOwnerStanding(GetOwner(), manager);
		float now = GetGame().GetWorld().GetWorldTime() / 1000.0;

		if (!m_Tracker.Accept(def, standing.LevelFor(def), standing.JobType(), standing.FactionKey(), now, m_Tracker.GetCompletedQuestIds()))
		{
			LF_Debug.Log("Quests", string.Format("accept rejected quest=%1 (prerequisites or cooldown)", questId));
			Notify("#LF-Quest_Rejected", "#LF-Quest_Title");
			return false;
		}

		RefreshFrameMask();

		// A step that hands over a car puts it in the garage as it starts (once per character).
		if (!def.m_sStartVehiclePrefab.IsEmpty())
			LF_StarterVehicle.Grant(GetOwner(), OwnerUid(), def);

		if (quiet)
		{
			LF_Debug.Log("Quests", string.Format("accepted quest=%1 (in conversation)", questId));
		}
		else if (chained)
		{
			LF_Debug.Log("Quests", string.Format("accepted quest=%1 (chain step)", questId));
			// The next step's errand replaces the last step's note (only the current step shows).
			Notify(def.m_sDescriptionKey, def.m_sTitleKey, STORY_SECONDS, LF_NotificationManagerComponent.SLOT_STEP);
		}
		else
		{
			LF_Debug.Log("Quests", string.Format("accepted quest=%1", questId));
			Notify("#LF-Quest_Accepted", "#LF-Quest_Title");
		}

		PushLog();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, at spawn: a player who has not been handed their ID card yet hears where to get it
	//! (the card quest's description), once the HUD is up. Everyone else hears nothing.
	void GreetNewcomer()
	{
		if (!Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(DoGreetNewcomer, GREET_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure rule: the first-hours greeting toast is for a free character; a prisoner who is serving
	//! time (cell or Correctional Center) hears nothing about the clerk.
	static bool GreetAllowed(string uid)
	{
		return !LF_Jail.IsServing(uid);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(DoGreetNewcomer);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void DoGreetNewcomer()
	{
		// First, so a character mid-quest is guided to their step again (rejoin, respawn).
		RefreshGuide();

		// A serving prisoner cannot walk to the clerk: no "New in town" toast until the term is done (#5938).
		if (!GreetAllowed(OwnerUid()))
		{
			LF_Debug.Log("Quests", string.Format("newcomer greeting held back for %1 (serving a sentence)", OwnerUid()));
			return;
		}

		foreach (string questId, LF_QuestDefinition def : LF_QuestManager.GetInstance().GetDefinitions())
		{
			if (!def || !def.m_bRewardIdCard)
				continue;
			if (m_Tracker.GetStatus(questId) != LF_EQuestStatus.AVAILABLE)
				continue;

			LF_Debug.Log("Quests", string.Format("newcomer pointed at quest=%1", questId));
			Notify(def.m_sDescriptionKey, def.m_sTitleKey, STORY_SECONDS);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: puts this character's current guided step on their screen and map (LF_ArrivalGuide), or
	//! clears the marks when none is left. A spawn, a rejoin mid-quest, every turn-in and the welcome
	//! guide's "Set waypoint" button call it. Returns the quest id guided to, "" when no mark stands.
	string RefreshGuide()
	{
		if (!Replication.IsServer() || !GetOwner())
			return string.Empty;

		return LF_ArrivalGuide.Refresh(OwnerUid(), GetOwner().GetOrigin(), GetTurnedInQuestIds());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: moves a chain along. Completed auto turn-in steps are turned in where the player
	//! stands, and auto-accept steps whose previous quest is turned in start. Runs after every
	//! event, turn-in, and restore; a restored mid-chain player gets the next step back.
	//! \return How many steps this call turned in or accepted.
	int SettleChain()
	{
		if (!Replication.IsServer() || m_bSettling)
			return 0;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		map<string, ref LF_QuestDefinition> defs = manager.GetDefinitions();
		m_bSettling = true;

		int moved = 0;
		array<string> questIds = {};
		// Each pass can open the next step; a chain longer than this is a misconfiguration loop.
		for (int pass = 0; pass < MAX_CHAIN_PASSES; pass++)
		{
			int before = moved;

			m_Tracker.CollectAutoTurnIns(defs, questIds);
			foreach (string turnInId : questIds)
			{
				if (TurnInQuest(turnInId))
					moved++;
			}

			m_Tracker.CollectAutoAccepts(defs, questIds);
			foreach (string acceptId : questIds)
			{
				if (AcceptQuest(acceptId, true))
					moved++;
			}

			if (moved == before)
				break;
		}

		m_bSettling = false;
		return moved;
	}

	//------------------------------------------------------------------------------------------------
	//! Server-side turn-in: authoritative collect recount, then reward.
	bool TurnInQuest(string questId)
	{
		if (!Replication.IsServer())
			return false;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		LF_QuestDefinition def = manager.GetDefinition(questId);
		if (!def)
			return false;

		LF_QuestState state = m_Tracker.GetState(questId);
		if (!state || state.GetStatus() != LF_EQuestStatus.COMPLETED)
		{
			LF_Debug.Log("Quests", string.Format("turn-in rejected quest=%1 (not completable)", questId));
			Notify("#LF-Quest_NotComplete", "#LF-Quest_Title");
			return false;
		}

		// Authoritative recount: the completion must hold against the live inventory.
		manager.ReportCollect(GetOwner());
		state = m_Tracker.GetState(questId);
		if (!state || state.GetStatus() != LF_EQuestStatus.COMPLETED)
		{
			LF_Debug.Log("Quests", string.Format("turn-in rejected quest=%1 (collect items no longer held)", questId));
			Notify("#LF-Quest_MissingItems", "#LF-Quest_Title");
			return false;
		}

		// The turn-in is saved against the player's uid: no uid, no turn-in (it would pay and then be
		// forgotten at the next respawn, so the quest would come back and pay again).
		string uid = OwnerUid();
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Quests", string.Format("turn-in refused quest=%1 (no player uid behind the body, it could not be saved)", questId));
			Notify("#LF-Quest_Rejected", "#LF-Quest_Title");
			return false;
		}

		// A reward that has to go into the pockets needs pockets: refuse before anything is taken.
		if (!CanReceiveReward(def))
		{
			Notify("#LF-Quest_Rejected", "#LF-Quest_Title");
			return false;
		}

		// Collect objectives hand the items over: take them before paying, all or nothing.
		if (!TakeCollectedItems(def))
		{
			Notify("#LF-Quest_MissingItems", "#LF-Quest_Title");
			return false;
		}

		// Record first, pay last: a script error inside GrantReward must leave the quest turned in
		// (and remembered), never completed and payable a second time.
		m_Tracker.TurnIn(questId, GetGame().GetWorld().GetWorldTime() / 1000.0);
		LF_Progression.NoteTurnedIn(uid, questId);
		LF_QuestDoneLog.Note(questId, GetGame().GetWorld().GetWorldTime() / 1000.0);	// an event condition waits on it (#3784)
		RefreshFrameMask();
		GrantReward(def);
		GrantStanding(def, uid);
		// The step is done: the waypoint and the map mark move to the next one, or clear.
		RefreshGuide();

		int rewardItems = 0;
		if (def.m_aRewardItems)
			rewardItems = def.m_aRewardItems.Count();
		LF_Debug.Log("Quests", string.Format("turned in quest=%1 reward=money:%2 xp:%3 items:%4 idcard:%5", questId, def.m_iRewardMoney, def.m_fRewardXp, rewardItems, def.m_bRewardIdCard));

		// A chain step turned in on its own stays quiet; the next step's errand is the news.
		// A chain step's closing card takes the step slot, so it replaces the step's own card instead of
		// standing beside it, and carries the next step's title (TurnInTitle).
		if (!def.m_sTurnInKey.IsEmpty())
		{
			string turnInSlot;
			if (def.m_bAutoTurnIn)
				turnInSlot = LF_NotificationManagerComponent.SLOT_STEP;

			Notify(def.m_sTurnInKey, def.TurnInTitle(), STORY_SECONDS, turnInSlot);
		}

		// What was handed over, as a slip the player can read after the talk (review A13).
		if (!def.m_sReceivedKey.IsEmpty())
			LF_Utils.NotifyEntity(GetOwner(), def.m_sReceivedKey, def.m_sTitleKey, RECEIVED_SECONDS, LF_MoneyFormat.FormatMoney(def.m_iRewardMoney));
		else if (!def.m_bAutoTurnIn)
			Notify("#LF-Quest_TurnedIn", "#LF-Quest_Title");

		PushLog();
		SettleChain();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes every COLLECT_REPORT objective's target amount from the player. Checks all
	//! amounts first, then removes; a short removal puts back what was taken and refuses.
	//! \return True when every collected item was handed over (or the quest collects nothing).
	protected bool TakeCollectedItems(LF_QuestDefinition def)
	{
		map<string, int> needed = new map<string, int>();
		array<string> kept = {};
		for (int i = 0; i < def.GetObjectiveCount(); i++)
		{
			LF_QuestObjective objective = def.GetObjective(i);
			if (!objective || objective.m_eType != LF_EQuestEventType.COLLECT_REPORT)
				continue;
			if (objective.m_sFilter.IsEmpty() || objective.m_iTarget <= 0)
				continue;

			needed.Set(objective.m_sFilter, needed.Get(objective.m_sFilter) + objective.m_iTarget);
			if (objective.m_bKeepOnTurnIn)
				kept.Insert(objective.m_sFilter);
		}

		if (needed.IsEmpty())
			return true;

		IEntity owner = GetOwner();
		if (!owner)
		{
			LF_Debug.Error("Quests", string.Format("turn-in refused quest=%1 (no owner to take items from)", def.m_sQuestId));
			return false;
		}

		foreach (string prefab, int amount : needed)
		{
			int held = LF_InventoryUtils.GetAmount(owner, prefab);
			if (held < amount)
			{
				LF_Debug.Warn("Quests", string.Format("turn-in refused quest=%1 (holds %2 of %3 %4)", def.m_sQuestId, held, amount, prefab));
				return false;
			}
		}

		map<string, int> taken = new map<string, int>();
		foreach (string prefab, int amount : needed)
		{
			// A show-it step: held, checked above, and left in the bag.
			if (kept.Find(prefab) != -1)
				continue;

			int removed = LF_InventoryUtils.RemoveAmount(owner, prefab, amount);
			taken.Set(prefab, removed);
			if (removed >= amount)
				continue;

			foreach (string takenPrefab, int takenAmount : taken)
			{
				if (takenAmount > 0)
					LF_InventoryUtils.AddAmount(owner, takenPrefab, takenAmount, true);
			}

			LF_Debug.Error("Quests", string.Format("turn-in refused quest=%1 (removed %2 of %3 %4, items returned)", def.m_sQuestId, removed, amount, prefab));
			return false;
		}

		LF_Debug.Log("Quests", string.Format("turn-in took collected items for quest=%1", def.m_sQuestId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The job a quest's level gate reads and its reward XP goes to; CIVILIAN when none.
	static string JobOf(notnull LF_QuestDefinition def)
	{
		if (def.m_sJob.IsEmpty())
			return LF_JobLevels.JOB_CIVILIAN;

		return def.m_sJob;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The items the quest hands over: its own, then the welcome gift a pack gives it
	//! (LF_WelcomeGiftTable).
	protected array<ResourceName> RewardItemsOf(LF_QuestDefinition def)
	{
		array<ResourceName> giftItems = {};
		if (def.m_aRewardItems)
			giftItems.Copy(def.m_aRewardItems);
		LF_WelcomeGiftTable.ItemsOf(def.m_sQuestId, giftItems);
		return giftItems;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether this character can take the quest's reward items. A body with no inventory
	//! manager would lose them without a word, so the turn-in is refused instead.
	protected bool CanReceiveReward(LF_QuestDefinition def)
	{
		array<ResourceName> items = RewardItemsOf(def);
		if (items.IsEmpty())
			return true;

		if (LF_Component<SCR_InventoryStorageManagerComponent>.Find(GetOwner()))
			return true;

		LF_Debug.Error("Quests", string.Format("turn-in refused quest=%1 (the reward items have no inventory to go into)", def.m_sQuestId));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The standing a turn-in earns (#3768): each reputation award action the quest names, paid once.
	//! An action with no row is logged by LF_Reputation.Award and skipped; one bad row never stops the rest.
	protected void GrantStanding(LF_QuestDefinition def, string uid)
	{
		if (!def.m_aTurnInAwards)
			return;

		foreach (string action : def.m_aTurnInAwards)
		{
			if (!action.IsEmpty())
				LF_Reputation.Award(uid, action);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GrantReward(LF_QuestDefinition def)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		if (def.m_iRewardMoney > 0)
			LF_MoneyUtils.GiveCash(owner, def.m_iRewardMoney, "quest-reward");

		if (def.m_bRewardIdCard)
			LF_QuestRewards.HandIdCard(owner, LF_QuestRewards.AccountOf(owner));

		// A giver hands the reward over: the player hears it land in their pockets.
		// The quest's own items, then the welcome gift a pack gives it (LF_WelcomeGiftTable).
		array<ResourceName> giftItems = RewardItemsOf(def);

		if (def.m_iRewardMoney > 0 || def.m_bRewardIdCard || !giftItems.IsEmpty())
			LF_PlayerInteraction.PlayHandoverSound(owner, HANDOVER_SOUND);

		if (def.m_fRewardXp > 0)
			LF_JobLevels.AddXp(OwnerUid(), JobOf(def), Math.Round(def.m_fRewardXp), "quest " + def.m_sQuestId);

		if (!giftItems.IsEmpty())
		{
			SCR_InventoryStorageManagerComponent inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(owner);
			if (!inventory)
			{
				LF_Debug.Error("Quests", string.Format("reward items of quest=%1 lost: the player has no inventory", def.m_sQuestId));
				return;
			}

			EntitySpawnParams spawnParams();
			spawnParams.Transform[3] = owner.GetOrigin();

			foreach (ResourceName prefab : giftItems)
			{
				if (prefab.IsEmpty())
					continue;

				IEntity item = GetGame().SpawnEntityPrefabEx(prefab, false, null, spawnParams);
				if (!item)
				{
					LF_Debug.Error("Quests", string.Format("reward item failed to spawn: %1", prefab));
					continue;
				}

				if (!inventory.TryInsertItem(item))
				{
					LF_Debug.Warn("Quests", string.Format("reward item dropped near player (inventory full): %1", prefab));
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The player uid this character's turn-ins are saved under; empty when no player controls it.
	protected string OwnerUid()
	{
		if (!m_sTestUid.IsEmpty())
			return m_sTestUid;

		return LF_Utils.GetPlayerUID(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! Test fixtures only: a body no player controls has no uid, so its turn-ins are refused. A
	//! fixture gives it a stand-in here, as a film actor has one (LF_FilmIdentity).
	void SetUidForTests(string uid)
	{
		m_sTestUid = uid;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether this character has turned the quest in.
	bool HasTurnedIn(string questId)
	{
		return m_Tracker.HasTurnedIn(questId);
	}

	//------------------------------------------------------------------------------------------------
	//! \return World second the quest was turned in (the restore second after a restart), -1 when it is not turned in.
	float GetTurnedInAt(string questId)
	{
		LF_QuestState state = m_Tracker.GetState(questId);
		if (!state || state.GetStatus() != LF_EQuestStatus.TURNED_IN)
			return -1;

		return state.GetLastTurnedInAt();
	}

	//------------------------------------------------------------------------------------------------
	//! \return Quest ids this character has turned in.
	array<string> GetTurnedInQuestIds()
	{
		return m_Tracker.GetCompletedQuestIds();
	}

	//------------------------------------------------------------------------------------------------
	//! Persistence seam (LF_Progression): marks saved turn-ins on a fresh character. A quest id
	//! no giver defines any more is kept (its giver may come back) and logged.
	//! \return How many quests this call marked turned in.
	int RestoreTurnedIn(notnull array<string> questIds)
	{
		LF_QuestManager manager = LF_QuestManager.GetInstance();
		float now = 0;
		if (GetGame().GetWorld())
			now = GetGame().GetWorld().GetWorldTime() / 1000.0;

		int restored = 0;
		foreach (string questId : questIds)
		{
			if (!m_Tracker.RestoreTurnedIn(questId, now))
				continue;

			restored++;
			if (manager && !manager.GetDefinition(questId))
				LF_Debug.Warn("Quests", string.Format("restored turn-in for quest=%1 that no giver defines", questId));
		}

		if (restored > 0)
		{
			LF_Debug.Log("Quests", string.Format("restored %1 turned-in quest(s)", restored));
			PushLog();
			// Only turn-ins persist: a player who left mid-chain gets the next step back.
			SettleChain();
		}

		return restored;
	}

	//------------------------------------------------------------------------------------------------
	//! Push the current quest log to the owning client (server only).
	void PushLog()
	{
		if (!Replication.IsServer())
			return;
		m_iLogPushes++;
		Rpc(RpcDo_Log, LF_QuestLogFormat.Encode(m_Tracker.GetStates()));
	}

	//------------------------------------------------------------------------------------------------
	//! How many times the log was pushed (a test reads it; no gameplay use).
	int GetLogPushes()
	{
		return m_iLogPushes;
	}

	//------------------------------------------------------------------------------------------------
	//! Client cache read by the quest menu.
	string GetClientLogCache()
	{
		return m_sClientLogCache;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnLogReceived()
	{
		if (!m_OnLogReceived)
			m_OnLogReceived = new ScriptInvoker();
		return m_OnLogReceived;
	}

	//------------------------------------------------------------------------------------------------
	LF_QuestTracker GetTracker()
	{
		return m_Tracker;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: counts one client ask against the player's QUEST bucket (a refusal is logged, not toasted).
	protected bool Admit(string request)
	{
		return LF_RateLimit.AllowCharacter(GetOwner(), LF_ERequestKind.QUEST, request, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a dead or downed body does not talk, read or hand in.
	protected bool IsLiving(string verb)
	{
		if (LF_Utils.IsAliveState(GetOwner()))
			return true;

		LF_Debug.Warn("Quests", string.Format("%1 refused (the character is not alive)", verb));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Client asks the server to (re)report the giver interaction, recount
	//! collect objectives and push the fresh log - the open of a giver menu is
	//! what completes TALK objectives.
	void AskOpenGiver(string giverId)
	{
		if (Replication.IsServer())
		{
			RequestOpenGiver(giverId);
			return;
		}

		Rpc(RpcAsk_OpenGiver, giverId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_OpenGiver(string giverId)
	{
		if (!Admit("quest giver open"))
			return;

		RequestOpenGiver(giverId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a client opened a giver menu. The giver must be registered and within
	//! LF_QuestManager.GIVER_RADIUS, or a client could complete TALK objectives anywhere.
	//! \return True when the talk was reported.
	bool RequestOpenGiver(string giverId)
	{
		if (!Replication.IsServer())
			return false;

		if (!IsLiving("open giver"))
			return false;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		if (!manager.IsNearGiver(GetOwner(), giverId))
		{
			LF_Debug.Warn("Quests", string.Format("open giver refused giver=%1 (unknown or not within %2 m)", giverId, LF_QuestManager.GIVER_RADIUS));
			return false;
		}

		manager.ReportTalk(GetOwner(), giverId);
		manager.ReportCollect(GetOwner());
		PushLog();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: true when the caller stands at the giver that offers questId. Logs the refusal.
	protected bool IsAtQuestGiver(string questId, string verb)
	{
		if (!IsLiving(verb))
			return false;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		string giverId = manager.GetGiverOfQuest(questId);
		if (manager.IsNearGiver(GetOwner(), giverId))
			return true;

		LF_Debug.Warn("Quests", string.Format("%1 refused quest=%2 (giver '%3' unknown or not within %4 m)", verb, questId, giverId, LF_QuestManager.GIVER_RADIUS));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void AskAccept(string questId)
	{
		if (Replication.IsServer())
		{
			RequestAccept(questId);
			return;
		}

		Rpc(RpcAsk_Accept, questId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Accept(string questId)
	{
		if (!Admit("quest accept"))
			return;

		RequestAccept(questId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: client-requested accept. Requires the quest's giver within reach.
	//! \return True when the quest is ACTIVE afterwards.
	bool RequestAccept(string questId)
	{
		if (!Replication.IsServer())
			return false;

		if (!IsAtQuestGiver(questId, "accept"))
			return false;

		if (!AcceptQuest(questId))
			return false;

		// The player is talking to the giver right now: a "talk to me" objective counts at once,
		// instead of asking them to close the menu and open it again.
		LF_QuestManager.GetInstance().ReportTalk(GetOwner(), LF_QuestManager.GetInstance().GetGiverOfQuest(questId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the local player talks to a converse giver (the town clerk).
	void AskConverse(string giverId)
	{
		if (Replication.IsServer())
		{
			RequestConverse(giverId);
			return;
		}

		Rpc(RpcAsk_Converse, giverId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Converse(string giverId)
	{
		if (!Admit("quest converse"))
			return;

		RequestConverse(giverId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one conversation with a converse giver in reach. The talk counts, every quest of
	//! this giver that is done is handed in (rewards change hands), and the giver's next quest is
	//! taken on and counts the same talk. With nothing to hand over, the giver repeats the running
	//! errand, or says their idle line.
	//! \return True when the conversation turned in or accepted anything.
	bool RequestConverse(string giverId)
	{
		if (!Replication.IsServer())
			return false;

		if (!IsLiving("talk"))
			return false;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		LF_QuestGiverComponent giver = manager.GetGiver(giverId);
		if (!giver || !giver.GetQuests() || !manager.IsNearGiver(GetOwner(), giverId))
		{
			LF_Debug.Warn("Quests", string.Format("talk refused giver=%1 (unknown or not within %2 m)", giverId, LF_QuestManager.GIVER_RADIUS));
			return false;
		}

		manager.ReportTalk(GetOwner(), giverId);

		// What the player holds counts as they talk (a collect quest is checked at the giver, as the quest
		// menu does when it opens), and a chain step that this settles is taken (#3768).
		manager.ReportCollect(GetOwner());
		SettleChain();

		bool acted = false;
		// Each pass hands in, then takes on at most one new quest whose talk may finish it at once.
		for (int pass = 0; pass < MAX_CHAIN_PASSES; pass++)
		{
			bool moved = false;
			foreach (LF_QuestDefinition def : giver.GetQuests())
			{
				if (def && m_Tracker.GetStatus(def.m_sQuestId) == LF_EQuestStatus.COMPLETED && TurnInQuest(def.m_sQuestId))
					moved = true;
			}

			if (!moved)
			{
				LF_QuestDefinition next = NextOffer(giver);
				if (next && AcceptQuest(next.m_sQuestId, true, IsTalkOnly(next, giver.GetGiverId())))
				{
					manager.ReportTalk(GetOwner(), giverId);
					manager.ReportCollect(GetOwner());
					moved = true;
				}
			}

			if (!moved)
				break;

			acted = true;
		}

		if (acted)
		{
			LF_Debug.Log("Quests", string.Format("talked with giver=%1", giverId));
			return true;
		}

		// Nothing changed hands: repeat the errand that is running, else the idle line.
		foreach (LF_QuestDefinition running : giver.GetQuests())
		{
			if (running && m_Tracker.GetStatus(running.m_sQuestId) == LF_EQuestStatus.ACTIVE)
			{
				Notify(running.m_sDescriptionKey, running.m_sTitleKey, STORY_SECONDS);
				return false;
			}
		}

		if (!giver.GetIdleKey().IsEmpty())
			Notify(giver.GetIdleKey(), giver.GetDisplayName(), STORY_SECONDS);

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: RequestConverse for a conversation scene (LF_DialogueHook_QuestConverse). The
	//! giver's story lines (hand-in, the next errand, the idle line) go into `spoken` as their
	//! keys, in order, instead of being shown as slips. Everything else is the same talk.
	bool ConverseSpoken(string giverId, notnull array<string> spoken)
	{
		m_aSpoken = spoken;
		bool acted = RequestConverse(giverId);
		m_aSpoken = null;
		return acted;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the quest asks only for a talk with this giver: taken on and done in one breath,
	//! so its errand text is not worth a toast.
	protected bool IsTalkOnly(LF_QuestDefinition def, string giverId)
	{
		for (int i = 0; i < def.GetObjectiveCount(); i++)
		{
			LF_QuestObjective objective = def.GetObjective(i);
			if (!objective || objective.m_eType != LF_EQuestEventType.TALK || objective.m_sFilter != giverId)
				return false;
		}

		return def.HasObjectives();
	}

	//------------------------------------------------------------------------------------------------
	//! The first quest this giver lists to this player that the player can take on now.
	protected LF_QuestDefinition NextOffer(LF_QuestGiverComponent giver)
	{
		float now = GetGame().GetWorld().GetWorldTime() / 1000.0;
		LF_QuestOwnerStanding standing = new LF_QuestOwnerStanding(GetOwner(), LF_QuestManager.GetInstance());
		return m_Tracker.NextOffer(giver.GetQuests(), standing, now);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the local player read a sign. The server checks the sign stands beside them and
	//! reports the SIGNAL "sign.read:<id>".
	void AskSignRead(string signId)
	{
		if (Replication.IsServer())
		{
			RequestSignRead(signId);
			return;
		}

		Rpc(RpcAsk_SignRead, signId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SignRead(string signId)
	{
		if (!Admit("sign read"))
			return;

		RequestSignRead(signId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a client says its player read signId. Counted only when a sign with that id
	//! stands within SIGN_READ_RADIUS, or a client could read the town board from anywhere.
	//! \return True when the read was reported.
	bool RequestSignRead(string signId)
	{
		if (!Replication.IsServer())
			return false;

		if (!IsLiving("sign read"))
			return false;

		if (!LF_QuestSignals.IsSignNear(GetOwner(), signId, SIGN_READ_RADIUS))
		{
			LF_Debug.Warn("Quests", string.Format("sign read refused sign=%1 (no such sign within %2 m)", signId, SIGN_READ_RADIUS));
			return false;
		}

		LF_QuestManager.GetInstance().ReportSignal(GetOwner(), LF_QuestSignals.SignRead(signId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void AskTurnIn(string questId)
	{
		if (Replication.IsServer())
		{
			RequestTurnIn(questId);
			return;
		}

		Rpc(RpcAsk_TurnIn, questId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_TurnIn(string questId)
	{
		if (!Admit("quest turn-in"))
			return;

		RequestTurnIn(questId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: client-requested turn-in. Requires the quest's giver within reach.
	//! \return True when the quest is TURNED_IN afterwards.
	bool RequestTurnIn(string questId)
	{
		if (!Replication.IsServer())
			return false;

		if (!IsAtQuestGiver(questId, "turn-in"))
			return false;

		return TurnInQuest(questId);
	}

	//------------------------------------------------------------------------------------------------
	void AskRequestLog()
	{
		// A listen host is the server: its own RPC never reaches its handler, so call it directly.
		if (Replication.IsServer())
		{
			RpcAsk_RequestLog();
			return;
		}

		Rpc(RpcAsk_RequestLog);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RequestLog()
	{
		if (!Admit("quest log"))
			return;

		PushLog();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Log(string serialized)
	{
		m_sClientLogCache = serialized;
		if (m_OnLogReceived)
			m_OnLogReceived.Invoke(serialized);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a toast for the owning player (EL notification toast, the same path as job pay).
	protected void Notify(string message, string title, float duration = 4.0, string slot = "")
	{
		if (!Replication.IsServer())
			return;

		// In a conversation the giver speaks its story lines; they are not also shown as slips.
		if (m_aSpoken && duration >= STORY_SECONDS)
		{
			m_aSpoken.Insert(message);
			return;
		}

		LF_Utils.NotifyEntity(GetOwner(), message, title, duration, "", slot);
	}
}
