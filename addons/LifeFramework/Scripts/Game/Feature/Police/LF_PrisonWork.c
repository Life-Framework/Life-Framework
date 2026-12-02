//------------------------------------------------------------------------------------------------
//! Prison work (#5663, DT-10 of docs/roadmap/next-release-0.5.0.md). At the Correctional Center the
//! laundry, the kitchen and the workshop each take one minute off the term per shift. The credit
//! goes through LF_Custody.WorkOff, so at most 40% of the term (P4) comes off however many shifts
//! a prisoner works. Only a prisoner moved to the PRISON tier may work here: a station-cell prisoner
//! is refused (the cell has its own chores, LF_JailWork).
//!
//! The pattern is LF_JailWork's: the action carries no amount, the server re-checks everything
//! and the credit lands when the work time is up and the prisoner is still at the station.
//!
//! PERSISTENCE. Nothing new is saved. The credit is LF_Custody's worked-off total and the sentence's
//! remaining seconds, both already in saved sections. The per-station cooldown is session-only.
//------------------------------------------------------------------------------------------------
enum LF_EPrisonWorkCheck
{
	OK,
	NOT_PRISONER,
	BUSY,
	COOLDOWN,
	BAD_STATION,
	CAP_REACHED
}

//------------------------------------------------------------------------------------------------
//! Pure rules, for LOGIC tests.
class LF_PrisonWorkRules
{
	static const string STATION_LAUNDRY = "laundry";
	static const string STATION_KITCHEN = "kitchen";
	static const string STATION_WORKSHOP = "workshop";

	//! One shift at any station takes this many seconds off the term (D10: one minute).
	static const int SHIFT_SECONDS_OFF = 60; // lf-fixed: DT-10 decided rule, pinned by LF_Test_PrisonWorkStations

	//------------------------------------------------------------------------------------------------
	static bool IsStation(string station)
	{
		return station == STATION_LAUNDRY || station == STATION_KITCHEN || station == STATION_WORKSHOP;
	}

	//------------------------------------------------------------------------------------------------
	//! lastDoneAt below zero means this station was never worked by the prisoner.
	static LF_EPrisonWorkCheck Check(bool atPrison, bool serving, bool busy, bool knownStation, bool capLeft, float lastDoneAt, float now, float cooldown)
	{
		if (!knownStation)
			return LF_EPrisonWorkCheck.BAD_STATION;

		if (!atPrison || !serving)
			return LF_EPrisonWorkCheck.NOT_PRISONER;

		if (busy)
			return LF_EPrisonWorkCheck.BUSY;

		if (lastDoneAt >= 0 && now - lastDoneAt < cooldown)
			return LF_EPrisonWorkCheck.COOLDOWN;

		if (!capLeft)
			return LF_EPrisonWorkCheck.CAP_REACHED;

		return LF_EPrisonWorkCheck.OK;
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_EPrisonWorkCheck check)
	{
		if (check == LF_EPrisonWorkCheck.NOT_PRISONER)
			return "#LF-PrisonWork_NotPrisoner";

		if (check == LF_EPrisonWorkCheck.BUSY)
			return "#LF-PrisonWork_Busy";

		if (check == LF_EPrisonWorkCheck.COOLDOWN)
			return "#LF-PrisonWork_Cooldown";

		if (check == LF_EPrisonWorkCheck.CAP_REACHED)
			return "#LF-PrisonWork_CapReached";

		return "#LF-PrisonWork_BadStation";
	}
}

//------------------------------------------------------------------------------------------------
class LF_PrisonWork
{
	static const string FEATURE = "Jail";

