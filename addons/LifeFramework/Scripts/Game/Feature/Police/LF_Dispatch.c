//------------------------------------------------------------------------------------------------
//! One dispatch: what the alarm company radios to the station. It carries the crime report's
//! description snapshot (clothing, vehicle, place) and never a name. Session-local: the board's
//! dispatch log is the last few calls since the server started; the poster (LF_WantedReports) is
//! the persisted record.
class LF_DispatchRecord : Managed
{
	string m_sOffence;
	string m_sClothing;
	string m_sVehicle;
	string m_sPlace;
	//! In-game clock at the call, "HH:MM".
	string m_sTime;
	//! On-duty officers when the crime started.
	int m_iOfficers;
	//! Nobody was on duty: the alarm at the site is the loud one and nobody is radioed.
	bool m_bLoud;
	//! Number of officers the radio call went to.
	int m_iRadioed;
	int m_iSequence;
	//! A player phoned it in and was charged for false reports today (LF_CallAbuse, #4585): the board tags
	//! the line. A crime report's call is never tagged.
	bool m_bLowPriority;
}

//------------------------------------------------------------------------------------------------
//! The one entry point every crime reports through (M1-20, #105). On the server, Report:
//!   1. records the crime report with its description snapshot (LF_WantedReports),
//!   2. sounds the alarm at the site: the normal alarm when an officer is on duty, the loud,
//!      longer alarm with a flashing light when nobody is (decision "Major crimes are always
//!      allowed; no police means a louder alarm"),
//!   3. radios every on-duty officer: a radio chirp from their own body, then a short dispatch
//!      line with the place and the description (decision "Radios, payphones, and pagers"),
//!   4. appends the call to the dispatch log the wanted board shows to on-duty police.
//! The crime itself (wanted, cash, cooldown) stays with the caller. No crime refuses here.
class LF_Dispatch
{
	static const string FEATURE = "Dispatch";
	static const string FIELD_SEPARATOR = "|";
	static const string RADIO_KEY = "#LF-Dispatch_Radio";
	static const string RADIO_CALL_KEY = "#LF-Dispatch_RadioCall";
	//! Board entry flag bits (BuildBoardEntries).
	static const int FLAG_LOUD = 1;
	static const int FLAG_LOW_PRIORITY = 2;

