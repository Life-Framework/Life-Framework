// LF_ReserveRun.c - the reserve run played through (#5900). LF_ReserveJob holds the run's phases and gates; this file
// is what moves them from the world:
//  - Start: "Start the reserve job" on the depot's outer door (LF_ReserveStartAction). The server counts the crew
//    and the police itself (LF_ReserveJob.RequestStart); the gang's rota papers are its key.
//  - AT_DOOR: a member of the running gang arming a charge on the outer door in PREP (LF_Breach.Arm, OnDoorArm).
//  - VAULT_OPEN: the vault opening (LF_ReserveVault.OnOpened, unchanged).
//  - BOXES_LOADED: the pack's box count of this run's cash boxes loaded into vehicles (LF_VehicleLoad, OnBoxLoaded).
//  - ESCAPED: every vehicle holding this run's boxes is past the escape radius from the outer door (Step). The end
//    pays nothing; the boxes carry the money.
//  - FAILED: the crew is all out (offline, dead, downed, restrained or in custody) with one of them caught, or the
//    run passed its timeout. A crew that all logged off is ABANDONED.
// Server only; every step logs `[LFDebug:Reserve]`.

//------------------------------------------------------------------------------------------------
//! The pure rules of a run in the world.
class LF_ReserveRunRules
{
	//------------------------------------------------------------------------------------------------
	//! A crew member who can no longer carry the run.
	static bool MemberOut(bool online, bool alive, bool restrained, bool inCustody)
	{
		return !online || !alive || restrained || inCustody;
	}

	//------------------------------------------------------------------------------------------------
	//! Escaped: boxes of the run ride in vehicles and none of those vehicles is still inside the radius.
	static bool Escaped(int boxesInside, int boxesOutside)
	{
		return boxesOutside > 0 && boxesInside == 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool TimedOut(int startedAt, int now, int timeoutSeconds)
	{
		return timeoutSeconds > 0 && now - startedAt >= timeoutSeconds;
	}

	//------------------------------------------------------------------------------------------------
	//! The run's end when the whole crew is out: ABANDONED when nobody is online, else FAILED; -1 while
	//! one member is still in it (or the crew is unknown, \p members 0).
	static int CrewEnd(int members, int outCount, int offline)
	{
		if (members <= 0 || outCount < members)
			return -1;

		if (offline >= members)
			return LF_EReserveOutcome.ABANDONED;

		return LF_EReserveOutcome.FAILED;
	}
}

//------------------------------------------------------------------------------------------------
//! The live run's world state: who the crew is, where the boxes went, the clock. Server only.
class LF_ReserveRun
{
	static const string FEATURE = "Reserve";
	static const int TICK_MS = 2000; // lf-fixed: how often the server looks at the crew and the boxes, not a tunable

	protected static int s_iStartedAt;
	//! The crew's player uids (the starter first) and the harness stand-ins that counted.
	protected static ref array<string> s_aCrewUids;
	protected static ref array<EntityID> s_aCrewStandIns;
	//! Vehicles a box of this run was loaded into.
	protected static ref array<EntityID> s_aVehicles;
	//! Where the escape radius is measured from: the outer door (a box's home spot when no door registered).
	protected static vector s_vSite;
	protected static bool s_bHasSite;
	protected static bool s_bTicking;
	//! Boxes of this run opened away from the depot (they count as got away).
	protected static int s_iOpened;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		StopTick();
		s_iStartedAt = 0;
		s_iOpened = 0;
		s_aCrewUids = {};
		s_aCrewStandIns = {};
		s_aVehicles = {};
		s_vSite = vector.Zero;
		s_bHasSite = false;
	}

	//------------------------------------------------------------------------------------------------
	//! LF_ReserveJob.TryStart: a run began at \p now. The crew comes after (SetCrew).
	static void OnStarted(int now)
	{
		s_iStartedAt = now;
		s_iOpened = 0;
		s_aCrewUids = {};
		s_aCrewStandIns = {};
		s_aVehicles = {};
		s_bHasSite = false;
		vector door = LF_ReserveVault.DoorSite();
		if (door != vector.Zero)
		{
			s_vSite = door;
			s_bHasSite = true;
		}

		StartTick();
	}

	//------------------------------------------------------------------------------------------------
	//! LF_ReserveJob.Clear: the run is over; nothing more to watch.
	static void OnCleared()
	{
		StopTick();
		s_iStartedAt = 0;
		s_iOpened = 0;
		s_aCrewUids = {};
		s_aCrewStandIns = {};
		s_aVehicles = {};
	}

