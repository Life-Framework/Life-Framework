//------------------------------------------------------------------------------------------------
//! "Take the flag down" on a turf pole (#5682 follow-up): the in-world row that triggers
//! LF_TurfTakeDown. The prompt reads only replicated state (the officer's duty bit and the pole's holder
//! name, LF_TurfPoleComponent), so a civilian or an officer off duty never sees it and nobody sees it on
//! a neutral pole. The engine runs PerformAction on the server through the pole's RplComponent; the
//! server checks the officer stands inside the pole's radius before LF_TurfTakeDown clears the flag and
//! pays the $100 bonus inside the duty cap. The officer gets one toast with the outcome.
class LF_TurfTakeDownAction : ScriptedUserAction
{
	static const string FEATURE = "TurfTakeDown";

	protected LF_TurfPoleComponent m_Pole;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		if (pOwnerEntity)
			m_Pole = LF_TurfPoleComponent.Cast(pOwnerEntity.FindComponent(LF_TurfPoleComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the row is offered to an officer on duty at a pole somebody holds.
	static bool Offered(bool onDutyPolice, string holderName)
	{
		return onDutyPolice && !holderName.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Pole || !LF_Systems.IsEnabled("Police"))
			return false;

		return Offered(LF_PlayerInteraction.IsOnDutyPolice(user), m_Pole.GetHolderName());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-TurfTakeDown_Action";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the toast for an outcome.
	static string MessageKey(LF_ETurfTakeDown result)
	{
		if (result == LF_ETurfTakeDown.TAKEN)
			return "#LF-TurfTakeDown_Done";

		if (result == LF_ETurfTakeDown.NOT_HELD)
			return "#LF-TurfTakeDown_NotHeld";

		if (result == LF_ETurfTakeDown.OWN_GANG)
			return "#LF-TurfTakeDown_OwnGang";

		if (result == LF_ETurfTakeDown.OUT_OF_RANGE)
			return "#LF-TurfTakeDown_OutOfRange";

		return "#LF-TurfTakeDown_NotOfficer";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the officer standing at officerPos takes the flag of the pole at poleOrigin down. Refused
	//! with OUT_OF_RANGE (nothing changes, nothing paid) when the officer is outside the pole's radius;
	//! otherwise LF_TurfTakeDown.TakeDownAt decides.
	static LF_ETurfTakeDown ServeAt(LF_PlayerAccount account, string poleId, vector poleOrigin, float radius, vector officerPos, int now, out int paid)
	{
		paid = 0;
		if (!Replication.IsServer())
			return LF_ETurfTakeDown.NOT_OFFICER;

		float distance = vector.Distance(poleOrigin, officerPos);
		if (distance > radius)
		{
			string who = "nobody";
			if (account)
				who = account.GetPersistentId();

			LF_Debug.Warn(FEATURE, string.Format("take-down refused at %1 for %2: %3 m from the pole, radius %4 m", poleId, who, Math.Round(distance), radius));
			return LF_ETurfTakeDown.OUT_OF_RANGE;
		}

		return LF_TurfTakeDown.TakeDownAt(account, poleId, now, paid);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_TurfTakeDownAction"))
			return;

		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		if (!m_Pole)
		{
			LF_Debug.Error(FEATURE, "take-down row on an entity without LF_TurfPoleComponent");
			return;
		}

		LF_PlayerAccount account = LF_PoliceUtils.GetAccountForEntity(pUserEntity);
		int paid;
		LF_ETurfTakeDown result = ServeAt(account, m_Pole.GetPoleId(), pOwnerEntity.GetOrigin(), m_Pole.GetRadius(), pUserEntity.GetOrigin(), System.GetUnixTime(), paid);
		if (result == LF_ETurfTakeDown.TAKEN)
			m_Pole.PublishState(LF_TurfPoles.StateOf(m_Pole.GetPoleId()));

		LF_Utils.NotifyEntity(pUserEntity, MessageKey(result), "#EL-Police_Title", 5.0, paid.ToString());
	}
}
