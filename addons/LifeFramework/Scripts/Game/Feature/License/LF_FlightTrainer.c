//------------------------------------------------------------------------------------------------
//! The school trainer for the pilot check flight (#5295 gap, decision D7). A newcomer has no helicopter
//! and the hangar sells one only with the licence, so once the $750 booking and the written sheet are
//! passed the flight school desk offers "Take the trainer out": the hangar's own helicopter (its
//! catalogue row, LF_HangarPad.OfferFor) stands on the hangar pad, and only that student may fly it
//! (the lock's job driver). The core names no airframe and no coordinate: the pack's hangar row and
//! placed pad decide both.
//!
//! The trainer is never owned and never saved: no ownership record (so no garage, sale, hangar put
//! away, tow or impound can take it, they all work on owned records), and held out of the engine's
//! world save, so a restart leaves nothing. A server tick sends it back to the school:
//!   RUN_OVER  the check flight passed or failed (the student is put out first)
//!   LEFT      nobody sat in it for LEFT_SECONDS (the run stays open; take it out again)
//!   GONE      the student's body is gone or dead: a disconnect or a death (the run stays open)
//!   AWAY      it flew AWAY_METRES from the pad: off the course, the check fails
//!   WRECKED   destroyed or deleted: the check fails
//! One trainer per student; the desk refuses while the pad is taken.
//------------------------------------------------------------------------------------------------
enum LF_EFlightTrainer
{
	//! The trainer stands on the pad for this student.
	OK,
	//! No check flight is open: not booked, or the written sheet is not passed yet.
	NO_FLIGHT,
	//! This student already has a trainer out.
	ALREADY_OUT,
	//! Something stands on the hangar pad.
	PAD_BUSY,
	//! No hangar, no hangar row, or the airframe would not spawn with a lock.
	UNAVAILABLE,
	FAILED
}

//------------------------------------------------------------------------------------------------
//! Why a trainer goes back to the school on the tick.
enum LF_EFlightTrainerEnd
{
	NONE,
	RUN_OVER,
	LEFT,
	GONE,
	AWAY,
	WRECKED
}

//------------------------------------------------------------------------------------------------
//! One trainer out: the aircraft, the student's body, the pad it left and since when nobody sat in it.
class LF_FlightTrainerRow : Managed
{
	EntityID m_Trainer = EntityID.INVALID;
	EntityID m_Student = EntityID.INVALID;
	vector m_vPad;
	float m_fEmptySince;
	//! Ticks spent putting the student out after the run ended.
	int m_iPutOutTicks;
}

//------------------------------------------------------------------------------------------------
//! The repeating call's target (a call queue needs an instance).
class LF_FlightTrainerClock
{
	//------------------------------------------------------------------------------------------------
	void Tick()
	{
		LF_FlightTrainer.Tick();
	}
}

//------------------------------------------------------------------------------------------------
class LF_FlightTrainer
{
	static const string FEATURE = "License";
	static const string TITLE_KEY = "#LF-FlightDesk_Title";
	static const float LEFT_SECONDS = 180;		// lf-fixed: three minutes out of the trainer and it goes back
	static const float AWAY_METRES = 2500;		// lf-fixed: the course is on the apron; this far is off the course
	static const int TICK_MS = 1000;			// lf-fixed: the watcher's rate; minute limits need no finer
	static const int PUT_OUT_TICKS = 5;		// lf-fixed: seconds to let a remote client step out before the trainer goes

