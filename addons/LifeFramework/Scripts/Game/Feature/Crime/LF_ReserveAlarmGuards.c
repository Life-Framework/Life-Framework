//------------------------------------------------------------------------------------------------
//! The guards' half of the depot alarm (RV-10, #5706): a guard who lay stunned past the alarm delay
//! (LF_OnReserveGuardAlarm, RV-9) raises the same alarm the outer door does, so the officers on duty
//! are called and the event timer runs even when the crew has not touched the door yet. Server only.
//! With no run the alarm is ignored; a second trigger in the same run changes nothing
//! (LF_ReserveAlarm.Raise).
class LF_ReserveAlarmGuardSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnReserveGuardAlarm alarm = LF_OnReserveGuardAlarm.Cast(busEvent);
		if (!alarm)
			return false;

		return LF_ReserveAlarmGuards.OnGuardAlarm(alarm);
	}
}

//------------------------------------------------------------------------------------------------
class LF_ReserveAlarmGuards
{
	protected static ref LF_ReserveAlarmGuardSubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Subscriber = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listen for the guards' alarm once per world (the bus table is cleared at world end).
	static void EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return;

		if (s_Subscriber)
			LF_EventBus.Unsubscribe(LF_OnReserveGuardAlarm, s_Subscriber);

		s_Subscriber = new LF_ReserveAlarmGuardSubscriber();
		LF_EventBus.Subscribe(LF_OnReserveGuardAlarm, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	//! A guard's alarm raises the depot alarm at the outer door. \return True when it was raised now.
	static bool OnGuardAlarm(notnull LF_OnReserveGuardAlarm alarm)
	{
		LF_Debug.Info(LF_ReserveAlarm.FEATURE, string.Format("guard %1 lay stunned %2 s; the alarm is raised", alarm.m_sGuardKey, alarm.m_iStunnedSeconds));
		return LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_GUARD, LF_ReserveVault.DoorSite(), LF_BigJobLock.Now());
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveAlarmGuards' statics (LF_StaticReset finds it by reflection).
class LF_ReserveAlarmGuards_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveAlarmGuards";
	}

	override void Apply()
	{
		LF_ReserveAlarmGuards.ResetStatics();
	}
}
