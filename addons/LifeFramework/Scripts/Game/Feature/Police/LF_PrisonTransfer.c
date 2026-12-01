//------------------------------------------------------------------------------------------------
//! Where a transfer run stands (#5657, DT-5 of #5644).
enum LF_EPrisonTransferState
{
	//! No run: the cell rule (LF_Custody's 5-minute window) holds the prisoner.
	NONE,
	//! An officer signed the transfer log; the prisoner is not in a vehicle yet.
	SIGNED,
	//! The prisoner sits in a vehicle on the way to the compound gate.
	IN_VEHICLE,
	//! The van reached the gate: the prisoner is at the Correctional Center.
	COMPLETE
}

//------------------------------------------------------------------------------------------------
//! One prisoner's transfer run. Plain values; server only. A run is not saved as a run: the
//! "prisontransfer" section (#5658) completes a run that had the prisoner in the van, and a run only
//! signed ends with the prisoner back under the cell rule.
class LF_PrisonTransferRun
{
	string m_sPrisonerUid;
	string m_sOfficerUid;
	int m_iState;
	//! Seconds since the log was signed.
	float m_fAge;
	//! Seconds spent signed but out of a vehicle.
	float m_fUnseated;
	//! Seconds in a row the officer has been away (off duty, offline or too far).
	float m_fAway;
}

//------------------------------------------------------------------------------------------------
//! The van run to the compound gate (#5657, D10). An officer signs the transfer log at the station
//! (LF_PrisonTransferLog), the prisoner takes a vehicle seat, and the officer drives to the
//! compound: arriving inside the `prison` place (LF_PrisonZone) with the prisoner seated completes
//! the run, and LF_Custody.StartTransfer moves their clock to the prison term.
//! While a run is on, LF_Jail neither pulls the prisoner back to the cell nor calls them an escapee,
//! and LF_Custody holds the 5-minute window. A run is abandoned when the officer goes off duty,
//! offline or more than 30 m from the prisoner for 15 s, the prisoner leaves custody, sits out of a vehicle too long, or the drive runs too long;
//! the prisoner then returns to the cell rule (pulled back, the window running again).
class LF_PrisonTransfer
{
	static const string FEATURE = "PrisonTransfer";
	//! Seconds a signed run may go with the prisoner out of a vehicle.
	static const int UNSEATED_LIMIT_SECONDS = 300; // lf-fixed: run rule of #5657, pinned by LF_Test_PrisonTransferRun
	//! Seconds a whole run may take from the signature to the gate.
	static const int RUN_LIMIT_SECONDS = 1200; // lf-fixed: run rule of #5657, pinned by LF_Test_PrisonTransferRun
	//! Metres the signing officer may be from the prisoner.
	static const float OFFICER_RANGE_METRES = 30; // lf-fixed: run rule of #5657, pinned by LF_Test_PrisonTransferRun
	//! Seconds in a row the officer may be away (a respawn, a door) before the run is abandoned.
	static const int AWAY_LIMIT_SECONDS = 15; // lf-fixed: run rule of #5657, pinned by LF_Test_PrisonTransferRun