	protected static ref map<string, float> s_mLastDone;
	protected static ref array<string> s_aBusy;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mLastDone = null;
		s_aBusy = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, float> LastDone()
	{
		if (!s_mLastDone)
			s_mLastDone = new map<string, float>();

		return s_mLastDone;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> Busy()
	{
		if (!s_aBusy)
			s_aBusy = {};

		return s_aBusy;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Key(string playerUid, string station)
	{
		return playerUid + "|" + station;
	}

	//------------------------------------------------------------------------------------------------
	protected static float LastDoneAt(string playerUid, string station)
	{
		float at;
		if (LastDone().Find(Key(playerUid, station), at))
			return at;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the prisoner has a shift's worth of the 40% cap left (a cell prisoner has none).
	protected static bool CapLeft(string playerUid)
	{
		foreach (LF_CustodyRow row : LF_Custody.ExportAll())
		{
			if (row.m_sPlayerUid == playerUid)
				return LF_CustodyRules.WorkOffAllowed(row.m_iPrisonSeconds, row.m_iWorkedSeconds, LF_PrisonWorkRules.SHIFT_SECONDS_OFF) > 0;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static LF_EPrisonWorkCheck Check(string playerUid, string station, float cooldown, float now)
	{
		bool atPrison = LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON;
		bool busy = Busy().Find(playerUid) >= 0;
		return LF_PrisonWorkRules.Check(atPrison, LF_Jail.IsServing(playerUid), busy, LF_PrisonWorkRules.IsStation(station), CapLeft(playerUid), LastDoneAt(playerUid, station), now, cooldown);
	}

	//------------------------------------------------------------------------------------------------
	//! Logic core: a finished shift. Re-checks, takes a minute off through the 40% cap, stamps the
	//! station cooldown. Shared by the world path and the tests.
	//! \return The check result. OK means time came off the term.
	static LF_EPrisonWorkCheck Complete(string playerUid, string station, float cooldown, float now)
	{
		LF_EPrisonWorkCheck check = Check(playerUid, station, cooldown, now);
		if (check != LF_EPrisonWorkCheck.OK)
			return check;

		int granted = LF_Custody.WorkOff(playerUid, LF_PrisonWorkRules.SHIFT_SECONDS_OFF);
		if (granted <= 0)
			return LF_EPrisonWorkCheck.CAP_REACHED;

		LastDone().Set(Key(playerUid, station), now);
		LF_Commissary.PayShift(playerUid); // #5664: the shift pays commissary tokens, never money
		LF_Debug.Info(FEATURE, string.Format("prison work %1 done by %2: -%3 s, %4 s left", station, playerUid, granted, LF_Jail.GetRemaining(playerUid)));
		return LF_EPrisonWorkCheck.OK;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Now()
	{
		return GetGame().GetWorld().GetWorldTime() / 1000;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the prisoner began a shift at `spot`. Checks, then starts the work pose; the credit
	//! lands when the work time is up and the prisoner is still alive and at the station.
	static bool Begin(IEntity spot, IEntity worker, string station, float cooldown, float workSeconds, LF_EWorkAnimKind kind)
	{
		if (!Replication.IsServer() || !spot || !worker)
			return false;

		string uid = LF_Utils.GetPlayerUid(worker);
		if (uid.IsEmpty())
			return false;

		if (!LF_JailWork.IsAtSpot(worker, spot.GetOrigin()))
		{
			LF_Debug.Warn(FEATURE, string.Format("prison work %1 refused for %2: out of reach of the station, or down", station, uid));
			return false;
		}

		float now = Now();
		LF_EPrisonWorkCheck check = Check(uid, station, cooldown, now);
		if (check != LF_EPrisonWorkCheck.OK)
		{
			LF_Debug.Info(FEATURE, string.Format("prison work %1 refused for %2: %3", station, uid, typename.EnumToString(LF_EPrisonWorkCheck, check)));
			string arg = "";
			if (check == LF_EPrisonWorkCheck.COOLDOWN)
				arg = LF_JailWorkRules.FormatTime(LF_JailWorkRules.CooldownLeft(LastDoneAt(uid, station), now, cooldown));

			Toast(worker, LF_PrisonWorkRules.RefusalKey(check), LF_ENotificationType.WARNING, arg);
			return false;
		}

		if (workSeconds < 1)
			workSeconds = 1;

		Busy().Insert(uid);
		LF_WorkAnim.Begin(worker, spot.GetOrigin(), kind, workSeconds);
		GetGame().GetCallqueue().CallLater(Finish, workSeconds * 1000, false, uid, worker, spot.GetOrigin(), station, cooldown);
		LF_Debug.Info(FEATURE, string.Format("prison work %1 started by %2 (%3 s)", station, uid, workSeconds));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the work timer ran out. The uid travels with the timer, so a prisoner who logged out
	//! mid-shift does not stay busy after rejoining.
	static void Finish(string uid, IEntity worker, vector spot, string station, float cooldown)
	{
		Busy().RemoveItem(uid);
		if (!worker)
		{
			LF_Debug.Info(FEATURE, string.Format("prison work %1 dropped for %2: the worker is gone", station, uid));
			return;
		}

		LF_WorkAnim.End(worker, "prison work finished");

		if (!LF_JailWork.IsAtSpot(worker, spot))
		{
			LF_Debug.Info(FEATURE, string.Format("prison work %1 abandoned by %2", station, uid));
			return;
		}

		LF_EPrisonWorkCheck result = Complete(uid, station, cooldown, Now());
		if (result != LF_EPrisonWorkCheck.OK)
		{
			Toast(worker, LF_PrisonWorkRules.RefusalKey(result), LF_ENotificationType.WARNING, "");
			return;
		}

		string arg = "0:00";
		if (LF_Jail.IsServing(uid))
			arg = LF_JailWorkRules.FormatTime(LF_Jail.GetRemaining(uid));

		Toast(worker, "#LF-PrisonWork_Done", LF_ENotificationType.SUCCESS, arg);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Toast(IEntity worker, string message, LF_ENotificationType type, string arg)
	{
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(worker);
		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", message, 4.0, type, arg);
	}
}

//------------------------------------------------------------------------------------------------
//! A prison work station (laundry, kitchen or workshop). The station id, cooldown and work time are
//! config on the placed action, never sent by the client; the minute off is a rule, not config.
//! The server runs LF_PrisonWork.Begin and refuses anyone who is not a prisoner at the Correctional Center.
class LF_PrisonWorkAction : ScriptedUserAction
{
	[Attribute("laundry", UIWidgets.ComboBox, desc: "Station id; the cooldown is kept per prisoner and station.", enums: { ParamEnum("Laundry", "laundry"), ParamEnum("Kitchen", "kitchen"), ParamEnum("Workshop", "workshop") })]
	protected string m_sStation;

	[Attribute("30", UIWidgets.EditBox, desc: "Seconds before this station can be worked again.")]
	protected float m_fCooldownSeconds;

	[Attribute("8", UIWidgets.EditBox, desc: "Seconds the work pose runs before the shift counts.")]
	protected float m_fWorkSeconds;

	[Attribute("561", UIWidgets.ComboBox, desc: "Work pose.", enums: ParamEnumArray.FromEnum(LF_EWorkAnimKind))]
	protected LF_EWorkAnimKind m_eKind;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police"))
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PrisonWorkAction"))
			return;

		if (!Replication.IsServer())
			return;

		LF_PrisonWork.Begin(pOwnerEntity, pUserEntity, m_sStation, m_fCooldownSeconds, m_fWorkSeconds, m_eKind);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonWork's statics (LF_StaticReset finds it by reflection).
class LF_PrisonWork_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonWork";
	}

	override void Apply()
	{
		LF_PrisonWork.ResetStatics();
	}
}
