//------------------------------------------------------------------------------------------------
//! Server-side save orchestration: the "what triggers a save" half of persistence.
//!
//! The serializers bound in Configs/Systems/Persistence/LifeFramework.conf write the
//! account, bank, survival and quantity data; this component makes those writes actually
//! happen on a schedule and on demand, observes the engine's shutdown save, and exposes
//! an honest save-finished signal. Attached to the game-mode entity (GameMode_Roleplay.et).
//!
//! TWO ENGINE LAYERS SIT BEHIND THIS, do not conflate them:
//!  1. SCR_PersistenceSystem - server-only world system that tracks instances and
//!     serializes them. Configured by LifeFramework.conf, registered by
//!     LifeFrameworkSystems.conf (referenced from the mission header). Has no global
//!     save; its Save() takes one instance.
//!  2. SaveGameManager - the engine singleton that owns save POINTS (create / list /
//!     load / delete). Every save request in this component goes through it.
//!
//! SAVE TYPES. ESaveGameType is a BITMASK, not an ordinal: membership is tested with
//! (type & X) != 0, never ==. The autosave overwrite selection lives in LF_SaveSelection
//! (pure, tested) so that lesson is owned by a test.
//!
//! AUTOSAVE BOUNDING. GetSaves() returns every save for the mission across all
//! playthroughs. The autosave overwrites the latest AUTO save of the CURRENT
//! playthrough, else creates one, so a fresh campaign never scribbles over the previous
//! one.
//!
//! SHUTDOWN SAVE IS ENGINE-OWNED. The engine requests the SHUTDOWN save point
//! itself on graceful exit (main menu / dedicated-server shutdown); the
//! SaveGameManager rejects manual save requests made from OnGameEnd because the
//! persistence system is already tearing down by then. This component only
//! marks the session as ending and reports the engine's save result through
//! OnAfterSave, plus a fail-safe error when the session ends without one.
//!
//! FAIL-SAFE. Every gate failure logs an LF_Debug message under the "Persistence"
//! feature and rejects that one request. A client, a Workbench editor world, or a
//! misconfigured server gets a greppable line, never a VME.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "EveronLife/Persistence", description: "Server-side save orchestration over SCR_PersistenceSystem and SaveGameManager.")]
class LF_PersistenceManagerComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_PersistenceManagerComponent : ScriptComponent
{
	[Attribute(defvalue: "1", desc: "Periodically save the campaign while it is running (server only).", category: "Auto-Save")]
	protected bool m_bEnableAutosave;

	[Attribute(defvalue: "600", desc: "Seconds between autosaves.", category: "Auto-Save")]
	protected float m_fAutosaveInterval;

	//! The vanilla persistence world system. Null on clients, and null on the server when
	//! the SCR_PersistenceSystem entry is missing from the systems config.
	protected SCR_PersistenceSystem m_PersistenceSystem;

	//! The game mode this component orchestrates for, for the OnGameStart / OnGameEnd
	//! invokers. Null before the game mode is available or after teardown.
	protected SCR_BaseGameMode m_GameMode;

	//! True once the repeating autosave timer has been scheduled (at most once per world).
	protected bool m_bAutosaveScheduled;

	//! True once the game mode reported its game started, so the shutdown save skips a
	//! session that never ran.
	protected bool m_bGameStarted;

	//! True once the session end has been processed. The engine can raise OnGameEnd
	//! twice per session (dedicated-server shutdown); the second pass must not repeat
	//! the once-only bookkeeping.
	protected bool m_bShutdownSaveRequested;

	//! True from OnGameEnd until a SHUTDOWN save result arrives through OnAfterSave
	//! or the persistence system shuts down. Drives the fail-safe error.
	protected bool m_bSessionEnding;

	//! True once a SHUTDOWN save result (any outcome) was reported this session.
	protected bool m_bShutdownSaveObserved;

	//! Cached answer to "does a save point exist for this mission?". Seeded by an async
	//! GetSaves() scan in OnPostInit and kept current by OnAfterSave, which fires for
	//! engine-initiated saves too. Between OnPostInit and the scan callback this is the
	//! boot-time default false.
	protected bool m_bHasSaveGame;

	//! True once m_bHasSaveGame reflects a real answer rather than the boot default.
	protected bool m_bSaveCacheSeeded;

	//! True between a save request made through this component and its completion callback.
	protected bool m_bSaveInProgress;

	//! LF_Perf token of the save point in flight (-1 none).
	protected int m_iPerfSaveToken = -1;

	//! True from LoadLatestSave() until the request has been handed to the engine or given
	//! up. A successful load transitions the game state, which tears this component down.
	protected bool m_bLoadInProgress;

	//! Why the last load request could not proceed. Empty while one is in flight.
	protected string m_sLastLoadDiagnostic;

	//! True from ReapplyLatestSaveData() until the persistence system reports its last result.
	protected bool m_bReapplyInProgress;

	//! Why the last re-application did not complete cleanly. Empty after a successful one.
	protected string m_sLastReapplyDiagnostic;

