//------------------------------------------------------------------------------------------------
//! The store safe as a crew job (#5226, parent #5213). A safe marked crew carries the three actions
//! below instead of the instant safe robbery (LF_CrewSafe.et has no vault component): "Start the
//! job" forms the crew from the armed civilians near the starter (LF_CrewRob.GatherCrew), the
//! holder's "Hold the safe" keeps the clerk at gunpoint while the take grows, a lookout is warned
//! when an officer comes near, and "Take the money" splits the take through LF_CrewRob's one payout
//! path. The rung 2 gates sit on the start action: one officer on duty, 45 minutes per safe. A safe
//! not marked crew keeps the instant robbery (LF_HeistRobAction). WORLD tested by LF_Test_CrewRobSafe.
//------------------------------------------------------------------------------------------------
class LF_CrewRobSafe
{
	static const string FEATURE = "CrewRobSafe";
	static const string REFUSED_NOT_CREW_SAFE = "crew robbery refused: this safe is not marked for crew jobs";

	//! Every crew safe's start action in the world (weak), so the hold and take actions find theirs.
	protected static ref array<LF_CrewRobSafeStartAction> s_aSafes;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aSafes = null;
	}

	//------------------------------------------------------------------------------------------------
	static void Register(LF_CrewRobSafeStartAction safe)
	{
		if (!s_aSafes)
			s_aSafes = {};

		if (safe && s_aSafes.Find(safe) < 0)
			s_aSafes.Insert(safe);
	}

	//------------------------------------------------------------------------------------------------
	//! The crew safe on `owner`, or null: the safe is not marked crew.
	static LF_CrewRobSafeStartAction FromOwner(IEntity owner)
	{
		if (!owner || !s_aSafes)
			return null;

		foreach (LF_CrewRobSafeStartAction safe : s_aSafes)
		{
			if (safe && safe.GetOwner() == owner)
				return safe;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: why a crew job of `safe` cannot start now, or empty. Reads only, logs nothing.
	static string StartRefusal(LF_CrewRobSafeStartAction safe, notnull array<ref LF_CrewRobMember> crew, int policeOnDuty, float nowMs)
	{
		if (!safe)
			return REFUSED_NOT_CREW_SAFE;

		if (!LF_Systems.IsEnabled(LF_RobAction.SYSTEM))
			return LF_RobAction.REFUSED_OFF;

		if (LF_CrewRob.JobOfSafe(safe))
			return LF_CrewRob.REFUSED_BUSY;

		if (!LF_CrewRobRules.CrewMeets(crew.Count(), LF_CrewRobConfig.Get().m_iMinCrew))
			return LF_CrewRob.REFUSED_CREW;

		// The holder carries the cooldown, grace, civilian and police gates of the single robbery.
		string refusal = LF_RobAction.Gate(crew[0].m_sUid, 1, policeOnDuty, safe.GetMinPoliceOnDuty(), safe.GetCooldownSeconds(), safe.GetLastRobTime(), nowMs);
		if (!refusal.IsEmpty())
			return refusal;

		for (int i = 1; i < crew.Count(); i++)
		{
			if (!LF_RobAction.IsFactionAllowedToRob(crew[i].m_sUid))
				return LF_RobAction.REFUSED_NOT_CIVILIAN;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: start the crew job of `safe` at `spot`; the first of `crew` is the holder. Starts the
	//! safe's cooldown, then LF_CrewRob books the crime and sounds the alarm. \return The refusal
	//! (logged), or empty when the job began.
	static string Start(LF_CrewRobSafeStartAction safe, vector spot, notnull array<ref LF_CrewRobMember> crew, int policeOnDuty)
	{
		float nowMs = 0;
		if (GetGame() && GetGame().GetWorld())
			nowMs = GetGame().GetWorld().GetWorldTime();

		string refusal = StartRefusal(safe, crew, policeOnDuty, nowMs);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, refusal);
			return refusal;
		}

		LF_CrewRobJob job = new LF_CrewRobJob();
		job.m_Safe = safe;
		job.m_vSpot = spot;
		job.m_fRadius = safe.GetHoldRadius();
		job.m_fPoliceRadius = safe.GetPoliceRadius();
		job.m_sAlarmKind = safe.GetAlarmKind();
		safe.MarkRobbed(nowMs);
		LF_CrewRob.Launch(job, crew, policeOnDuty);
		LF_Debug.Info(FEATURE, string.Format("crew safe job begins: %1 in the crew, next start in %2 s", crew.Count(), safe.GetCooldownSeconds()));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the holder holds the safe's clerk. \return The refusal, or empty.
	static string Hold(LF_CrewRobSafeStartAction safe, LF_CrewRobMember who)
	{
		return LF_CrewRob.HoldJob(LF_CrewRob.JobOfSafe(safe), who);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the holder takes the money; the crew present is paid its split. \return The refusal, or empty.
	static string TakeMoney(LF_CrewRobSafeStartAction safe, LF_CrewRobMember who)
	{
		return LF_CrewRob.TakeJob(LF_CrewRob.JobOfSafe(safe), who);
	}
}

//------------------------------------------------------------------------------------------------
//! The crew actions on a crew safe. Shown to every civilian near it; the server judges every press.
class LF_CrewRobSafeAction : LF_CrewRobAction
{
	//------------------------------------------------------------------------------------------------
	protected LF_CrewRobSafeStartAction Safe()
	{
		return LF_CrewRobSafe.FromOwner(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled(LF_RobAction.SYSTEM) || !Safe())
			return false;

		return LF_AccountStateBits.IsCivilian(LF_AccountReplication.GetState(user));
	}
}

//------------------------------------------------------------------------------------------------
//! "Start the job" on a crew safe. Its attributes are the safe's rung 2 gates and spot.
class LF_CrewRobSafeStartAction : LF_CrewRobSafeAction
{
	[Attribute(defvalue: "1", uiwidget: UIWidgets.Auto, desc: "Minimum police on duty (robbery rung 2: one officer)")]
	protected int m_iMinPoliceOnDuty;

	[Attribute(defvalue: "2700", uiwidget: UIWidgets.Auto, desc: "Seconds before this safe can be robbed again (rung 2: 45 minutes)")]
	protected float m_fCooldownSeconds;

	[Attribute(defvalue: "4", uiwidget: UIWidgets.Auto, desc: "Metres from the safe the holder must stay within for the take to grow")]
	protected float m_fHoldRadius;

	[Attribute(defvalue: "30", uiwidget: UIWidgets.Auto, desc: "An on-duty officer this close warns the lookouts")]
	protected float m_fPoliceRadius;

	[Attribute(defvalue: "store", uiwidget: UIWidgets.EditBox, desc: "Alarm kind (an LF_AlarmKind id in LF_Police.conf)")]
	protected string m_sAlarmKind;

	protected float m_fLastRobTime;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		LF_CrewRobSafe.Register(this);
	}

	//------------------------------------------------------------------------------------------------
	int GetMinPoliceOnDuty()
	{
		return m_iMinPoliceOnDuty;
	}

	//------------------------------------------------------------------------------------------------
	float GetCooldownSeconds()
	{
		return m_fCooldownSeconds;
	}

	//------------------------------------------------------------------------------------------------
	float GetHoldRadius()
	{
		if (m_fHoldRadius <= 0)
			return LF_CrewRob.DEFAULT_RADIUS;

		return m_fHoldRadius;
	}

	//------------------------------------------------------------------------------------------------
	float GetPoliceRadius()
	{
		return m_fPoliceRadius;
	}

	//------------------------------------------------------------------------------------------------
	string GetAlarmKind()
	{
		return m_sAlarmKind;
	}

	//------------------------------------------------------------------------------------------------
	float GetLastRobTime()
	{
		return m_fLastRobTime;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a crew job began; the safe's cooldown starts now (world time 0 counts as a robbery too).
	void MarkRobbed(float nowMs)
	{
		m_fLastRobTime = nowMs;
		if (m_fLastRobTime <= 0)
			m_fLastRobTime = 1;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-CrewRob_ActionStart";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Allowed(pUserEntity))
			return;

		// The starter must hold a weapon: the crew is armed, the job is not a bluff.
		if (!LF_HoldUp.IsArmed(pUserEntity))
		{
			TellRefusal(pUserEntity, LF_CrewRob.REFUSED_CREW);
			return;
		}

		array<ref LF_CrewRobMember> crew = {};
		LF_CrewRob.GatherCrew(pUserEntity, crew);
		string refusal = LF_CrewRobSafe.Start(this, pOwnerEntity.GetOrigin(), crew, LF_AccountReplication.CountPoliceOnDuty());
		if (!refusal.IsEmpty())
		{
			TellRefusal(pUserEntity, refusal);
			return;
		}

		foreach (LF_CrewRobMember member : crew)
		{
			IEntity body = member.Body();
			if (body)
				LF_Utils.NotifyEntity(body, "#LF-CrewRob_Started", "#LF-CrewRob_Title", 4.0);
		}
	}
}

//------------------------------------------------------------------------------------------------
//! "Hold the safe": the holder keeps the clerk at gunpoint while the take grows.
class LF_CrewRobSafeHoldAction : LF_CrewRobSafeAction
{
	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-CrewRob_ActionHoldSafe";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Allowed(pUserEntity))
			return;

		string refusal = LF_CrewRobSafe.Hold(Safe(), MemberOf(pUserEntity));
		if (!refusal.IsEmpty())
		{
			TellRefusal(pUserEntity, refusal);
			return;
		}

		LF_Utils.NotifyEntity(pUserEntity, "#LF-CrewRob_Holding", "#LF-CrewRob_Title", 4.0);
	}
}

//------------------------------------------------------------------------------------------------
//! "Take the money": the holder ends the job and the crew present is paid.
class LF_CrewRobSafeTakeAction : LF_CrewRobSafeAction
{
	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-CrewRob_ActionTake";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Allowed(pUserEntity))
			return;

		string refusal = LF_CrewRobSafe.TakeMoney(Safe(), MemberOf(pUserEntity));
		if (!refusal.IsEmpty())
			TellRefusal(pUserEntity, refusal);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_CrewRobSafe's statics (LF_StaticReset finds it by reflection).
class LF_CrewRobSafe_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_CrewRobSafe";
	}

	override void Apply()
	{
		LF_CrewRobSafe.ResetStatics();
	}
}
