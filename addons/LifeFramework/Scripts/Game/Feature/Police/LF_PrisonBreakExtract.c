//------------------------------------------------------------------------------------------------
//! Extraction of the prison break (#5317, BB-6 of #5215). When the escape phase starts the event picks
//! ONE point at random from the places of kind `prison-break-extract` (found through LF_Places, never
//! by coordinate). 300 s after the pick the driver and the car are at the point; an escapee next to the
//! car holds "Escape" for 5 s and is out for good: the sentence ends, the outcome `escaped` is
//! recorded for them (BB-8 reads it). Before the driver is there the hold is refused ("No car yet").
//!
//! No point placed at all is a broken input: it logs LF_Debug.Error and the break ends as "everyone
//! back in the cell" (the escapees are recaptured with no extra term, the event finishes).
//!
//! Server only. Session state: nothing here is saved (BB-9 holds the restart). The marker prefab
//! (LF_PrisonBreakExtractPoint) carries the place and the hold row; the car and driver look is BB-12,
//! the six real points are BB-11.
class LF_PrisonBreakExtract
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakRules.FEATURE
	static const string PLACE_KIND = "prison-break-extract";	// lf-fixed: the place kind the points register under
	static const int DRIVER_DELAY_SECONDS = 300;	// lf-fixed: the decided D-card value, the driver comes five minutes after the pick
	static const int HOLD_SECONDS = 5;	// lf-fixed: the hold length, mirrors Duration on the prefab row
	static const float NEAR_METERS = 8;	// lf-fixed: how close to the car an escapee must stand

	//! The outcome recorded for an escapee who got away (BB-8 reads it).
	static const string OUTCOME_ESCAPED = "escaped";

	// Refusal codes: a machine-readable reason, not player text. "" means the hold is accepted.
	static const string REFUSE_NOT_ESCAPEE = "not-escapee";
	static const string REFUSE_NO_POINT = "no-point";
	static const string REFUSE_WRONG_POINT = "wrong-point";
	static const string REFUSE_TOO_FAR = "too-far";
	static const string REFUSE_NO_CAR = "no-car";

	protected static EntityID s_PointId = EntityID.INVALID;
	protected static string s_sPointLabel;
	protected static int s_iPickedAt;
	protected static int s_iDriverDueAt;
	protected static bool s_bDriverLogged;
	protected static string s_sDriverSaid;
	//! Character key to the outcome recorded this break.
	protected static ref map<string, string> s_mOutcomes;
	//! Tests only: the pick index; negative picks at random.
	protected static int s_iSeedOverride = -1;
	//! Harness only (`prisonbreak tune lead`): the driver's lead time for this session; negative uses DRIVER_DELAY_SECONDS.
	protected static int s_iDriverDelayOverride = -1;
	//! True while a saved break resumes (LF_PrisonBreakEvent.ResumeSaved): the phase change picks nothing.
	protected static bool s_bResuming;

	//------------------------------------------------------------------------------------------------
	//! Server, from the resume of a saved break: while true the escape phase does not pick a point.
	static void SetResuming(bool resuming)
	{
		s_bResuming = resuming;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, string> Outcomes()
	{
		if (!s_mOutcomes)
			s_mOutcomes = new map<string, string>();

		return s_mOutcomes;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds from the pick to the driver: the decided five minutes, or the harness session's shorter lead.
	static int DriverDelaySeconds()
	{
		if (s_iDriverDelayOverride >= 0)
			return s_iDriverDelayOverride;

		return DRIVER_DELAY_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! Harness only: the driver's lead time for the next picks; negative goes back to the real one.
	static void SetDriverDelayForSession(int seconds)
	{
		s_iDriverDelayOverride = seconds;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: pick the place at `index` (modulo the count); negative goes back to random.
	static void SetSeedForTests(int index)
	{
		s_iSeedOverride = index;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the phase change: the escape phase picks the point, the end of the break clears it.
	static void OnPhase(int phase, int endsAt)
	{
		if (!Replication.IsServer())
			return;

		if (phase == LF_EPrisonBreakPhase.ESCAPE)
		{
			// A break resumed from a save keeps (and announces) its saved point: no new pick.
			if (s_bResuming)
				return;

			PickPoint(LF_PrisonBreakEvent.Now(), LF_PrisonBreakEvent.Prisoners());
			return;
		}

		if (phase == LF_EPrisonBreakPhase.NONE)
			ResetBreak();
	}

	//------------------------------------------------------------------------------------------------
	//! Picks one extraction point at random and starts the driver clock. With no point placed it logs an
	//! error and ends the break as everyone back in the cell.
	//! \param now Unix seconds.
	//! \param prisoners The members who count in this break; escapees among them go back to the cell
	//! when there is no point.
	//! \return The label of the picked point, "" when none could be picked.
	static string PickPoint(int now, notnull array<string> prisoners)
	{
		ResetBreak();
		array<IEntity> places = {};
		LF_Places.FindAll(PLACE_KIND, places);
		LF_PrisonBreakCompound.FilterPoints(places);	// the site keeps its own points (#5677)
		if (places.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("no extraction point is placed (kind %1): the break ends, everyone back in the cell", PLACE_KIND));
			EndAsBackInCell(prisoners);
			return "";
		}

		int index = s_iSeedOverride;
		if (index < 0)
			index = Math.RandomInt(0, places.Count());

		index = index % places.Count();
		IEntity point = places.Get(index);
		s_PointId = point.GetID();
		s_sPointLabel = LabelOf(point);
		s_iPickedAt = now;
		int delay = DriverDelaySeconds();
		s_iDriverDueAt = now + delay;
		s_bDriverLogged = false;
		LF_Debug.Info(FEATURE, string.Format("extraction point %1 of %2 picked; the driver is there at %3", s_sPointLabel, places.Count(), s_iDriverDueAt));
		LF_EventBus.Publish(LF_OnPrisonBreakExtractPicked.Create(s_sPointLabel, point.GetOrigin(), s_iDriverDueAt));
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(LogDriverArrived);
			GetGame().GetCallqueue().CallLater(LogDriverArrived, delay * 1000, false);
		}

		return s_sPointLabel;
	}

	//------------------------------------------------------------------------------------------------
	//! The place id from its component, else the entity name, else the entity id.
	protected static string LabelOf(notnull IEntity point)
	{
		LF_PlaceComponent place = LF_PlaceComponent.Cast(point.FindComponent(LF_PlaceComponent));
		if (place && !place.GetPlaceId().IsEmpty())
			return place.GetPlaceId();

		if (!point.GetName().IsEmpty())
			return point.GetName();

		return point.GetID().ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! The broken-input end: every escapee is recaptured with no extra term and the event finishes.
	protected static void EndAsBackInCell(notnull array<string> prisoners)
	{
		foreach (string uid : prisoners)
		{
			if (!LF_PrisonBreak.IsEscaped(uid))
				continue;

			LF_Jail.Recapture(uid, 0, null);
			LF_PrisonBreak.ClearEscaped(uid);
		}

		LF_PrisonBreakEvent.Finish("no-extraction-point");
	}

	//------------------------------------------------------------------------------------------------
	//! The call-queue note that the driver is at the point (the log line the proof reads).
	static void LogDriverArrived()
	{
		if (s_bDriverLogged || s_PointId == EntityID.INVALID)
			return;

		s_bDriverLogged = true;
		LF_Debug.Info(FEATURE, string.Format("the driver is at extraction point %1", s_sPointLabel));
	}

	//------------------------------------------------------------------------------------------------
	//! The label of the picked point, "" before a pick.
	static string PickedLabel()
	{
		return s_sPointLabel;
	}

	//------------------------------------------------------------------------------------------------
	//! The picked point's entity, null before a pick or when it is gone.
	static IEntity PickedEntity()
	{
		if (s_PointId == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(s_PointId);
	}

	//------------------------------------------------------------------------------------------------
	//! Unix second the driver is at the point, 0 before a pick.
	static int DriverDueAt()
	{
		return s_iDriverDueAt;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the driver and the car are at the point at `now`.
	static bool IsDriverThere(int now)
	{
		return s_iDriverDueAt > 0 && now >= s_iDriverDueAt;
	}

	//------------------------------------------------------------------------------------------------
	//! Why `uid` cannot get away at `point` now, or "" when they can. Pure: changes nothing.
	//! \param point The extraction point the hold row sits on.
	//! \param nearCar The escapee stands next to the car.
	static string Refuse(string uid, IEntity point, bool nearCar, int now)
	{
		if (uid.IsEmpty() || !LF_PrisonBreak.IsEscaped(uid))
			return REFUSE_NOT_ESCAPEE;

		if (s_PointId == EntityID.INVALID)
			return REFUSE_NO_POINT;

		if (!point || point.GetID() != s_PointId)
			return REFUSE_WRONG_POINT;

		if (!nearCar)
			return REFUSE_TOO_FAR;

		if (!IsDriverThere(now))
			return REFUSE_NO_CAR;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the finished 5 s hold. An accepted escape ends the sentence, clears the escaped status
	//! and records the outcome `escaped`. Every refusal is logged.
	//! \return "" when they got away, else the refusal code.
	static string TryEscape(string uid, IEntity point, bool nearCar, int now)
	{
		string refusal = Refuse(uid, point, nearCar, now);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("escape of %1 refused: %2", uid, refusal));
			return refusal;
		}

		Outcomes().Set(uid, OUTCOME_ESCAPED);
		LF_Jail.EndOnBail(uid);
		LF_PrisonBreak.ClearEscaped(uid);
		LF_Debug.Warn(FEATURE, string.Format("%1 got away at extraction point %2: outcome %3, sentence cleared", uid, s_sPointLabel, OUTCOME_ESCAPED));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the getaway driver says the line voiced for `key` at the extraction point, to whoever is
	//! within the dialogue's hear range. The speaker is the point itself (the car and the driver are not
	//! entities of their own). Only a refusal with a recorded line is spoken (a stranger asking, "Not
	//! you."), and the escape itself ("Get in."). The core names no dialogue: the point stays silent.
	//! Returns true when the line was sent.
	static bool DriverSays(IEntity point, string key)
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!point || !config || config.m_sDriverDialogue.IsEmpty())
			return false;

		// lf-spoken: #LF-PrisonBreakExtract_Done #LF-PrisonBreakExtract_NotEscapee
		if (!LF_Dialogue.AnnounceAs(point, config.m_sDriverDialogue, key))
			return false;

		s_sDriverSaid = key;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: what the driver says for the result of a finished hold: "Get in." for an escape ("" is
	//! no refusal), "Not you." for someone who is not an escapee, nothing for a refusal that only needs
	//! the toast (too far, no car yet). Returns true when he spoke.
	static bool DriverAnswers(IEntity point, string refusal)
	{
		if (refusal.IsEmpty())
			return DriverSays(point, "#LF-PrisonBreakExtract_Done");

		if (refusal == REFUSE_NOT_ESCAPEE)
			return DriverSays(point, "#LF-PrisonBreakExtract_NotEscapee");

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The key the driver last said this world, "" before any (tests and the log's proof).
	static string DriverSaid()
	{
		return s_sDriverSaid;
	}

	//------------------------------------------------------------------------------------------------
	//! The outcome recorded for `uid` this break, "" when none.
	static string OutcomeOf(string uid)
	{
		string outcome;
		if (s_mOutcomes)
			s_mOutcomes.Find(uid, outcome);

		return outcome;
	}

	//------------------------------------------------------------------------------------------------
	//! The break is over: the point, the driver clock and the outcomes go.
	protected static void ResetBreak()
	{
		s_PointId = EntityID.INVALID;
		s_sPointLabel = "";
		s_iPickedAt = 0;
		s_iDriverDueAt = 0;
		s_bDriverLogged = false;
		s_mOutcomes = null;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(LogDriverArrived);
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_sDriverSaid = "";
		ResetBreak();
		s_iSeedOverride = -1;
		s_iDriverDelayOverride = -1;
		s_bResuming = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakExtract's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakExtract_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakExtract";
	}

	override void Apply()
	{
		LF_PrisonBreakExtract.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The event's phase pair is written on every phase change: the extraction hears it there, so the
//! event file needs no hook.
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	override void LF_SetPrisonBreakPhase(int phase, int endsAt)
	{
		super.LF_SetPrisonBreakPhase(phase, endsAt);
		LF_PrisonBreakExtract.OnPhase(phase, endsAt);
	}
}

//------------------------------------------------------------------------------------------------
//! "Escape": the 5 s hold on the extraction point. The server decides; the toast says why a hold fails.
class LF_PrisonBreakEscapeAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		string uid = LF_Utils.GetPlayerUid(pUserEntity);
		bool nearCar = vector.Distance(pUserEntity.GetOrigin(), pOwnerEntity.GetOrigin()) <= LF_PrisonBreakExtract.NEAR_METERS;
		string refusal = LF_PrisonBreakExtract.TryEscape(uid, pOwnerEntity, nearCar, LF_PrisonBreakEvent.Now());
		LF_PrisonBreakExtract.DriverAnswers(pOwnerEntity, refusal);

		int playerId = 0;
		if (GetGame() && GetGame().GetPlayerManager())
			playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);

		if (playerId <= 0)
			return;

		LF_ENotificationType kind = LF_ENotificationType.WARNING;
		if (refusal.IsEmpty())
			kind = LF_ENotificationType.SUCCESS;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PrisonBreakExtract_Title", MessageFor(refusal), 4.0, kind);
	}

	//------------------------------------------------------------------------------------------------
	//! The localization key for a refusal code ("" is the escape itself).
	static string MessageFor(string refusal)
	{
		if (refusal.IsEmpty())
			return "#LF-PrisonBreakExtract_Done";

		if (refusal == LF_PrisonBreakExtract.REFUSE_NOT_ESCAPEE)
			return "#LF-PrisonBreakExtract_NotEscapee";

		if (refusal == LF_PrisonBreakExtract.REFUSE_TOO_FAR)
			return "#LF-PrisonBreakExtract_TooFar";

		return "#LF-PrisonBreakExtract_NoCar";
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-PrisonBreakExtract_Action";
		return true;
	}
}