	protected static ref array<ref LF_DispatchRecord> s_aLog;
	protected static int s_iSequence;
	//! Alarms this server spawned and has not deleted yet, by alarm number (the call queue
	//! cannot carry an EntityID, so the timer carries the number).
	protected static ref map<int, EntityID> s_mAlarms;
	protected static int s_iAlarmNumber;
	//! True while Report publishes a crime report's service call: its uid is the suspect, not a caller, so
	//! the 911-abuse mark (LF_CallAbuse) never tags it (#4585).
	protected static bool s_bReportingCrime;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		LF_DispatchClosingSubscriber.ResetStatics();
		s_aLog = null;
		s_iSequence = 0;
		s_mAlarms = null;
		s_iAlarmNumber = 0;
		s_bReportingCrime = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: report a crime. site is where the alarm sounds (the till, the vault door, the
	//! cabinet); a zero vector sounds no alarm (a murder in the street, the logic-tier seam).
	//! \param officersOnDuty On-duty police when the crime started; negative counts them now.
	//! \param callSummary The offence key the call and the officers' radio line carry when it reads fuller than
	//! the crime on record ("Armed robbery in progress: 2 suspects", #5220); empty keeps `offence`.
	//! \return The dispatch record, or null when the crime report was refused (no player uid).
	static LF_DispatchRecord Report(string playerUid, IEntity suspect, string offence, vector site, int officersOnDuty = -1, bool forceLoud = false, string alarmKind = "", bool deferPieces = false, string callSummary = "")
	{
		if (LF_Systems.Refuses("Police", "dispatch report"))
			return null;

		LF_WantedReportRecord report = LF_WantedReports.Report(playerUid, suspect, offence, deferPieces);
		if (!report)
		{
			LF_Debug.Error(FEATURE, string.Format("dispatch dropped: no crime report for %1 (%2)", playerUid, offence));
			return null;
		}

		int officers = officersOnDuty;
		if (officers < 0)
			officers = LF_AccountReplication.CountPoliceOnDuty();

		if (site == vector.Zero)
			LF_Debug.Info(FEATURE, "no alarm site, no alarm sounded");
		else
			StartAlarm(site, forceLoud || IsLoud(officers), alarmKind, offence);

		// The report is a police service call on the bus (#250): the dispatch subscriber logs and
		// radios it, the service board pins it. Both must be listening.
		LF_ServiceCallDispatch.Install();
		LF_ServiceBoard.Install();
		InstallClosing();
		LF_ServiceRoute route = LF_ServiceCalls.Check("police");
		string channels = route.m_sChannels;
		if (channels.IsEmpty())
			channels = "radio,board";

		string summary = offence;
		if (!callSummary.IsEmpty())
			summary = callSummary;

		LF_OnServiceCall call = LF_OnServiceCall.Create(playerUid, "police", report.m_sPlace, summary, channels, site, route.m_aReceivers);
		call.m_sClothing = report.m_sClothing;
		call.m_sVehicle = report.m_sVehicle;
		call.m_iOnDuty = officers;

		int before = s_iSequence;
		s_bReportingCrime = true;
		LF_EventBus.Publish(call);
		s_bReportingCrime = false;
		if (s_iSequence == before)
		{
			LF_Debug.Error(FEATURE, string.Format("dispatch not logged: no police call subscriber heard %1", offence));
			return null;
		}

		return Last();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listen for a suspect's wanted level returning to 0 (idempotent). \return True when listening.
	static bool InstallClosing()
	{
		if (!Replication.IsServer())
			return false;

		return LF_DispatchClosingSubscriber.Install();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a suspect is no longer wanted, so their police call is over: publish it closed (#2579)
	//! and the map mark leaves. The call's caller is the suspect (Report publishes it with the uid).
	static void OnWantedChanged(notnull LF_OnWantedChanged changed)
	{
		if (changed.m_iNewLevel > 0)
			return;

		LF_EventBus.Publish(LF_OnServiceCallClosed.Create("police", changed.m_sPlayerUid));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a police service call arrived on the bus (a crime report or a witness phoning it in).
	//! Logs it with the clock and radios every on-duty officer.
	//! \return The dispatch record, or null off the server.
	static LF_DispatchRecord Receive(notnull LF_OnServiceCall call)
	{
		if (!Replication.IsServer())
			return null;

		int officers = call.m_aReceiverIds.Count();
		if (call.m_iOnDuty >= 0)
			officers = call.m_iOnDuty;

		LF_DispatchRecord record = Record(call.m_sSummary, call.m_sClothing, call.m_sVehicle, call.m_sPlace, officers);
		record.m_sTime = ClockText();
		record.m_bLowPriority = !s_bReportingCrime && !call.m_bTip && LF_CallAbuse.IsMarked(call.m_sCallerUid);
		// A player phoned it in (#4606): it becomes a call an officer takes at the board and closes from the
		// car radio. A crime report already posts its own call (LF_PoliceCalls.OnWantedChanged). The caller
		// uid is the server's: LF_ServiceCalls.Place is only reached from server code keyed on the user entity.
		if (!s_bReportingCrime)
			LF_PoliceCalls.PostPhoned(call.m_sCallerUid, call.m_sPlace, call.m_vPosition != vector.Zero, call.m_vPosition, call.m_bTip);

		if (officers > 0)
			record.m_iRadioed = RadioOfficers(record);

		LF_Debug.Info(FEATURE, string.Format("dispatch #%1 %2 at '%3': officers=%4 alarm=%5 radioed=%6 clothing='%7' vehicle='%8'", record.m_iSequence, call.m_sSummary, record.m_sPlace, officers, AlarmLevel(record.m_bLoud), record.m_iRadioed, record.m_sClothing, record.m_sVehicle));
		return record;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs a call with a ready description and decides the alarm level. The seam tests drive.
	static LF_DispatchRecord Record(string offence, string clothing, string vehicle, string place, int officersOnDuty)
	{
		if (!s_aLog)
			s_aLog = {};

		LF_DispatchRecord record = new LF_DispatchRecord();
		s_iSequence++;
		record.m_iSequence = s_iSequence;
		record.m_sOffence = offence;
		record.m_sClothing = clothing;
		record.m_sVehicle = vehicle;
		record.m_sPlace = place;
		record.m_iOfficers = officersOnDuty;
		record.m_bLoud = IsLoud(officersOnDuty);
		s_aLog.Insert(record);

		// Keep the log short: the board shows the newest few, and nothing older is read.
		int keep = Math.Max(LF_PoliceConfig.DispatchLogLines(), 1);
		while (s_aLog.Count() > keep)
			s_aLog.RemoveOrdered(0);

		return record;
	}

	//------------------------------------------------------------------------------------------------
	//! Nobody on duty: the loud alarm.
	static bool IsLoud(int officersOnDuty)
	{
		return officersOnDuty <= 0;
	}

	//------------------------------------------------------------------------------------------------
	static string AlarmLevel(bool loud)
	{
		if (loud)
			return "loud";

		return "normal";
	}

	//------------------------------------------------------------------------------------------------
	//! Calls since the server started (not capped by the log length).
	static int CallCount()
	{
		return s_iSequence;
	}

	//------------------------------------------------------------------------------------------------
	//! Empties the call log (the harness's per-proof reset, #867). Alarms already sounding and the
	//! call numbering are left alone.
	//! @return How many calls were dropped.
	static int ClearLog()
	{
		if (!s_aLog)
			return 0;

		int dropped = s_aLog.Count();
		s_aLog.Clear();
		return dropped;
	}

	//------------------------------------------------------------------------------------------------
	//! The newest call, or null.
	static LF_DispatchRecord Last()
	{
		if (!s_aLog || s_aLog.IsEmpty())
			return null;

		return s_aLog[s_aLog.Count() - 1];
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the dispatch log as board entries, newest first, at most maxLines. Each entry is
	//! "time|offence|flags|officers|place", resolved into words on the reading client. flags is a bit
	//! set: FLAG_LOUD for the loud alarm, FLAG_LOW_PRIORITY for a caller charged for false reports.
	static void BuildBoardEntries(int maxLines, notnull array<string> outEntries)
	{
		outEntries.Clear();
		if (!s_aLog)
			return;

		for (int i = s_aLog.Count() - 1; i >= 0; i--)
		{
			if (maxLines > 0 && outEntries.Count() >= maxLines)
				break;

			LF_DispatchRecord record = s_aLog[i];
			if (!record)
				continue;

			int flags = 0;
			if (record.m_bLoud)
				flags |= FLAG_LOUD;

			if (record.m_bLowPriority)
				flags |= FLAG_LOW_PRIORITY;

			outEntries.Insert(string.Format("%1|%2|%3|%4|%5", record.m_sTime, record.m_sOffence, flags, record.m_iOfficers, record.m_sPlace));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: one board entry as a line. "21:14  Robbery at Fuel Station: 1 unit radioed" or
	//! "... : nobody on duty, loud alarm". A malformed entry reads as an empty string.
	static string BoardLine(string entry)
	{
		array<string> fields = {};
		entry.Split(FIELD_SEPARATOR, fields, false);
		if (fields.Count() < 5)
		{
			LF_Debug.Error(FEATURE, string.Format("dispatch board entry dropped: '%1'", entry));
			return string.Empty;
		}

		// A place is the last field; a sign title holding the separator stays whole.
		string place = fields[4];
		for (int i = 5; i < fields.Count(); i++)
		{
			place += FIELD_SEPARATOR + fields[i];
		}

		int flags = fields[2].ToInt();
		string outcome;
		if (flags & FLAG_LOUD)
			outcome = WidgetManager.Translate("#LF-Dispatch_BoardLoud");
		else
			outcome = WidgetManager.Translate("#LF-Dispatch_BoardRadioed", fields[3]);

		string line = WidgetManager.Translate("#LF-Dispatch_BoardLine", fields[0], LF_WantedBoard.ResolveKey(fields[1]), PlaceText(place), outcome);
		if (flags & FLAG_LOW_PRIORITY)
			line = WidgetManager.Translate("#LF-Dispatch_BoardTagged", line, WidgetManager.Translate(LF_CallAbuse.LOW_PRIORITY_KEY));

		return line;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the radio message an officer hears. "Dispatch, all units: Robbery at Fuel Station.
	//! Suspect wearing ...; on foot." The description is the snapshot; there is no name field.
	static string RadioLine(string offence, string clothing, string vehicle, string place)
	{
		// No clothing and no vehicle: a witness phoned it in, there is no suspect to describe.
		if (clothing.IsEmpty() && vehicle.IsEmpty())
			return WidgetManager.Translate(RADIO_CALL_KEY, LF_WantedBoard.ResolveKey(offence), PlaceText(place));

		string description = LF_WantedBoard.PosterDescription(clothing, vehicle, string.Empty);
		return WidgetManager.Translate(RADIO_KEY, LF_WantedBoard.ResolveKey(offence), PlaceText(place), description);
	}

	//------------------------------------------------------------------------------------------------
	protected static string PlaceText(string place)
	{
		if (place.IsEmpty())
			return WidgetManager.Translate("#LF-Dispatch_UnknownPlace");

		return LF_WantedBoard.ResolvePlace(place);
	}

	//------------------------------------------------------------------------------------------------
	//! Where an alarm stands: on the first surface under the site point (the till counter, the cash van box, the
	//! ground at a door), traced from a little above it. A site point above open ground used to leave the alarm and
	//! its beacon hanging in the air. Falls back to the terrain height when the trace finds nothing.
	//! \param exclude An entity the trace passes through (the thing being set down).
	static vector RestingSpot(vector site, IEntity exclude = null)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return site;

		TraceParam trace = new TraceParam();
		trace.Start = site + "0 0.6 0";
		trace.End = site - "0 4 0";
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		trace.Exclude = exclude;
		float fraction = world.TraceMove(trace, null);
		if (fraction < 1)
			return trace.Start + (trace.End - trace.Start) * fraction;

		return Vector(site[0], world.GetSurfaceY(site[0], site[2]), site[2]);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the alarm for a site stands: on the nearest LF_AlarmMountComponent that reaches the site (the bell box
	//! above the vault door, the cash van roof), else on the first surface under the site (the till counter).
	//! \param[out] position The alarm's foot. \param[out] yaw Its heading, the mount's.
	static void AlarmSpot(vector site, out vector position, out float yaw)
	{
		yaw = 0;
		LF_AlarmMountComponent mount = LF_AlarmMountComponent.FindFor(site);
		if (mount)
		{
			position = mount.GetAlarmPosition();
			yaw = mount.GetAlarmYaw();
			return;
		}

		position = RestingSpot(site);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: spawn the alarm prefab for this level at the site and schedule its removal. An
	//! older alarm still sounding at the same site is replaced.
	//! \return The alarm entity, or null when the prefab does not spawn (logged).
	static IEntity StartAlarm(vector site, bool loud, string alarmKind = "", string offence = "")
	{
		if (!Replication.IsServer())
			return null;

		ResourceName prefab = LF_PoliceConfig.AlarmPrefabFor(alarmKind, offence, loud);
		if (prefab.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("no %1 alarm prefab configured; the site stays quiet", AlarmLevel(loud)));
			return null;
		}

		vector spot;
		float yaw;
		AlarmSpot(site, spot, yaw);
		StopAlarmsNear(site, 3);
		StopAlarmsNear(spot, 1);
		IEntity alarm = LF_Utils.SpawnEntityPrefab(prefab, spot, Vector(yaw, 0, 0));
		if (!alarm)
		{
			LF_Debug.Error(FEATURE, string.Format("%1 alarm did not spawn: %2", AlarmLevel(loud), prefab));
			return null;
		}

		if (!s_mAlarms)
			s_mAlarms = new map<int, EntityID>();

		s_iAlarmNumber++;
		s_mAlarms.Set(s_iAlarmNumber, alarm.GetID());
		float seconds = LF_PoliceConfig.AlarmSeconds(loud);
		GetGame().GetCallqueue().CallLater(ExpireAlarm, Math.Max(seconds, 1) * 1000, false, s_iAlarmNumber);
		LF_Debug.Info(FEATURE, string.Format("%1 alarm sounding at %2 for %3 s (site %4, kind '%5', prefab %6)", AlarmLevel(loud), spot, seconds, site, alarmKind, prefab));
		return alarm;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the alarm time ran out. An alarm already stopped is fine.
	protected static void ExpireAlarm(int number)
	{
		if (!s_mAlarms || !s_mAlarms.Contains(number))
			return;

		StopAlarm(s_mAlarms.Get(number));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: stop an alarm (its time ran out, or a newer alarm replaced it). Gone already is fine.
	static void StopAlarm(EntityID alarmId)
	{
		if (s_mAlarms)
		{
			int found = -1;
			foreach (int number, EntityID id : s_mAlarms)
			{
				if (id == alarmId)
					found = number;
			}

			if (found >= 0)
				s_mAlarms.Remove(found);
		}

		if (!GetGame() || !GetGame().GetWorld())
			return;

		IEntity alarm = GetGame().GetWorld().FindEntityByID(alarmId);
		if (!alarm)
			return;

		LF_Debug.Info(FEATURE, string.Format("alarm at %1 stopped", alarm.GetOrigin()));
		SCR_EntityHelper.DeleteEntityAndChildren(alarm);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: alarms this server is sounding now.
	static int ActiveAlarmCount()
	{
		if (!s_mAlarms || !GetGame() || !GetGame().GetWorld())
			return 0;

		int count;
		foreach (int number, EntityID id : s_mAlarms)
		{
			if (GetGame().GetWorld().FindEntityByID(id))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: stops every alarm this server is sounding (a test cleaning up after a crime).
	static void StopAllAlarms()
	{
		StopAlarmsNear(vector.Zero, 100000);
	}

	//------------------------------------------------------------------------------------------------
	protected static void StopAlarmsNear(vector site, float radius)
	{
		if (!s_mAlarms || !GetGame() || !GetGame().GetWorld())
			return;

		array<EntityID> ids = {};
		foreach (int number, EntityID id : s_mAlarms)
		{
			ids.Insert(id);
		}

		foreach (EntityID id : ids)
		{
			IEntity alarm = GetGame().GetWorld().FindEntityByID(id);
			if (!alarm)
			{
				StopAlarm(id);
				continue;
			}

			if (vector.Distance(alarm.GetOrigin(), site) <= radius)
			{
				StopAlarm(id);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: radio the call to every connected on-duty officer.
	//! \return Officers reached.
	protected static int RadioOfficers(LF_DispatchRecord record)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return 0;

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
		{
			LF_Debug.Error(FEATURE, "dispatch not radioed: no account manager");
			return 0;
		}

		int reached;
		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			if (!LF_PoliceUtils.IsOnDutyOfficer(accounts.GetAccount(LF_Utils.GetPlayerUID(playerId))))
				continue;

			SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
			if (!controller)
			{
				LF_Debug.Warn(FEATURE, string.Format("dispatch #%1 not radioed to player %2: no controller", record.m_iSequence, playerId));
				continue;
			}

			controller.LF_DeliverDispatch(record.m_sOffence, record.m_sClothing, record.m_sVehicle, record.m_sPlace);
			reached++;
		}

		return reached;
	}

	//------------------------------------------------------------------------------------------------
	//! The world's clock as "HH:MM"; the real clock when the world has none.
	static string ClockText()
	{
		int hours, minutes, seconds;
		ChimeraWorld world;
		if (GetGame())
			world = ChimeraWorld.CastFrom(GetGame().GetWorld());

		TimeAndWeatherManagerEntity clock;
		if (world)
			clock = world.GetTimeAndWeatherManager();

		if (clock)
			clock.GetHoursMinutesSeconds(hours, minutes, seconds);
		else
			System.GetHourMinuteSecond(hours, minutes, seconds);

		return string.Format("%1:%2", hours.ToString(2), minutes.ToString(2));
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber for a wanted level that returns to 0.
class LF_DispatchClosingSubscriber : LF_EventSubscriber
{
	protected static ref LF_DispatchClosingSubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnWantedChanged changed = LF_OnWantedChanged.Cast(busEvent);
		if (!changed)
			return false;

		LF_Dispatch.OnWantedChanged(changed);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool Install()
	{
		if (s_Subscriber && LF_EventBus.IsSubscribed(LF_OnWantedChanged, s_Subscriber))
			return true;

		s_Subscriber = new LF_DispatchClosingSubscriber();
		return LF_EventBus.Subscribe(LF_OnWantedChanged, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_Subscriber)
			LF_EventBus.Unsubscribe(LF_OnWantedChanged, s_Subscriber);

		s_Subscriber = null;
	}
}

//------------------------------------------------------------------------------------------------
//! Self-start: the server listens from the world's start.
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		LF_Dispatch.InstallClosing();
	}
}

//------------------------------------------------------------------------------------------------
//! The radio call on the officer's own controller: an Owner RPC reaches that client only.
modded class SCR_PlayerController
{
	//! Dispatches this client heard, and the newest as "offence@place", for the harness state.
	protected static int s_iLF_DispatchCount;
	protected static string s_sLF_LastDispatch;

	//------------------------------------------------------------------------------------------------
	static int LF_GetDispatchCount()
	{
		return s_iLF_DispatchCount;
	}

	//------------------------------------------------------------------------------------------------
	//! Forgets the dispatches this client heard (the harness's per-proof reset, #867).
	static void LF_ResetDispatchCount()
	{
		s_iLF_DispatchCount = 0;
		s_sLF_LastDispatch = "";
	}

	//------------------------------------------------------------------------------------------------
	static string LF_GetLastDispatch()
	{
		return s_sLF_LastDispatch;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: radio a dispatch to this controller's player.
	void LF_DeliverDispatch(string offence, string clothing, string vehicle, string place)
	{
		if (GetGame().GetPlayerController() == this)
		{
			RpcDo_LF_Dispatch(offence, clothing, vehicle, place);
			return;
		}

		Rpc(RpcDo_LF_Dispatch, offence, clothing, vehicle, place);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the radio chirps from the officer's body first; the written line follows a beat later.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_Dispatch(string offence, string clothing, string vehicle, string place)
	{
		s_iLF_DispatchCount++;
		s_sLF_LastDispatch = offence + "@" + place;
		LF_Debug.Info(LF_Dispatch.FEATURE, string.Format("dispatch received #%1: %2 at '%3' clothing='%4' vehicle='%5'", s_iLF_DispatchCount, offence, place, clothing, vehicle));

		IEntity body = GetControlledEntity();
		ResourceName project = LF_PoliceConfig.RadioSoundProject();
		string soundEvent = LF_PoliceConfig.RadioSoundEvent();
		if (body && !project.IsEmpty() && !soundEvent.IsEmpty())
		{
			SCR_AudioSourceConfiguration config = new SCR_AudioSourceConfiguration();
			config.m_sSoundProject = project;
			config.m_sSoundEventName = soundEvent;
			config.m_vOffset = "0 1.2 0";
			SCR_SoundManagerModule.CreateAndPlayAudioSource(body, config);
		}
		else
		{
			LF_Debug.Warn(LF_Dispatch.FEATURE, "radio chirp skipped: no body or no radio sound configured");
		}

		// The dispatcher reads the call type and place over the squelch (#4422).
		LF_DispatchVoice.Speak(offence, place);
		GetGame().GetCallqueue().CallLater(LF_ShowDispatchLine, 700, false, offence, clothing, vehicle, place);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ShowDispatchLine(string offence, string clothing, string vehicle, string place)
	{
		LF_NotificationManagerComponent manager = LF_NotificationManagerComponent.GetInstance();
		if (!manager)
		{
			LF_Debug.Error(LF_Dispatch.FEATURE, "dispatch line dropped: no LF_NotificationManagerComponent on this client");
			return;
		}

		string line = LF_Dispatch.RadioLine(offence, clothing, vehicle, place);
		// The harness reads the last toast by its key, as for every other toast.
		s_sLF_LastToast = LF_Dispatch.RADIO_KEY;
		LF_Debug.Info(LF_Dispatch.FEATURE, string.Format("dispatch line shown: %1", line));
		manager.ShowNotificationToast("#LF-Dispatch_Title", line, 8.0, LF_ENotificationType.POLICE_ALERT);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Dispatch's statics (LF_StaticReset finds it by reflection).
class LF_Dispatch_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Dispatch";
	}

	override void Apply()
	{
		LF_Dispatch.ResetStatics();
	}
}
