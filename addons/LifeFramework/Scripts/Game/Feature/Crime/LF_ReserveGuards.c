// LF_ReserveGuards.c - the reserve depot's guards on the rota's shift (RV-9, #5705, D14).
// The depot posts guards in period uniforms. How many stand on their posts follows the shift
// table (the shifts the rota papers show); the change of shift is the window, when fewer stand.
// A guard who lies stunned past the alarm delay raises the alarm (LF_OnReserveGuardAlarm, which
// RV-10's alarm answers). Server only; the guards are town NPCs (LF_NpcBaseEntity), so the taser
// stuns them (LF_NpcStun).
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
//! One guard shift: the hours it covers and the guards on its posts.
[BaseContainerProps()]
class LF_ReserveGuardShift
{
	[Attribute("6", UIWidgets.EditBox, "Hour the shift starts (0-23, in-game time)", params: "0 23")]
	int m_iStartHour;

	[Attribute("14", UIWidgets.EditBox, "Hour the shift ends (0-23, in-game time; before the start runs past midnight)", params: "0 23")]
	int m_iEndHour;

	[Attribute("2", UIWidgets.EditBox, "Guards on their posts during the shift", params: "0 20")]
	int m_iGuards;

	//------------------------------------------------------------------------------------------------
	static LF_ReserveGuardShift Make(int startHour, int endHour, int guards)
	{
		LF_ReserveGuardShift shift = new LF_ReserveGuardShift();
		shift.m_iStartHour = startHour;
		shift.m_iEndHour = endHour;
		shift.m_iGuards = guards;
		return shift;
	}

	//------------------------------------------------------------------------------------------------
	//! "" when usable, else why not.
	string Problem()
	{
		if (m_iStartHour < 0 || m_iStartHour > 23 || m_iEndHour < 0 || m_iEndHour > 23)
			return "an hour is outside 0..23";

		if (m_iStartHour == m_iEndHour)
			return "the shift starts and ends at the same hour";

		if (m_iGuards < 0)
			return "negative guards";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the minute of the day (0..1439) falls inside the shift.
	bool Covers(int minuteOfDay)
	{
		int start = m_iStartHour * 60;
		int end = m_iEndHour * 60;
		if (start < end)
			return minuteOfDay >= start && minuteOfDay < end;

		return minuteOfDay >= start || minuteOfDay < end;
	}

	//------------------------------------------------------------------------------------------------
	//! Minutes since the shift started, 0..1439 (wraps past midnight).
	int MinutesIn(int minuteOfDay)
	{
		int since = minuteOfDay - m_iStartHour * 60;
		if (since < 0)
			since += 1440;

		return since;
	}
}

//------------------------------------------------------------------------------------------------
//! The guards' tuning. The core carries a default table; a pack overlay may list a whole
//! LF_ReserveGuardsConfig (section "ReserveGuards") to replace it (the last one wins).
[BaseContainerProps(configRoot: true)]
class LF_ReserveGuardsConfig
{
	[Attribute("", UIWidgets.Object, "The shift table")]
	ref array<ref LF_ReserveGuardShift> m_aShifts;

	[Attribute("15", UIWidgets.EditBox, "Minutes at the start of a shift while the old guards hand over: the window", params: "0 120")]
	int m_iHandoverMinutes;

	[Attribute("1", UIWidgets.EditBox, "Guards left on their posts during the handover window", params: "0 20")]
	int m_iHandoverGuards;

	[Attribute("30", UIWidgets.EditBox, "Seconds a guard may lie stunned before the alarm is raised", params: "1 600")]
	int m_iAlarmDelaySeconds;

	//------------------------------------------------------------------------------------------------
	//! D14's two guards by day, one at night, a 15 minute handover with one guard left.
	static LF_ReserveGuardsConfig Defaults()
	{
		LF_ReserveGuardsConfig config = new LF_ReserveGuardsConfig();
		config.m_aShifts = {};
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(6, 14, 2));
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(14, 22, 2));
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(22, 6, 1));
		config.m_iHandoverMinutes = 15;
		config.m_iHandoverGuards = 1;
		config.m_iAlarmDelaySeconds = 30;
		return config;
	}
}

//------------------------------------------------------------------------------------------------
//! The reserve depot's guards. Server state: which guards lie stunned since when.
class LF_ReserveGuards
{
	static const string FEATURE = "ReserveGuards";
	//! Seconds between two looks at the posts and the guards.
	static const int TICK_SECONDS = 2; // lf-fixed: a look, not a balance value