	//! How many save points requested through this component have completed successfully
	//! since the world loaded. The only honest "did MY save land?" answer, because
	//! IsSaveInProgress() cannot distinguish finished from never-started.
	protected int m_iCompletedSaves;

	//! How many instance re-applications have completed with OK since the world loaded.
	protected int m_iCompletedReapplies;

	//! Fired with (bool success) when a save requested through this component completes.
	protected ref ScriptInvoker m_OnSaveFinished = new ScriptInvoker();

	//! Why PassesSaveGates last said no. Empty after a request that passed.
	protected string m_sLastSaveRejection;

	//! True while engine saving is off because this component turned it off for a damaged load
	//! (#980, #2489). Only then does a clean load turn it back on.
	protected bool m_bSavingOffForDamage;

	//! True when OnGameEnd found the load damaged: the missing SHUTDOWN save is on purpose.
	protected bool m_bShutdownSaveRefused;

	//! The save point the engine created last, whose same-second elders are being removed (#5211).
	//! Only the newest save's second matters to -loadSessionSave, so a later save replaces it.
	protected SaveGame m_NewestSave;

	//! True once this component listens to SaveGameManager.OnSaveCreated.
	protected bool m_bSaveCreatedConnected;

	//------------------------------------------------------------------------------------------------
	//! \return Invoker fired with (bool success) when a save requested through this
	//!         component ends. The honest save signal.
	ScriptInvoker GetOnSaveFinished()
	{
		return m_OnSaveFinished;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when a save point exists for the current mission (cached).
	bool HasSaveGame()
	{
		return m_bHasSaveGame;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True once HasSaveGame() is a real answer and no longer the boot default.
	bool IsSaveCacheSeeded()
	{
		return m_bSaveCacheSeeded;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True from OnGameEnd on: a save written now is the session's SHUTDOWN save.
	bool IsSessionEnding()
	{
		return m_bSessionEnding;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while a save requested through this component is still in flight.
	bool IsSaveInProgress()
	{
		return m_bSaveInProgress;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Count of save points requested through this component that completed
	//!         successfully in this world. Read it before requesting a save and wait for
	//!         it to increase to know YOUR save landed.
	int GetCompletedSaveCount()
	{
		return m_iCompletedSaves;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Why the last save request was refused, the logged line. Empty when the last one passed.
	string GetLastSaveRejection()
	{
		return m_sLastSaveRejection;
	}

	//------------------------------------------------------------------------------------------------
	//! Turns engine saving off while the last load is damaged, and back on once a clean load cleared it.
	//! Saves that skip this component (the Game Master save, the engine's SHUTDOWN save) go straight
	//! to the SaveGameManager, so only SetSavingAllowed(false) stops them.
	//! \param[in] load Which load this follows, for the log line.
	void SyncSavingWithLoadDamage(string load)
	{
		SaveGameManager saves = GetGame().GetSaveGameManager();
		if (!saves)
			return;

		if (LF_PersistenceComponentSerializer.IsLoadDamaged())
		{
			if (!saves.IsSavingAllowed())
				return;

			saves.SetSavingAllowed(false);
			m_bSavingOffForDamage = true;
			LF_Debug.Error("Persistence", string.Format("saving disabled for this session: %1 was damaged, so no save point (autosave, manual, admin or the engine's shutdown save) overwrites the save on disk (tools/cli host restore, docs/ops/game-updates.md)", load));
			return;
		}

		if (!m_bSavingOffForDamage)
			return;

		saves.SetSavingAllowed(true);
		m_bSavingOffForDamage = false;
		LF_Debug.Info("Persistence", string.Format("saving enabled again: %1 was clean", load));
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while a load requested through LoadLatestSave() is still in flight.
	bool IsLoadInProgress()
	{
		return m_bLoadInProgress;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Why the last LoadLatestSave() could not proceed. Empty when a request is in
	//!         flight or none was made.
	string GetLastLoadDiagnostic()
	{
		return m_sLastLoadDiagnostic;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while a re-application requested through ReapplyLatestSaveData() is in flight.
	bool IsReapplyInProgress()
	{
		return m_bReapplyInProgress;
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many instance re-applications have completed with OK in this world.
	int GetCompletedReapplyCount()
	{
		return m_iCompletedReapplies;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Why the last re-application did not complete cleanly. Non-empty exactly when
	//!         the most recent attempt failed and says how.
	string GetLastReapplyDiagnostic()
	{
		return m_sLastReapplyDiagnostic;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when THIS session was launched from a save point, as opposed to "some
	//!         save exists on disk". HasSaveGame() is deliberately not that signal: a save
	//!         can exist while the server started a brand new playthrough.
	bool IsPlayingLoadedSave()
	{
		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
			return false;

		return manager.GetActiveSave() != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The live vanilla persistence system, or null when this machine has none.
	SCR_PersistenceSystem GetPersistenceSystem()
	{
		return m_PersistenceSystem;
	}

	//------------------------------------------------------------------------------------------------
	override event void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!Replication.IsServer())
		{
			LF_Debug.Info("Persistence", "manager inactive: not the authority (clients cannot write saves)");
			return;
		}

		m_GameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (m_GameMode)
		{
			m_GameMode.GetOnGameStart().Insert(OnGameModeStart);
			m_GameMode.GetOnGameEnd().Insert(OnGameEnd);
		}

		// The persistence system is created from the world systems config; it may not
		// exist yet at entity init, so the authoritative resolution happens when the
		// game mode starts. This fast path covers worlds where it is already up.
		TryResolvePersistenceSystem();

		SaveGameManager saveManager = GetGame().GetSaveGameManager();
		if (saveManager)
		{
			EventProvider.ConnectEvent(saveManager.OnSaveCreated, OnSaveCreated);
			m_bSaveCreatedConnected = true;
		}

		RefreshSaveCache();
	}

	//------------------------------------------------------------------------------------------------
	//! Resolves and subscribes to the persistence system, at most once. Callable from
	//! OnPostInit (system may not exist yet) and again from OnGameModeStart (system is
	//! guaranteed present when the world is configured for it).
	protected void TryResolvePersistenceSystem()
	{
		if (m_PersistenceSystem)
			return;

		m_PersistenceSystem = SCR_PersistenceSystem.GetScriptedInstance();
		if (!m_PersistenceSystem)
			return;

		m_PersistenceSystem.GetOnStateChanged().Insert(OnPersistenceStateChanged);
		m_PersistenceSystem.GetOnBeforeSave().Insert(OnBeforeSave);
		m_PersistenceSystem.GetOnAfterSave().Insert(OnAfterSave);
		LF_Debug.Info("Persistence", "resolved SCR_PersistenceSystem, subscribed to save events");
	}

	//------------------------------------------------------------------------------------------------
	override event void OnDelete(IEntity owner)
	{
		// Checked at teardown, not on the SHUTDOWN state change: the engine enters SHUTDOWN
		// first and writes the SHUTDOWN save point right after it.
		if (m_bSessionEnding && !m_bShutdownSaveObserved && !m_bShutdownSaveRefused)
			LF_Debug.Error("Persistence", "session ended without a shutdown save - the engine wrote none on this exit path");

		if (m_bAutosaveScheduled)
			GetGame().GetCallqueue().Remove(OnAutosaveTimer);

		SaveGameManager saveManager = GetGame().GetSaveGameManager();
		if (m_bSaveCreatedConnected && saveManager)
			EventProvider.DisconnectEvent(saveManager.OnSaveCreated, OnSaveCreated);

		m_bSaveCreatedConnected = false;

		if (m_PersistenceSystem)
		{
			m_PersistenceSystem.GetOnStateChanged().Remove(OnPersistenceStateChanged);
			m_PersistenceSystem.GetOnBeforeSave().Remove(OnBeforeSave);
			m_PersistenceSystem.GetOnAfterSave().Remove(OnAfterSave);
			m_PersistenceSystem = null;
		}

		if (m_GameMode)
		{
			m_GameMode.GetOnGameStart().Remove(OnGameModeStart);
			m_GameMode.GetOnGameEnd().Remove(OnGameEnd);
			m_GameMode = null;
		}

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Called by the game mode's OnGameStart invoker: resolves the persistence system
	//! for real (the world is fully up), starts the repeating autosave timer. Runs
	//! once per world no matter how many start paths fire.
	protected void OnGameModeStart()
	{
		if (m_bGameStarted)
			return;

		m_bGameStarted = true;

		TryResolvePersistenceSystem();
		if (!m_PersistenceSystem)
		{
			// The world systems config lacks SCR_PersistenceSystem. Nothing will
			// serialize; saving is broken for this server, say so loudly. Workbench play with no
			// mission header always runs the engine default config, which has none (LF_WorkbenchPlay).
			if (LF_WorkbenchPlay.PersistenceMissingExpected(LF_WorkbenchPlay.IsWorkbench(), GetGame().GetMissionHeader() != null))
				LF_Debug.Warn("Persistence", "no SCR_PersistenceSystem in Workbench play without a mission header (the default systems config has none); nothing saves this session");
			else
				LF_Debug.Error("Persistence", "no SCR_PersistenceSystem at game start - the world systems config is missing the SCR_PersistenceSystem entry");
		}

		StartAutosaves();
		CheckSessionContinued();
	}

	//------------------------------------------------------------------------------------------------
	//! A dedicated server continues its saved world only when launched with -loadSessionSave:
	//! the engine then loads the latest save point (or the UUID given) at launch, before the
	//! game starts. Without the flag the engine starts a NEW playthrough even when save points
	//! exist, which players see as a full wipe, and the next autosave makes the fresh session
	//! the latest save. Script does not auto-load here: LoadLatestSave() is a game-state
	//! transition that boots the world a second time and drops everyone already connected, and
	//! it would also hijack Workbench play and the test server. This reports the missing flag
	//! loudly instead. A missing or unreadable save under the flag is engine-handled: the
	//! session starts fresh and each EL payload that fails to read logs and is left untouched.
	protected void CheckSessionContinued()
	{
		if (RplSession.Mode() != RplMode.Dedicated)
			return;

		if (IsPlayingLoadedSave())
		{
			LF_Debug.Info("Persistence", "session continued from a save point (-loadSessionSave)");
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
		{
			LF_Debug.Error("Persistence", "session start check skipped: no SaveGameManager on the dedicated server");
			return;
		}

		manager.GetSaves(manager.GetCurrentMissionResource(), new SaveGameObtainCallback(OnSessionStartSavesObtained));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameObtainCallback delegate for CheckSessionContinued().
	//! \param success Whether the save-list query itself succeeded.
	//! \param saves Save points found for the current mission, oldest first.
	protected void OnSessionStartSavesObtained(bool success, array<SaveGame> saves)
	{
		int count = 0;
		if (success && saves)
			count = saves.Count();

		m_bHasSaveGame = count > 0;
		m_bSaveCacheSeeded = true;

		if (count == 0)
		{
			LF_Debug.Info("Persistence", "fresh session: no save point exists for this mission");
			return;
		}

		LF_Debug.Error("Persistence", string.Format("started a NEW session while %1 save point(s) exist: the saved world was not loaded. Launch the dedicated server with -loadSessionSave to continue it (docs/persistence.md)", count));
	}

	//------------------------------------------------------------------------------------------------
	//! Starts the repeating autosave timer. Server only, once per world.
	void StartAutosaves()
	{
		if (m_bAutosaveScheduled || !Replication.IsServer())
			return;

		// The owner's `persistence` section over the prefab's values (no config.json: unchanged).
		LF_PersistenceConfig.Resolve(m_bEnableAutosave, m_fAutosaveInterval);
		if (!m_bEnableAutosave || m_fAutosaveInterval <= 0)
			return;

		m_bAutosaveScheduled = true;
		GetGame().GetCallqueue().CallLater(OnAutosaveTimer, m_fAutosaveInterval * 1000, true);
		LF_Debug.Info("Persistence", string.Format("autosave scheduled every %1 seconds", m_fAutosaveInterval.ToString()));
	}

	//------------------------------------------------------------------------------------------------
	//! Repeating timer body. A tick that lands while the save system is occupied is
	//! skipped, not queued; the next tick tries again.
	protected void OnAutosaveTimer()
	{
		if (m_bSaveInProgress || m_bLoadInProgress || m_bReapplyInProgress)
		{
			LF_Debug.Info("Persistence", "autosave tick skipped: a save or load is in progress");
			return;
		}

		// #980: the load lost data, or a continued save never reached the store. An autosave now
		// would overwrite the AUTO save point with what is left; the operator restores a backup.
		if (LF_PersistenceComponentSerializer.IsLoadDamaged())
		{
			LF_Debug.Error("Persistence", "autosave tick skipped: the save load was damaged, autosave stays paused until the server restarts on a good save (docs/ops/game-updates.md)");
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager || manager.IsBusy())
		{
			LF_Debug.Info("Persistence", "autosave tick skipped: save manager busy");
			return;
		}

		AutoSave();
	}

	//------------------------------------------------------------------------------------------------
	//! Requests an automatic save point, bounded to one AUTO slot per playthrough.
	//! Asynchronous in two stages because finding the slot needs the async GetSaves() list.
	void AutoSave()
	{
		if (!PassesSaveGates())
		{
			NotifySaveFinished(false);
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		m_bSaveInProgress = true;
		manager.GetSaves(manager.GetCurrentMissionResource(), new SaveGameObtainCallback(OnAutosaveTargetObtained));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameObtainCallback delegate for AutoSave() - arity must match the delegate.
	//! Overwrites the latest AUTO save of the current playthrough when one exists,
	//! otherwise creates the first.
	//! \param success Whether the save-list query itself succeeded.
	//! \param saves Save points found for the current mission, oldest first.
	protected void OnAutosaveTargetObtained(bool success, array<SaveGame> saves)
	{
		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
		{
			LF_Debug.Error("Persistence", "autosave aborted: SaveGameManager disappeared before the save could start");
			NotifySaveFinished(false);
			return;
		}

		SaveGame latestAuto;
		if (success && saves)
		{
			int playthrough = manager.GetCurrentPlaythroughNumber();
			ref array<ref LF_SaveInfo> infos = new array<ref LF_SaveInfo>();
			foreach (SaveGame save : saves)
			{
				if (save)
					infos.Insert(LF_SaveInfo.Create(save.GetType(), save.GetPlaythroughNumber()));
			}

			int index = LF_SaveSelection.FindLatestAutoSaveIndex(infos, playthrough);
			if (index >= 0)
				latestAuto = saves[index];
		}

		ESaveGameRequestFlags flags;
		if (RplSession.Mode() == RplMode.None)
			flags = ESaveGameRequestFlags.BLOCKING;

		if (latestAuto)
		{
			manager.RequestSavePointOverwrite(latestAuto, flags, new SaveGameOperationCallback(OnSavePointCompleted));
		}
		else
		{
			manager.RequestSavePoint(ESaveGameType.AUTO, string.Empty, flags, new SaveGameOperationCallback(OnSavePointCompleted));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Requests a player- or admin-initiated save point. Result is reported through
	//! GetOnSaveFinished(), never assumed.
	void SaveGame()
	{
		RequestSavePoint(ESaveGameType.MANUAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Called by the game mode's OnGameEnd invoker, once per session. The engine writes
	//! the SHUTDOWN save point itself on graceful exit; a manual request from here
	//! lands after the persistence system starts tearing down and is rejected, so this
	//! only marks the session as ending and lets OnAfterSave / the state-change
	//! fail-safe report the engine's outcome.
	protected void OnGameEnd()
	{
		if (m_bShutdownSaveRequested)
			return;

		if (!m_bGameStarted)
		{
			LF_Debug.Info("Persistence", "shutdown save skipped: the game never started");
			return;
		}

		m_bShutdownSaveRequested = true;
		m_bSessionEnding = true;

		// #2489: whatever path damaged the load, the engine's SHUTDOWN save comes after this.
		if (LF_PersistenceComponentSerializer.IsLoadDamaged())
		{
			SyncSavingWithLoadDamage("the session's last load");
			m_bShutdownSaveRefused = true;
			LF_Debug.Error("Persistence", "shutdown save refused: the save load was damaged, so the save on disk stays the newest save point (tools/cli host restore, docs/ops/game-updates.md)");
			return;
		}

		LF_Debug.Info("Persistence", "session ending, engine shutdown save expected");
	}

	//------------------------------------------------------------------------------------------------
	//! Continues from the most recent save point, BY RESTARTING THE SESSION.
	//!
	//! This is the production continue path and one of two ways saved data comes back.
	//! LoadLatestSave() asks the engine to take the session through a game-state
	//! transition into the save: everything comes back, including world entities, and the
	//! current session ends. ReapplyLatestSaveData() is the no-transition alternative.
	//!
	//! Asynchronous in two stages because the SaveGameManager offers no synchronous way to
	//! name a save: ask for the mission's save list, then load its last entry (vanilla's
	//! own idiom, SCR_ScenarioUICommon.c). Poll IsLoadInProgress() for completion and read
	//! GetLastLoadDiagnostic() to find out why one never got that far.
	void LoadLatestSave()
	{
		m_sLastLoadDiagnostic = "";

		if (!Replication.IsServer())
		{
			m_sLastLoadDiagnostic = "only the authority can load a save point";
			LF_Debug.Warn("Persistence", m_sLastLoadDiagnostic);
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
		{
			m_sLastLoadDiagnostic = "there is no SaveGameManager on this machine";
			LF_Debug.Error("Persistence", m_sLastLoadDiagnostic);
			return;
		}

		if (manager.IsBusy())
		{
			m_sLastLoadDiagnostic = "the save system is busy with another operation";
			LF_Debug.Warn("Persistence", m_sLastLoadDiagnostic);
			return;
		}

		m_bLoadInProgress = true;
		manager.GetSaves(manager.GetCurrentMissionResource(), new SaveGameObtainCallback(OnLatestSaveObtained));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameObtainCallback delegate for LoadLatestSave().
	//! \param success Whether the save-list query itself succeeded.
	//! \param saves Save points found for the current mission, oldest first.
	protected void OnLatestSaveObtained(bool success, array<SaveGame> saves)
	{
		bool found = false;
		if (success && saves)
			found = saves.Count() > 0;

		m_bHasSaveGame = found;
		m_bSaveCacheSeeded = true;

		if (!found)
		{
			m_bLoadInProgress = false;
			m_sLastLoadDiagnostic = "no save point exists for this mission";
			LF_Debug.Warn("Persistence", m_sLastLoadDiagnostic);
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
		{
			m_bLoadInProgress = false;
			m_sLastLoadDiagnostic = "the SaveGameManager disappeared before the load could start";
			LF_Debug.Error("Persistence", m_sLastLoadDiagnostic);
			return;
		}

		// transition: true - the engine takes the session through a game-state transition
		// into the saved world. m_bLoadInProgress stays true on purpose: a successful load
		// tears this component down with the world, which is the caller's completion signal.
		LF_Debug.Info("Persistence", "loading the latest save point");
		manager.Load(saves[saves.Count() - 1], true);
	}

	//------------------------------------------------------------------------------------------------
	//! Re-reads the persisted record for the game mode entity and applies it to the LIVE
	//! session. No world transition: the persistence system fetches the stored data for an
	//! instance that already exists and re-runs its serializers' Deserialize over it
	//! (the vanilla idiom, SCR_SpawnLogic.c).
	//!
	//! This is the in-session re-apply path: every serializer reached must be idempotent
	//! on a live session, which the EL serializers are (see LF_PersistenceComponentSerializer).
	//! Poll IsReapplyInProgress() for completion and read GetLastReapplyDiagnostic() after.
	void ReapplyLatestSaveData()
	{
		RequestReapply(GetOwner(), "the game-mode entity is not tracked, so it has no stored record - check the Persistence component on the game-mode prefab");
	}

	//------------------------------------------------------------------------------------------------
	//! Re-reads the persisted record for ONE live tracked entity and applies it to that
	//! entity. Same mechanism and contract as ReapplyLatestSaveData().
	//! \param entity The tracked entity to re-read.
	void ReapplyEntitySaveData(IEntity entity)
	{
		RequestReapply(entity, "that entity is not tracked, so it has no stored record");
	}

	//------------------------------------------------------------------------------------------------
	//! Shared body of both re-applications.
	//! \param instance The tracked instance to re-read.
	//! \param untrackedDiagnostic What to report when the instance carries no stored record.
	protected void RequestReapply(IEntity instance, string untrackedDiagnostic)
	{
		m_sLastReapplyDiagnostic = "";

		if (!Replication.IsServer())
		{
			m_sLastReapplyDiagnostic = "only the authority can read persisted data";
			LF_Debug.Warn("Persistence", m_sLastReapplyDiagnostic);
			return;
		}

		if (!m_PersistenceSystem)
		{
			m_sLastReapplyDiagnostic = "there is no persistence system in this world";
			LF_Debug.Error("Persistence", m_sLastReapplyDiagnostic);
			return;
		}

		if (m_PersistenceSystem.GetState() != EPersistenceSystemState.ACTIVE)
		{
			m_sLastReapplyDiagnostic = "the persistence system is not active yet";
			LF_Debug.Warn("Persistence", m_sLastReapplyDiagnostic);
			return;
		}

		if (!instance)
		{
			m_sLastReapplyDiagnostic = "there is no instance to re-apply saved data to";
			LF_Debug.Error("Persistence", m_sLastReapplyDiagnostic);
			return;
		}

		if (!m_PersistenceSystem.IsTracked(instance))
		{
			m_sLastReapplyDiagnostic = untrackedDiagnostic;
			LF_Debug.Error("Persistence", m_sLastReapplyDiagnostic);
			return;
		}

		PersistenceLoadRequest request();
		request.Instances = {instance};

		m_bReapplyInProgress = true;
		m_PersistenceSystem.RequestLoad(request, new PersistenceResultCallback(OnReapplyResult));
	}

	//------------------------------------------------------------------------------------------------
	//! PersistenceResultCallback delegate for RequestReapply() - arity must match the
	//! delegate exactly (PersistenceSystem.RequestLoad, SCR_SpawnLogic.c is the model).
	//! \param statusCode OK when the instance's stored data was found and applied.
	//! \param result The instance the result belongs to.
	//! \param isLast True on the final result of the request.
	//! \param context Unused - no context was passed to the request.
	protected void OnReapplyResult(EPersistenceStatusCode statusCode, Managed result, bool isLast, Managed context)
	{
		if (statusCode == EPersistenceStatusCode.OK)
		{
			m_iCompletedReapplies += 1;
			LF_Debug.Info("Persistence", "saved data re-applied to the live session");
		}
		else
		{
			m_sLastReapplyDiagnostic = string.Format("the persistence system answered %1 when re-reading a stored record",
				typename.EnumToString(EPersistenceStatusCode, statusCode));
			LF_Debug.Error("Persistence", m_sLastReapplyDiagnostic);
		}

		if (isLast)
		{
			m_bReapplyInProgress = false;
			// #2489: a damaged re-apply stops the saves that skip PassesSaveGates too.
			SyncSavingWithLoadDamage("the re-applied load");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Deletes every save point of the current mission. Asynchronous.
	void WipeSave()
	{
		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
		{
			LF_Debug.Error("Persistence", "cannot wipe saves - no SaveGameManager");
			return;
		}

		LF_Debug.Info("Persistence", "wiping every save point of the current mission");
		manager.Purge(manager.GetCurrentMissionResource(), -1, new SaveGameOperationCallback(OnPurgeCompleted));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameOperationCallback delegate for WipeSave().
	//! \param success Whether the purge completed.
	protected void OnPurgeCompleted(bool success)
	{
		if (success)
			LF_Debug.Info("Persistence", "save points wiped");
		else
			LF_Debug.Error("Persistence", "save wipe FAILED");

		RefreshSaveCache();
	}

	//------------------------------------------------------------------------------------------------
	//! The common gate in front of every save request. Says why when the answer is no.
	//! \return True when a save request may be made right now.
	protected bool PassesSaveGates()
	{
		m_sLastSaveRejection = string.Empty;

		// #980, #2489: the load lost data, or a continued save never reached the store. A save now
		// would become the newest save point with what is left; the operator restores a backup.
		if (LF_PersistenceComponentSerializer.IsLoadDamaged())
			return RejectSave("save rejected: the save load was damaged, so no save point overwrites the save on disk until the server restarts on a good save (tools/cli host restore, docs/ops/game-updates.md)", true);

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
			return RejectSave("save rejected: no SaveGameManager", true);

		if (!manager.IsSavingAllowed())
			return RejectSave("save rejected: saving is disabled or disallowed", false);

		if (!m_PersistenceSystem || m_PersistenceSystem.GetState() != EPersistenceSystemState.ACTIVE)
			return RejectSave("save rejected: the persistence system is not active", false);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs and keeps why a save request was refused.
	//! \param[in] reason The log line.
	//! \param[in] error True logs an error, false a warning.
	//! \return Always false, for PassesSaveGates to return.
	protected bool RejectSave(string reason, bool error)
	{
		m_sLastSaveRejection = reason;
		if (error)
			LF_Debug.Error("Persistence", reason);
		else
			LF_Debug.Warn("Persistence", reason);

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The single save path behind SaveGame() / AutoSave().
	//! \param saveType Which kind of save point to ask for.
	protected void RequestSavePoint(ESaveGameType saveType)
	{
		if (!PassesSaveGates())
		{
			NotifySaveFinished(false);
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();

		// Vanilla gates a blocking save to outside a replication session, where a
		// hitch costs nobody else.
		ESaveGameRequestFlags flags;
		if (RplSession.Mode() == RplMode.None)
			flags = ESaveGameRequestFlags.BLOCKING;

		m_bSaveInProgress = true;
		m_iPerfSaveToken = LF_Perf.Begin();
		LF_Debug.Info("Persistence", string.Format("requesting save point (%1)", typename.EnumToString(ESaveGameType, saveType)));
		manager.RequestSavePoint(saveType, string.Empty, flags, new SaveGameOperationCallback(OnSavePointCompleted));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameOperationCallback delegate - arity must match the delegate.
	//! \param success Whether the save point was committed.
	protected void OnSavePointCompleted(bool success)
	{
		LF_Perf.End("Persistence.savePoint", m_iPerfSaveToken);
		m_iPerfSaveToken = -1;
		if (success)
		{
			m_bHasSaveGame = true;
			m_bSaveCacheSeeded = true;
			m_iCompletedSaves += 1;
			LF_Debug.Info("Persistence", "save point created");
		}
		else
		{
			LF_Debug.Error("Persistence", "save point FAILED");
		}

		NotifySaveFinished(success);
	}

	//------------------------------------------------------------------------------------------------
	//! Clears the in-flight flag and tells subscribers what actually happened.
	//! \param success Outcome to report.
	protected void NotifySaveFinished(bool success)
	{
		m_bSaveInProgress = false;
		m_OnSaveFinished.Invoke(success);
	}

	//------------------------------------------------------------------------------------------------
	//! Re-asks the SaveGameManager whether this mission has any save points. Asynchronous.
	void RefreshSaveCache()
	{
		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
			return;

		manager.GetSaves(manager.GetCurrentMissionResource(), new SaveGameObtainCallback(OnSavesObtained));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameObtainCallback delegate - arity must match the delegate.
	//! \param success Whether the query itself succeeded.
	//! \param saves Save points found for the mission filter that was passed.
	protected void OnSavesObtained(bool success, array<SaveGame> saves)
	{
		bool found = false;
		if (success && saves)
			found = saves.Count() > 0;

		m_bHasSaveGame = found;
		m_bSaveCacheSeeded = true;
		LF_Debug.Info("Persistence", string.Format("save scan complete, save present: %1", m_bHasSaveGame.ToString()));
	}

	//------------------------------------------------------------------------------------------------
	//! Persistence system state changed. There is no OnAfterLoad invoker; reaching ACTIVE
	//! is the "data is in" signal, which is how vanilla itself detects it.
	//! \param oldState State being left.
	//! \param newState State being entered.
	protected void OnPersistenceStateChanged(EPersistenceSystemState oldState, EPersistenceSystemState newState)
	{
		LF_Debug.Info("Persistence", string.Format("system state %1 -> %2",
			typename.EnumToString(EPersistenceSystemState, oldState),
			typename.EnumToString(EPersistenceSystemState, newState)));

		if (newState != EPersistenceSystemState.ACTIVE)
			return;

		if (IsPlayingLoadedSave())
		{
			m_bHasSaveGame = true;
			m_bSaveCacheSeeded = true;

			// The store deserializes before ACTIVE. A continued save that never reached it was
			// written before the pre-release LF_ rename (its component keys do not match), or a game
			// update made the engine drop it (1.7.0.41 did, #980): nothing of ours loads and the world
			// starts fresh. Say so once, and pause autosave so the save on disk is not overwritten.
			if (!LF_PersistenceComponentSerializer.WasStoreLoaded())
			{
				LF_PersistenceComponentSerializer.MarkStoreMissing();
				LF_Debug.Error("Persistence", string.Format("continued save never reached the LF store (game build %1): the save predates the LF_ rename or the engine dropped it; starting fresh with autosave paused, the save on disk is kept (docs/ops/game-updates.md)", LF_SaveStamp.CurrentGameBuild()));
			}

			// #980: the boot load lost data. Every save from here (autosave, manual, and the engine's
			// own shutdown save) would become the latest save point with what is left, so saving is
			// turned off for this session; the operator restores a backup.
			SyncSavingWithLoadDamage("the boot load");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Called before any save (including engine-initiated ones), on the authority.
	//! \param saveType Kind of save being taken.
	protected void OnBeforeSave(ESaveGameType saveType)
	{
		LF_Debug.Info("Persistence", string.Format("preparing to save (%1)", typename.EnumToString(ESaveGameType, saveType)));
		LF_SaveTiming.BeginEngine();
	}

	//------------------------------------------------------------------------------------------------
	//! Called after any save completes, on the authority. Fires for engine-initiated saves
	//! too, which is why the cache is kept current here as well as in the request callback.
	//! \param saveType Kind of save that was taken.
	//! \param success Whether it succeeded.
	protected void OnAfterSave(ESaveGameType saveType, bool success)
	{
		if (saveType == ESaveGameType.SHUTDOWN)
			m_bShutdownSaveObserved = true;

		LF_SaveTiming.EndEngine(typename.EnumToString(ESaveGameType, saveType));

		if (success)
		{
			LF_SaveTie.NoteSave(System.GetUnixTime());
			m_bHasSaveGame = true;
			m_bSaveCacheSeeded = true;
			LF_Debug.Info("Persistence", string.Format("save completed (%1)",typename.EnumToString(ESaveGameType, saveType)));
		}
		else
		{
			LF_Debug.Error("Persistence", string.Format("save failed (%1)", typename.EnumToString(ESaveGameType, saveType)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameManager.OnSaveCreated: any new save point (ours, an admin's, the engine's SHUTDOWN save).
	//! The engine stamps it in whole seconds, and -loadSessionSave continues the newest by that stamp;
	//! an older save of the same second ties with it and the reload sometimes took the older one
	//! (#5211). The save just created holds the newest data, so its same-second elders are deleted.
	//! \param save The save point just created.
	[ReceiverAttribute()]
	protected void OnSaveCreated(SaveGame save)
	{
		if (!save)
			return;

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
			return;

		// The stop watcher reads this so the SHUTDOWN save lands in a later second (LF_HostStop.Poll).
		LF_SaveTie.NoteSave(LF_Utils.MaxInt(save.GetSavePointCreatedUnix(), System.GetUnixTime()));

		// Mid-session only: after the SHUTDOWN save the engine runs no more async save callbacks, so
		// the list below never arrives then; the stop watcher keeps that save out of a tied second.
		m_NewestSave = save;
		LF_Debug.Info("Persistence", string.Format("save point %1 (%2) created at second %3, checking for older saves in that second",
			save.GetSavePointNumber(), typename.EnumToString(ESaveGameType, save.GetType()), save.GetSavePointCreatedUnix()));
		manager.GetSaves(save.GetMissionResource(), new SaveGameObtainCallback(OnTieCheckSavesObtained));
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameObtainCallback delegate for OnSaveCreated(): deletes the saves tied with the newest.
	//! \param success Whether the save-list query itself succeeded.
	//! \param saves Save points of the newest save's mission.
	protected void OnTieCheckSavesObtained(bool success, array<SaveGame> saves)
	{
		SaveGame newest = m_NewestSave;
		if (!newest)
			return;

		if (!success || !saves)
		{
			LF_Debug.Warn("Persistence", "same-second save check skipped: the save list could not be read");
			return;
		}

		SaveGameManager manager = GetGame().GetSaveGameManager();
		if (!manager)
			return;

		array<ref LF_SaveInfo> infos = {};
		int newestIndex = -1;
		foreach (int i, SaveGame save : saves)
		{
			if (!save)
			{
				infos.Insert(null);
				continue;
			}

			if (save == newest)
				newestIndex = i;

			infos.Insert(LF_SaveInfo.CreateStamped(save.GetType(), save.GetPlaythroughNumber(), save.GetSavePointCreatedUnix(), save.GetSavePointNumber()));
		}

		if (newestIndex < 0)
		{
			LF_Debug.Warn("Persistence", "same-second save check skipped: the new save point is not in the save list");
			return;
		}

		array<int> tied = LF_SaveSelection.FindTiedOlderSaves(infos, newestIndex);
		LF_Debug.Info("Persistence", string.Format("same-second save check: %1 save point(s) listed, %2 tied with save point %3",
			saves.Count(), tied.Count(), newest.GetSavePointNumber()));
		foreach (int index : tied)
		{
			SaveGame older = saves[index];
			LF_Debug.Info("Persistence", string.Format("deleting save point %1 (%2): it shares second %3 with the newer save point %4 (%5), so a reload could load it instead (#5211)",
				older.GetSavePointNumber(), typename.EnumToString(ESaveGameType, older.GetType()), older.GetSavePointCreatedUnix(),
				newest.GetSavePointNumber(), typename.EnumToString(ESaveGameType, newest.GetType())));
			manager.Delete(older, new SaveGameOperationCallback(OnTiedSaveDeleted));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! SaveGameOperationCallback delegate for the same-second delete.
	//! \param success Whether the save point was deleted.
	protected void OnTiedSaveDeleted(bool success)
	{
		if (success)
			LF_Debug.Info("Persistence", "deleted a save point tied with a newer one: the reload continues the newest save");
		else
			LF_Debug.Error("Persistence", "could not delete a save point tied with a newer one: a reload may continue the older save (#5211)");
	}
}