	//------------------------------------------------------------------------------------------------
	//! LF_ReserveJob.RequestStart: the crew that started the run.
	static void SetCrew(notnull array<string> uids, notnull array<EntityID> standIns)
	{
		s_aCrewUids = {};
		s_aCrewUids.Copy(uids);
		s_aCrewStandIns = {};
		s_aCrewStandIns.Copy(standIns);
		LF_Debug.Info(FEATURE, string.Format("reserve crew: %1 players, %2 stand-ins", uids.Count(), standIns.Count()));
	}

	//------------------------------------------------------------------------------------------------
	static int StartedAt()
	{
		return s_iStartedAt;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p gangId arming \p targetId now is the running crew at the outer door in PREP: the charge may arm
	//! (LF_ReserveVault.ArmRefusal) and, once it is set, brings the run to the door (OnDoorArm).
	static bool CrewAtDoorInPrep(string targetId, string gangId, int now)
	{
		if (LF_ReserveVault.RoleOf(targetId) != LF_EReserveRole.DOOR || !LF_ReserveJob.IsAuthority())
			return false;

		if (LF_ReserveJob.Phase(now) != LF_EReservePhase.PREP)
			return false;

		return !gangId.IsEmpty() && gangId == LF_ReserveJob.RunningGang(now);
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Breach.Arm once the charge is taken and set: the running crew's charge on the outer door in
	//! PREP brings the run to the door (AT_DOOR, PREP -> BREACH). A refused arm never gets here.
	//! \return True when the run moved on.
	static bool OnDoorArm(string targetId, string gangId, int now)
	{
		if (!CrewAtDoorInPrep(targetId, gangId, now))
			return false;

		LF_Debug.Info(FEATURE, string.Format("the crew is at the outer door %1", targetId));
		return LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: how many boxes of this run's day lie in \p vehicle's storage.
	static int BoxesIn(IEntity vehicle, int day)
	{
		if (!vehicle || day == 0)
			return 0;

		InventoryStorageManagerComponent storage = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!storage)
			return 0;

		array<IEntity> items = {};
		storage.GetItems(items);
		int count;
		foreach (IEntity item : items)
		{
			if (LF_ReserveCashBox.RunOf(item) == day)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_VehicleLoad after a load: \p user put a box of this run into \p vehicle. Only the running
	//! gang's loads count (an officer loading a recovered box is not the getaway). When the pack's box count rides
	//! in the run's vehicles, the run moves on to ESCAPE (BOXES_LOADED).
	static void OnBoxLoaded(IEntity item, IEntity vehicle, IEntity user)
	{
		if (!item || !vehicle || !LF_ReserveCashBox.IsBox(item) || !LF_ReserveJob.IsAuthority())
			return;

		int now = LF_BigJobLock.Now();
		LF_EReservePhase phase = LF_ReserveJob.Phase(now);
		int day = LF_ReserveJob.LastRunDay();
		if (phase == LF_EReservePhase.NONE || LF_ReserveCashBox.RunOf(item) != day)
		{
			LF_Debug.Info(FEATURE, "a cash box loaded outside its run; the run is not moved");
			return;
		}

		string loaderGang = LF_OrgWarKills.OrgIdOfUid(LF_Utils.GetPlayerUid(user));
		if (loaderGang.IsEmpty() || loaderGang != LF_ReserveJob.RunningGang(now))
		{
			LF_Debug.Info(FEATURE, string.Format("a cash box loaded by gang '%1', not the running crew; the run is not moved", loaderGang));
			return;
		}

		if (!s_aVehicles)
			s_aVehicles = {};

		if (s_aVehicles.Find(vehicle.GetID()) == -1)
			s_aVehicles.Insert(vehicle.GetID());

		if (!s_bHasSite)
		{
			LF_ReserveCashBoxComponent box = LF_ReserveCashBox.BoxOf(item);
			vector home;
			if (box && box.GetHome(home))
			{
				s_vSite = home;
				s_bHasSite = true;
				LF_Debug.Warn(FEATURE, "no outer door registered: the escape radius is measured from the vault's box spot");
			}
		}

		int loaded = LoadedBoxes(day);
		int needed = LF_ReserveJobSettings.Get().m_iBoxCount;
		LF_Debug.Info(FEATURE, string.Format("reserve boxes loaded: %1 of %2", loaded, needed));
		OnBoxesCounted(loaded, now);
	}

	//------------------------------------------------------------------------------------------------
	//! In CARRY, \p loaded boxes of the box count moves the run on to ESCAPE. \return True when it moved.
	static bool OnBoxesCounted(int loaded, int now)
	{
		if (LF_ReserveJob.Phase(now) != LF_EReservePhase.CARRY)
			return false;

		if (loaded < LF_ReserveJobSettings.Get().m_iBoxCount)
			return false;

		return LF_ReserveJob.Advance(LF_EReserveEvent.BOXES_LOADED, now);
	}

	//------------------------------------------------------------------------------------------------
	protected static int LoadedBoxes(int day)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return 0;

		int count;
		if (!s_aVehicles)
			return 0;

		foreach (EntityID id : s_aVehicles)
		{
			count += BoxesIn(GetGame().GetWorld().FindEntityByID(id), day);
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! One look at the run from the world's inputs. Ends it on a timeout or a crew all out, and lets it escape
	//! in ESCAPE when no taken box is left inside the radius. A run that does not get away gives its boxes back.
	//! \param crewMembers, crewOut, crewOffline The crew as counted now (0 members: unknown, never ends it).
	//! \param boxesInside, boxesOutside This run's taken boxes inside and past the radius (opened ones past it).
	//! \return True when the run moved on or ended.
	static bool Step(int now, int crewMembers, int crewOut, int crewOffline, int boxesInside, int boxesOutside)
	{
		LF_EReservePhase phase = LF_ReserveJob.Phase(now);
		if (phase == LF_EReservePhase.NONE)
			return false;

		if (LF_ReserveRunRules.TimedOut(s_iStartedAt, now, RunTimeout()))
		{
			LF_Debug.Info(FEATURE, string.Format("reserve run timed out after %1 s; it failed", now - s_iStartedAt));
			return EndWithoutEscape(LF_EReserveOutcome.FAILED, now);
		}

		int crewEnd = LF_ReserveRunRules.CrewEnd(crewMembers, crewOut, crewOffline);
		if (crewEnd >= 0)
		{
			LF_Debug.Info(FEATURE, string.Format("reserve crew all out (%1 of %2, %3 offline)", crewOut, crewMembers, crewOffline));
			return EndWithoutEscape(crewEnd, now);
		}

		if (phase == LF_EReservePhase.ESCAPE && LF_ReserveRunRules.Escaped(boxesInside, boxesOutside))
		{
			LF_Debug.Info(FEATURE, string.Format("reserve getaway left the depot: %1 boxes past %2 m", boxesOutside, EscapeRadius()));
			return LF_ReserveJob.Advance(LF_EReserveEvent.ESCAPED, now);
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A run that did not get away gives its boxes back: carried, stored, offline or in a car (no log-off keeps
	//! the money, LF_ReserveSavePayload.TakeBackRun). Then the run ends with \p outcome.
	protected static bool EndWithoutEscape(int outcome, int now)
	{
		int day = LF_ReserveJob.LastRunDay();
		if (!LF_ReserveJob.End(outcome, now))
			return false;

		LF_ReserveSavePayload.TakeBackRun(day);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static int RunTimeout()
	{
		int seconds = LF_ReserveJobSettings.Get().m_iRunTimeoutSeconds;
		if (seconds <= 0)
			return LF_ReserveJobConfig.Defaults().m_iRunTimeoutSeconds;

		return seconds;
	}

	//------------------------------------------------------------------------------------------------
	static float EscapeRadius()
	{
		float radius = LF_ReserveJobSettings.Get().m_fEscapeRadius;
		if (radius <= 0) // lf-float: meters
			return LF_ReserveJobConfig.Defaults().m_fEscapeRadius;

		return radius;
	}

	//------------------------------------------------------------------------------------------------
	//! The server's timer: counts the crew and the boxes from the world and takes one Step.
	static void Tick()
	{
		int now = LF_BigJobLock.Now();
		if (LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE)
		{
			StopTick();
			return;
		}

		int members, outCount, offline;
		CountCrew(members, outCount, offline);
		int inside, outside;
		CountBoxes(LF_ReserveJob.LastRunDay(), inside, outside);
		Step(now, members, outCount, offline, inside, outside);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CountCrew(out int members, out int outCount, out int offline)
	{
		members = 0;
		outCount = 0;
		offline = 0;
		if (!s_aCrewUids || !s_aCrewStandIns)
			return;

		foreach (string uid : s_aCrewUids)
		{
			members++;
			IEntity body;
			bool online = FindPlayer(uid, body);
			if (!online)
				offline++;

			// Connected with no body is dead and waiting to respawn: out, but not gone.
			bool alive = body && LF_Utils.IsAliveState(body);
			bool restrained = body && LF_Restraint.IsRestrained(body);
			if (LF_ReserveRunRules.MemberOut(online, alive, restrained, LF_Jail.IsInCustody(uid)))
				outCount++;
		}

		if (!GetGame() || !GetGame().GetWorld())
			return;

		foreach (EntityID id : s_aCrewStandIns)
		{
			members++;
			IEntity body = GetGame().GetWorld().FindEntityByID(id);
			bool here = body != null;
			if (!here)
				offline++;

			if (LF_ReserveRunRules.MemberOut(here, here && LF_Utils.IsAliveState(body), here && LF_Restraint.IsRestrained(body), false))
				outCount++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every live box of the run, wherever it is (a vehicle, a shoulder, the ground), inside or past the radius
	//! from the door; a box opened away from the depot this run counts as past it.
	protected static void CountBoxes(int day, out int inside, out int outside)
	{
		inside = 0;
		outside = s_iOpened;
		if (!s_bHasSite)
			return;

		float radius = EscapeRadius();
		array<IEntity> boxes = {};
		LF_ReserveCashBox.LiveBoxesOfRun(day, boxes);
		foreach (IEntity box : boxes)
		{
			// A box in a storage moves with its holder: measure where the holder is.
			IEntity holder = box.GetRootParent();
			if (!holder)
				holder = box;

			if (vector.Distance(holder.GetOrigin(), s_vSite) > radius)
				outside++;
			else
				inside++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! LF_ReserveCashBox.Open: a box of the run of \p day was opened (only ever away from the depot).
	static void OnBoxOpened(int day)
	{
		if (day == 0 || day != LF_ReserveJob.LastRunDay() || LF_ReserveJob.Phase(LF_BigJobLock.Now()) == LF_EReservePhase.NONE)
			return;

		s_iOpened++;
		LF_Debug.Info(FEATURE, string.Format("a cash box of the live run was opened away from the depot (%1 so far)", s_iOpened));
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the player of \p uid is connected; \p body is their controlled body, null while dead and waiting
	//! to respawn.
	protected static bool FindPlayer(string uid, out IEntity body)
	{
		body = null;
		if (uid.IsEmpty() || !GetGame() || !GetGame().GetPlayerManager())
			return false;

		PlayerManager players = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			if (LF_Utils.GetPlayerUID(playerId) == uid)
			{
				body = players.GetPlayerControlledEntity(playerId);
				return true;
			}
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void StartTick()
	{
		if (s_bTicking || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
		s_bTicking = true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void StopTick()
	{
		if (!s_bTicking)
			return;

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bTicking = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveRun's statics (LF_StaticReset finds it by reflection).
class LF_ReserveRun_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveRun";
	}

	override void Apply()
	{
		LF_ReserveRun.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! "Start the reserve job" on the depot's outer door. The client only shows the row; the server counts the
//! crew and the police itself and either starts the run or says why not.
class LF_ReserveStartAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Crime");
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Reserve_StartAction";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Crime", "LF_ReserveStartAction"))
			return;

		if (!Replication.IsServer())
			return;

		if (!pUserEntity)
		{
			LF_Debug.Error(LF_ReserveRun.FEATURE, "reserve start performed with no user");
			return;
		}

		string code;
		if (LF_ReserveJob.RequestStart(pUserEntity, code))
		{
			LF_Utils.NotifyEntity(pUserEntity, "#LF-Reserve_Started", "#LF-Reserve_Title", 6.0);
			return;
		}

		int now = LF_BigJobLock.Now();
		if (code == LF_ReserveJob.REFUSE_CREW)
		{
			LF_Utils.NotifyEntity(pUserEntity, LF_ReserveJob.RefusalKey(code), "#LF-Reserve_Title", 5.0, LF_ReserveJob.MinCrew().ToString());
			return;
		}

		string text = LF_ReserveJob.RefusalText(code, now);
		if (!text.IsEmpty())
			LF_Utils.NotifyEntity(pUserEntity, text, "#LF-Reserve_Title", 5.0);
	}
}