	protected static ref LF_ReserveGuardsConfig s_Config;
	protected static ref LF_ReserveGuardsConfig s_ConfigOverride;
	//! Guard key -> the second its current stun began.
	protected static ref map<string, int> s_mStunnedSince = new map<string, int>();
	//! Guards whose current stun already raised the alarm (one alarm per stun).
	protected static ref set<string> s_sRaised = new set<string>();
	//! Tests only: -1 the real hour, otherwise the minute of the day.
	protected static int s_iMinuteOverride = -1;
	protected static int s_iAlarmCount;
	protected static bool s_bTimer;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bTimer && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bTimer = false;
		s_Config = null;
		s_ConfigOverride = null;
		s_mStunnedSince = new map<string, int>();
		s_sRaised = new set<string>();
		s_iMinuteOverride = -1;
		s_iAlarmCount = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: use this tuning (null: the pack's).
	static void SetConfigForTests(LF_ReserveGuardsConfig config)
	{
		s_ConfigOverride = config;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fix the minute of the day (0..1439); negative uses the world clock.
	static void SetMinuteForTests(int minuteOfDay)
	{
		s_iMinuteOverride = minuteOfDay;
	}

	//------------------------------------------------------------------------------------------------
	//! The tuning: the last usable pack overlay, else the core's defaults.
	static LF_ReserveGuardsConfig Config()
	{
		if (s_ConfigOverride)
			return s_ConfigOverride;

		if (s_Config)
			return s_Config;

		s_Config = LF_ReserveGuardsConfig.Defaults();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_ReserveGuardsConfig, FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_ReserveGuardsConfig overlay = LF_ReserveGuardsConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay)
				continue;

			array<ref LF_ReserveGuardShift> shifts = {};
			if (overlay.m_aShifts)
			{
				foreach (LF_ReserveGuardShift shift : overlay.m_aShifts)
				{
					if (!shift)
						continue;

					string problem = shift.Problem();
					if (!problem.IsEmpty())
					{
						LF_Debug.Error(FEATURE, string.Format("guard shift in %1 is unusable: %2", names[i], problem));
						continue;
					}

					shifts.Insert(shift);
				}
			}

			overlay.m_aShifts = shifts;
			s_Config = overlay;
			LF_Debug.Info(FEATURE, string.Format("guard overlay %1: %2 shifts, alarm after %3 s", names[i], shifts.Count(), overlay.m_iAlarmDelaySeconds));
		}

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure rule: the guards on their posts at the minute of the day (0..1439). The shift covering
	//! the minute decides; no shift covers it: none. In the handover window at the start of a
	//! shift no more than handoverGuards stand. Where shifts overlap the larger count wins.
	static int GuardsAt(array<ref LF_ReserveGuardShift> shifts, int handoverMinutes, int handoverGuards, int minuteOfDay)
	{
		if (!shifts)
			return 0;

		int best = 0;
		foreach (LF_ReserveGuardShift shift : shifts)
		{
			if (!shift || !shift.Problem().IsEmpty() || !shift.Covers(minuteOfDay))
				continue;

			int guards = shift.m_iGuards;
			if (shift.MinutesIn(minuteOfDay) < handoverMinutes)
				guards = LF_Utils.MinInt(guards, handoverGuards);

			best = LF_Utils.MaxInt(best, guards);
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! The guards on their posts now.
	static int GuardsNow()
	{
		LF_ReserveGuardsConfig config = Config();
		return GuardsAt(config.m_aShifts, config.m_iHandoverMinutes, config.m_iHandoverGuards, MinuteNow());
	}

	//------------------------------------------------------------------------------------------------
	//! The minute of the day (0..1439) on the world clock, or the test minute.
	static int MinuteNow()
	{
		if (s_iMinuteOverride >= 0)
			return s_iMinuteOverride;

		float minutes = LF_Atmosphere.HourNow() * 60;
		int minute = minutes;
		return LF_Utils.ClampInt(minute, 0, 1439);
	}

	//------------------------------------------------------------------------------------------------
	static int AlarmCount()
	{
		return s_iAlarmCount;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one look at a guard. A stunned guard is stamped on the first look; once the stun has
	//! lasted the alarm delay the alarm is raised, once for that stun. A guard on his feet again is
	//! forgotten, so a short stun raises nothing (he answers the radio check).
	//! \param now Unix seconds (LF_BigJobLock.Now).
	//! \return True when this look raised the alarm.
	static bool Observe(string guardKey, bool stunned, int now)
	{
		if (guardKey.IsEmpty())
			return false;

		if (!stunned)
		{
			s_mStunnedSince.Remove(guardKey);
			int at = s_sRaised.Find(guardKey);
			if (at >= 0)
				s_sRaised.Remove(at);

			return false;
		}

		int since;
		if (!s_mStunnedSince.Find(guardKey, since))
		{
			since = now;
			s_mStunnedSince.Set(guardKey, since);
			LF_Debug.Info(FEATURE, string.Format("guard %1 is down; the alarm is due in %2 s", guardKey, Config().m_iAlarmDelaySeconds));
		}

		if (s_sRaised.Contains(guardKey) || now - since < Config().m_iAlarmDelaySeconds)
			return false;

		s_sRaised.Insert(guardKey);
		s_iAlarmCount++;
		string gang = LF_ReserveJob.RunningGang(LF_BigJobLock.Now());
		LF_Debug.Warn(FEATURE, string.Format("guard %1 lay down for %2 s: the depot alarm is raised (gang '%3')", guardKey, now - since, gang));
		LF_EventBus.Publish(LF_OnReserveGuardAlarm.Create(guardKey, gang, now - since));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: starts the looking (once). Called when the first post comes into the world.
	static void EnsureTimer()
	{
		if (s_bTimer || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bTimer = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_SECONDS * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every post stands or stands down by the shift, and every guard on a post is looked at.
	static void Tick()
	{
		int guards = GuardsNow();
		int now = LF_BigJobLock.Now();
		foreach (LF_ReserveGuardPostComponent post : LF_ReserveGuardPostComponent.All())
		{
			if (post)
				post.Sync(guards, now);
		}
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveGuards' statics (LF_StaticReset finds it by reflection).
class LF_ReserveGuards_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveGuards";
	}

	override void Apply()
	{
		LF_ReserveGuards.ResetStatics();
	}
}