	protected static ref array<ref LF_PrisonTransferRun> s_aRuns;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aRuns = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PrisonTransferRun Find(string prisonerUid)
	{
		if (!s_aRuns || prisonerUid.IsEmpty())
			return null;

		foreach (LF_PrisonTransferRun run : s_aRuns)
		{
			if (run.m_sPrisonerUid == prisonerUid)
				return run;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The run's state; NONE with no run.
	static LF_EPrisonTransferState GetState(string prisonerUid)
	{
		LF_PrisonTransferRun run = Find(prisonerUid);
		if (!run)
			return LF_EPrisonTransferState.NONE;

		return run.m_iState;
	}

	//------------------------------------------------------------------------------------------------
	//! A run is on (signed or driving): the cell's pull-back, the escape rule and the window wait.
	static bool IsRunning(string prisonerUid)
	{
		LF_PrisonTransferRun run = Find(prisonerUid);
		if (!run)
			return false;

		return run.m_iState == LF_EPrisonTransferState.SIGNED || run.m_iState == LF_EPrisonTransferState.IN_VEHICLE;
	}

	//------------------------------------------------------------------------------------------------
	//! Why the officer may not sign for this prisoner.
	//! \return A string key, or "" when the signature may go on.
	static string SignRefusal(string officerUid, bool officerOnDuty, string prisonerUid)
	{
		if (officerUid.IsEmpty() || !officerOnDuty)
			return "#LF-TransferLog_NotOnDuty";

		if (prisonerUid.IsEmpty() || !LF_Custody.AwaitsTransfer(prisonerUid))
			return "#LF-TransferLog_NotAwaiting";

		if (IsRunning(prisonerUid))
			return "#LF-TransferLog_AlreadySigned";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the officer signs the transfer log for the prisoner.
	//! \return True when the run started.
	static bool Sign(string officerUid, bool officerOnDuty, string prisonerUid)
	{
		string refusal = SignRefusal(officerUid, officerOnDuty, prisonerUid);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("log refused: officer %1 prisoner %2 (%3)", officerUid, prisonerUid, refusal));
			return false;
		}

		Drop(prisonerUid);
		if (!s_aRuns)
			s_aRuns = new array<ref LF_PrisonTransferRun>();

		LF_PrisonTransferRun run = new LF_PrisonTransferRun();
		run.m_sPrisonerUid = prisonerUid;
		run.m_sOfficerUid = officerUid;
		run.m_iState = LF_EPrisonTransferState.SIGNED;
		s_aRuns.Insert(run);
		LF_Debug.Info(FEATURE, string.Format("log signed: officer %1 transfers %2", officerUid, prisonerUid));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One step of a run with the world read for it (Tick reads it; a test gives it).
	//! \param officerNear The signing officer is online, on duty and within OFFICER_RANGE_METRES.
	//! \param seated The prisoner sits in a vehicle.
	//! \param atGate The prisoner is inside the `prison` place.
	//! \return The state after the step; NONE when the run was abandoned or there is none.
	static LF_EPrisonTransferState Step(string prisonerUid, float elapsedSeconds, bool officerNear, bool seated, bool atGate)
	{
		LF_PrisonTransferRun run = Find(prisonerUid);
		if (!run || run.m_iState == LF_EPrisonTransferState.COMPLETE)
			return GetState(prisonerUid);

		if (!LF_Jail.IsInCustody(prisonerUid) || LF_PrisonBreak.IsEscaped(prisonerUid))
		{
			Abandon(prisonerUid, "the prisoner left custody");
			return LF_EPrisonTransferState.NONE;
		}

		if (officerNear)
			run.m_fAway = 0;
		else
			run.m_fAway = run.m_fAway + elapsedSeconds;

		if (run.m_fAway > AWAY_LIMIT_SECONDS)
		{
			Abandon(prisonerUid, "the officer is off duty or away from the prisoner");
			return LF_EPrisonTransferState.NONE;
		}

		run.m_fAge = run.m_fAge + elapsedSeconds;
		if (run.m_fAge > RUN_LIMIT_SECONDS)
		{
			Abandon(prisonerUid, "the drive took too long");
			return LF_EPrisonTransferState.NONE;
		}

		if (!seated)
		{
			if (run.m_iState == LF_EPrisonTransferState.IN_VEHICLE)
				LF_Debug.Info(FEATURE, string.Format("%1 left the vehicle before the gate", prisonerUid));

			run.m_iState = LF_EPrisonTransferState.SIGNED;
			run.m_fUnseated = run.m_fUnseated + elapsedSeconds;
			if (run.m_fUnseated > UNSEATED_LIMIT_SECONDS)
			{
				Abandon(prisonerUid, "the prisoner was never put in a vehicle");
				return LF_EPrisonTransferState.NONE;
			}

			return run.m_iState;
		}

		if (run.m_iState == LF_EPrisonTransferState.SIGNED)
		{
			run.m_iState = LF_EPrisonTransferState.IN_VEHICLE;
			LF_Debug.Info(FEATURE, string.Format("%1 is in the vehicle, officer %2 drives", prisonerUid, run.m_sOfficerUid));
		}

		if (!atGate)
			return run.m_iState;

		// The run stops being a run first, so the custody move sees the plain cell rule state.
		run.m_iState = LF_EPrisonTransferState.COMPLETE;
		if (!LF_Custody.StartTransfer(prisonerUid, true))
		{
			Abandon(prisonerUid, "the custody move was refused at the gate");
			return LF_EPrisonTransferState.NONE;
		}

		LF_Debug.Info(FEATURE, string.Format("%1 arrived at the compound gate: transfer complete, remaining=%2", prisonerUid, LF_Jail.GetRemaining(prisonerUid)));
		LF_PlayerAccount account;
		IEntity officer = LF_PoliceUtils.FindPlayerEntityByUid(run.m_sOfficerUid, account);
		if (officer)
			LF_Utils.NotifyEntity(officer, "#LF-TransferLog_Complete", "#LF-TransferLog_Title", 4.0);

		// The transport bonus (#5659): once per completed run, inside the officer's hourly duty cap.
		LF_PrisonTransferPay.OnComplete(run.m_sOfficerUid, prisonerUid);

		// The property counter at the gate (#5660): the coverall on, the bag with the clerk.
		LF_PlayerAccount prisonerAccount;
		LF_PrisonProperty.ArriveAtGate(prisonerUid, LF_PoliceUtils.FindPlayerEntityByUid(prisonerUid, prisonerAccount));

		Drop(prisonerUid);
		return LF_EPrisonTransferState.COMPLETE;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends a run with the prisoner back under the cell rule.
	static void Abandon(string prisonerUid, string reason)
	{
		LF_PrisonTransferRun run = Find(prisonerUid);
		if (!run)
			return;

		LF_Debug.Warn(FEATURE, string.Format("run abandoned: %1 (%2); back to the cell rule", prisonerUid, reason));
		LF_PlayerAccount account;
		IEntity officer = LF_PoliceUtils.FindPlayerEntityByUid(run.m_sOfficerUid, account);
		if (officer)
			LF_Utils.NotifyEntity(officer, "#LF-TransferLog_Abandoned", "#LF-TransferLog_Title", 4.0);

		Drop(prisonerUid);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Drop(string prisonerUid)
	{
		if (!s_aRuns)
			return;

		for (int i = s_aRuns.Count() - 1; i >= 0; i--)
		{
			if (s_aRuns[i].m_sPrisonerUid == prisonerUid)
				s_aRuns.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server tick (LF_JailCellComponent, beside LF_Custody.Tick): reads each run's world and steps it.
	static void Tick(float elapsedSeconds)
	{
		if (!s_aRuns || s_aRuns.IsEmpty())
			return;

		array<string> uids = {};
		foreach (LF_PrisonTransferRun run : s_aRuns)
		{
			uids.Insert(run.m_sPrisonerUid);
		}

		foreach (string uid : uids)
		{
			LF_PrisonTransferRun current = Find(uid);
			if (!current)
				continue;

			LF_PlayerAccount officerAccount;
			IEntity officer = LF_PoliceUtils.FindPlayerEntityByUid(current.m_sOfficerUid, officerAccount);
			LF_PlayerAccount prisonerAccount;
			IEntity prisoner = LF_PoliceUtils.FindPlayerEntityByUid(uid, prisonerAccount);
			bool near = false;
			if (officer && prisoner && LF_PoliceUtils.IsOnDutyOfficer(officerAccount))
				near = vector.Distance(officer.GetOrigin(), prisoner.GetOrigin()) <= OFFICER_RANGE_METRES;

			bool atGate = false;
			if (prisoner)
				atGate = LF_PrisonZone.Contains(prisoner.GetOrigin());

			Step(uid, elapsedSeconds, near, IsSeated(prisoner), atGate);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The body sits in any vehicle seat. The prisoner climbs in themselves: the escort grab is for
	//! suspects, not serving prisoners.
	protected static bool IsSeated(IEntity body)
	{
		if (!body)
			return false;

		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;

		return access.IsInCompartment();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the prisoners an officer may sign for now, for the log screen.
	static void CollectAwaiting(notnull array<string> outUids, notnull array<string> outNames)
	{
		foreach (LF_CustodyRow row : LF_Custody.ExportAll())
		{
			if (!LF_Custody.AwaitsTransfer(row.m_sPlayerUid) || IsRunning(row.m_sPlayerUid))
				continue;

			LF_PlayerAccount account;
			IEntity body = LF_PoliceUtils.FindPlayerEntityByUid(row.m_sPlayerUid, account);
			string name = row.m_sPlayerUid;
			if (body)
				name = LF_Utils.GetCharacterName(body);

			outUids.Insert(row.m_sPlayerUid);
			outNames.Insert(name);
		}
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonTransfer's statics (LF_StaticReset finds it by reflection).
class LF_PrisonTransfer_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonTransfer";
	}

	override void Apply()
	{
		LF_PrisonTransfer.ResetStatics();
	}
}