	protected static ref map<string, ref LF_FlightTrainerRow> s_mOut;
	protected static ref LF_FlightTrainerClock s_Clock;
	protected static bool s_bTicking;

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_FlightTrainerRow> Out()
	{
		if (!s_mOut)
			s_mOut = new map<string, ref LF_FlightTrainerRow>();

		return s_mOut;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the desk row: the student's own account and player id.
	static LF_EFlightTrainer TakeOut(IEntity user)
	{
		if (!user)
			return LF_EFlightTrainer.FAILED;

		return TakeOutFor(user, LF_Utils.GetPlayerUID(user), LF_PlayerInteraction.PlayerIdOf(user));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: put the hangar's helicopter on the hangar pad as `uid`'s trainer; only `playerId` may fly
	//! it. Refused with no open check flight, a trainer already out, the pad taken, or no hangar row.
	static LF_EFlightTrainer TakeOutFor(IEntity user, string uid, int playerId)
	{
		if (!Replication.IsServer() || !user || uid.IsEmpty())
			return LF_EFlightTrainer.FAILED;

		if (LF_FlightCheck.NextGate(uid) < 0)
		{
			LF_Debug.Info(FEATURE, string.Format("trainer refused for %1: no check flight open (book and pass the sheet first)", uid));
			return LF_EFlightTrainer.NO_FLIGHT;
		}

		if (HasTrainer(uid))
		{
			LF_Debug.Info(FEATURE, string.Format("trainer refused for %1: one is already out", uid));
			return LF_EFlightTrainer.ALREADY_OUT;
		}

		LF_HangarPadComponent hangar = LF_HangarPadComponent.Find(LF_HangarPad.DEFAULT_LOT_ID);
		if (!hangar)
		{
			LF_Debug.Error(FEATURE, "trainer refused: no hangar is placed (LF_HangarPadComponent, lot 'hangar')");
			return LF_EFlightTrainer.UNAVAILABLE;
		}

		LF_VehicleOffer offer = LF_HangarPad.OfferFor(hangar.GetLotId());
		if (!offer)
		{
			LF_Debug.Error(FEATURE, string.Format("trainer refused: the hangar '%1' has no catalogue row", hangar.GetLotId()));
			return LF_EFlightTrainer.UNAVAILABLE;
		}

		vector origin;
		vector angles;
		if (!LF_VehicleSpawnPointComponent.FindFreePad(hangar.GetLotId(), origin, angles))
		{
			LF_Debug.Info(FEATURE, string.Format("trainer refused for %1: the hangar pad is taken", uid));
			return LF_EFlightTrainer.PAD_BUSY;
		}

		ResourceName prefab = offer.GetSpawnPrefab();
		if (prefab.IsEmpty())
			prefab = offer.GetPrefab();

		IEntity trainer = LF_Utils.SpawnEntityPrefab(prefab, origin, angles);
		if (!trainer)
		{
			LF_Debug.Error(FEATURE, string.Format("trainer refused: %1 did not spawn", prefab));
			return LF_EFlightTrainer.UNAVAILABLE;
		}

		// Only the student flies it: without a lock anyone could, so no lock is no trainer.
		LF_VehicleLockComponent trainerLock = LF_Component<LF_VehicleLockComponent>.Find(trainer);
		if (!trainerLock)
		{
			LF_Debug.Error(FEATURE, string.Format("trainer refused: %1 has no LF_VehicleLockComponent", prefab));
			SCR_EntityHelper.DeleteEntityAndChildren(trainer);
			return LF_EFlightTrainer.UNAVAILABLE;
		}

		trainerLock.SetJobDriver(playerId);
		// Session state, never a saved vehicle: a restart leaves nothing behind.
		LF_VehicleWorldSave.Hold(trainer);

		LF_FlightTrainerRow row = new LF_FlightTrainerRow();
		row.m_Trainer = trainer.GetID();
		row.m_Student = user.GetID();
		row.m_vPad = origin;
		row.m_fEmptySince = LF_JobGuards.Now();
		Out().Set(uid, row);
		StartTicking();
		LF_Debug.Info(FEATURE, string.Format("trainer out: %1 (player %2) has %3 on the hangar pad", uid, playerId, prefab));
		return LF_EFlightTrainer.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure rule: does a trainer go back now? Checked in this order.
	//! \param runOpen The student's check flight is still open.
	//! \param studentHere The student's body exists and is alive.
	//! \param wrecked The trainer is destroyed or gone.
	//! \param emptySeconds How long nobody has sat in it.
	//! \param padMetres Its distance from the pad it left.
	static LF_EFlightTrainerEnd Judge(bool runOpen, bool studentHere, bool wrecked, float emptySeconds, float padMetres)
	{
		if (!runOpen)
			return LF_EFlightTrainerEnd.RUN_OVER;

		if (wrecked)
			return LF_EFlightTrainerEnd.WRECKED;

		if (!studentHere)
			return LF_EFlightTrainerEnd.GONE;

		if (padMetres >= AWAY_METRES)
			return LF_EFlightTrainerEnd.AWAY;

		if (emptySeconds >= LEFT_SECONDS)
			return LF_EFlightTrainerEnd.LEFT;

		return LF_EFlightTrainerEnd.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the end fails the check flight (the others leave it open to take the trainer out again).
	static bool EndFailsCheck(LF_EFlightTrainerEnd end)
	{
		return end == LF_EFlightTrainerEnd.AWAY || end == LF_EFlightTrainerEnd.WRECKED;
	}

	//------------------------------------------------------------------------------------------------
	static bool HasTrainer(string uid)
	{
		return Out().Contains(uid);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The trainer of `uid`, or null.
	static IEntity TrainerOf(string uid)
	{
		LF_FlightTrainerRow row = Out().Get(uid);
		if (!row || !GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(row.m_Trainer);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The student whose trainer this is, or "" when it is not a trainer.
	static string StudentOf(IEntity vehicle)
	{
		if (!vehicle || !s_mOut)
			return "";

		EntityID id = vehicle.GetID();
		foreach (string uid, LF_FlightTrainerRow row : s_mOut)
		{
			if (row.m_Trainer == id)
				return uid;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static int OutCount()
	{
		return Out().Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Server tick: every trainer out against the rules.
	static void Tick()
	{
		if (!s_mOut)
		{
			StopTicking();
			return;
		}

		array<string> accounts = {};
		foreach (string uid, LF_FlightTrainerRow row : s_mOut)
			accounts.Insert(uid);

		foreach (string uid : accounts)
			TickOne(uid, LF_JobGuards.Now());

		if (Out().IsEmpty())
			StopTicking();
	}

	//------------------------------------------------------------------------------------------------
	//! One trainer at `now` (seconds, LF_JobGuards.Now). Public for tests.
	static void TickOne(string uid, float now)
	{
		LF_FlightTrainerRow row = Out().Get(uid);
		if (!row || !GetGame() || !GetGame().GetWorld())
			return;

		IEntity trainer = GetGame().GetWorld().FindEntityByID(row.m_Trainer);
		IEntity student = GetGame().GetWorld().FindEntityByID(row.m_Student);
		bool studentHere = student && !IsDead(student);
		bool wrecked = !trainer || IsWrecked(trainer);
		float padMetres = 0;
		if (trainer)
			padMetres = vector.Distance(trainer.GetOrigin(), row.m_vPad);

		if (trainer && LF_StolenVehicles.HasOccupant(trainer))
			row.m_fEmptySince = now;

		LF_EFlightTrainerEnd end = Judge(LF_FlightCheck.IsRunning(uid), studentHere, wrecked, now - row.m_fEmptySince, padMetres);
		if (end == LF_EFlightTrainerEnd.NONE)
			return;

		// The run is over with the student still seated (the last gate is flown sitting): step them out
		// first; a remote client takes a moment, then the trainer goes anyway.
		if (trainer && student && Seated(student, trainer) && row.m_iPutOutTicks < PUT_OUT_TICKS)
		{
			row.m_iPutOutTicks = row.m_iPutOutTicks + 1;
			PutOut(student, trainer);
			return;
		}

		if (EndFailsCheck(end))
			LF_FlightCheck.FailGate(uid);

		LF_Debug.Info(FEATURE, string.Format("trainer back: %1's trainer goes back to the school (%2)", uid, typename.EnumToString(LF_EFlightTrainerEnd, end)));
		if (student)
			LF_Utils.NotifyEntity(student, EndKey(end, uid), TITLE_KEY, 6.0, EndArg(end, uid));

		Return(uid);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsWrecked(notnull IEntity trainer)
	{
		DamageManagerComponent damage = DamageManagerComponent.Cast(trainer.FindComponent(DamageManagerComponent));
		return damage && damage.GetState() == EDamageState.DESTROYED;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsDead(IEntity entity)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character)
			return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		return controller && controller.GetLifeState() == ECharacterLifeState.DEAD;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Seated(notnull IEntity student, notnull IEntity trainer)
	{
		return SCR_CompartmentAccessComponent.GetVehicleIn(student) == trainer;
	}

	//------------------------------------------------------------------------------------------------
	//! Out beside the trainer: a body this machine owns steps out here; a remote one is moved by its owner.
	protected static void PutOut(notnull IEntity student, notnull IEntity trainer)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(student);
		if (!character)
			return;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return;

		vector transform[4];
		character.GetWorldTransform(transform);
		vector beside = trainer.GetOrigin() - trainer.GetTransformAxis(0).Normalized() * 3.5;
		beside[1] = GetGame().GetWorld().GetSurfaceY(beside[0], beside[2]);
		transform[3] = beside;

		RplComponent rpl = RplComponent.Cast(character.FindComponent(RplComponent));
		if (!rpl || rpl.IsOwner())
		{
			access.GetOutVehicle_NoDoor(transform, false, true);
			return;
		}

		SCR_EditableCharacterComponent editable = SCR_EditableCharacterComponent.Cast(character.FindComponent(SCR_EditableCharacterComponent));
		if (editable)
			editable.SetTransform(transform);
		else
			LF_Debug.Warn(FEATURE, "trainer back: the student cannot be put out (no SCR_EditableCharacterComponent)");
	}

	//------------------------------------------------------------------------------------------------
	//! The trainer goes: deleted, and the row dropped.
	static void Return(string uid)
	{
		LF_FlightTrainerRow row = Out().Get(uid);
		if (!row)
			return;

		Out().Remove(uid);
		if (GetGame() && GetGame().GetWorld())
		{
			IEntity trainer = GetGame().GetWorld().FindEntityByID(row.m_Trainer);
			if (trainer)
				SCR_EntityHelper.DeleteEntityAndChildren(trainer);
		}

		LF_Debug.Info(FEATURE, string.Format("trainer back: %1's trainer is deleted", uid));
	}

	//------------------------------------------------------------------------------------------------
	static string AnswerKey(LF_EFlightTrainer outcome)
	{
		switch (outcome)
		{
			case LF_EFlightTrainer.OK: return "#LF-FlightTrainer_Out";
			case LF_EFlightTrainer.NO_FLIGHT: return "#LF-FlightTrainer_NoFlight";
			case LF_EFlightTrainer.ALREADY_OUT: return "#LF-FlightTrainer_AlreadyOut";
			case LF_EFlightTrainer.PAD_BUSY: return "#LF-FlightTrainer_PadBusy";
		}

		return "#LF-FlightTrainer_Unavailable";
	}

	//------------------------------------------------------------------------------------------------
	static string EndKey(LF_EFlightTrainerEnd end, string uid)
	{
		switch (end)
		{
			case LF_EFlightTrainerEnd.RUN_OVER:
			{
				if (LF_FlightCheck.LastFailedGate(uid) >= 0)
					return "#LF-FlightTrainer_EndFailed";

				return "#LF-FlightTrainer_EndPassed";
			}
			case LF_EFlightTrainerEnd.LEFT: return "#LF-FlightTrainer_EndLeft";
			case LF_EFlightTrainerEnd.AWAY: return "#LF-FlightTrainer_EndAway";
			case LF_EFlightTrainerEnd.WRECKED: return "#LF-FlightTrainer_EndWrecked";
		}

		return "#LF-FlightTrainer_EndGone";
	}

	//------------------------------------------------------------------------------------------------
	//! The end toast's %1: the gate number a failed run was on, or the minutes of the idle limit.
	static string EndArg(LF_EFlightTrainerEnd end, string uid)
	{
		if (end == LF_EFlightTrainerEnd.RUN_OVER && LF_FlightCheck.LastFailedGate(uid) >= 0)
			return (LF_FlightCheck.LastFailedGate(uid) + 1).ToString();

		if (end == LF_EFlightTrainerEnd.LEFT)
			return Math.Round(LEFT_SECONDS / 60).ToString();

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void StartTicking()
	{
		if (s_bTicking || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bTicking = true;
		if (!s_Clock)
			s_Clock = new LF_FlightTrainerClock();

		GetGame().GetCallqueue().CallLater(s_Clock.Tick, TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void StopTicking()
	{
		if (!s_bTicking)
			return;

		s_bTicking = false;
		if (GetGame() && GetGame().GetCallqueue() && s_Clock)
			GetGame().GetCallqueue().Remove(s_Clock.Tick);
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		StopTicking();
		s_mOut = null;
		s_Clock = null;
	}
}

//------------------------------------------------------------------------------------------------
//! The desk's second row: "Take the trainer out". Shown while the License system is on; a student with
//! no open check flight is refused in words, like the booking row.
class LF_FlightTrainerAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled(LF_LicenseGate.SYSTEM);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		if (LF_Systems.Refuses(LF_LicenseGate.SYSTEM, "LF_FlightTrainerAction"))
			return;

		LF_EFlightTrainer outcome = LF_FlightTrainer.TakeOut(pUserEntity);
		LF_ENotificationType type = LF_ENotificationType.WARNING;
		if (outcome == LF_EFlightTrainer.OK)
			type = LF_ENotificationType.INFO;

		LF_NotificationManagerComponent.NotifyPlayer(LF_PlayerInteraction.PlayerIdOf(pUserEntity), LF_FlightTrainer.TITLE_KEY, LF_FlightTrainer.AnswerKey(outcome), 6.0, type);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = LF_Terms.Text("#LF-FlightTrainer_Action");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_FlightTrainer's statics (LF_StaticReset finds it by reflection).
class LF_FlightTrainer_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_FlightTrainer";
	}

	override void Apply()
	{
		LF_FlightTrainer.ResetStatics();
	}
}
