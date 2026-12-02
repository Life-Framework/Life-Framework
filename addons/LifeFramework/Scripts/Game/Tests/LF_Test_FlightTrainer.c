// red-proof: RED-OK licence/flight-trainer, 2026-11-30 `tools\cli test --no-build --red LF_Test_FlightTrainer` (the hook skips the
// take-out after the sheet): "the desk lends the trainer", "the trainer stands in the world" and "one trainer per student" fail.
// Hook off: green (--only).
//! licence/flight-trainer (#5295 gap, D7): the school trainer for the check flight. The desk refuses it
//! with no open check flight (not booked, or the sheet unpassed); once the sheet is passed it stands on
//! the hangar pad for that student only (the lock's job driver), is never owned (the hangar cannot put it
//! away) and never in the world save. One trainer per student; a second student is refused while the
//! pad is taken. The tick sends it back when the run ends (passed or failed), when it stands empty
//! LEFT_SECONDS (the run stays open and it can be taken again), and the pure rule covers the student
//! gone, off the course and wrecked.
//! The core sells no helicopter, so the test adds its own hangar row (a locked car stands in for the
//! airframe, as in vehicles/hangar-pad).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_FlightTrainer : LF_Test
{
	protected static const string UID = "lf-test-flight-trainer";
	protected static const string UID2 = "lf-test-flight-trainer-2";
	protected static const int PLAYER_ID = 4242;
	protected static const int PLAYER_ID2 = 4243;
	protected static const ResourceName CATALOG = "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "licence/flight-trainer";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_FlightCheck.ResetStatics();
		LF_FlightTrainer.ResetStatics();
		LF_Progression.Forget(UID);
		LF_Progression.Forget(UID2);
		AddRow();

		// The pure rule, in its order.
		float leash = 350;
		ctx.Equal(LF_EFlightTrainerEnd.NONE, LF_FlightTrainer.Judge(true, true, false, 10, 100, leash, 60), "an open run, student near, trainer whole: it stays");
		ctx.Equal(LF_EFlightTrainerEnd.RUN_OVER, LF_FlightTrainer.Judge(false, true, false, 0, 0, leash, 0), "a run that passed or failed sends the trainer back");
		ctx.Equal(LF_EFlightTrainerEnd.WRECKED, LF_FlightTrainer.Judge(true, true, true, 0, 0, leash, 0), "a wrecked trainer goes back");
		ctx.Equal(LF_EFlightTrainerEnd.GONE, LF_FlightTrainer.Judge(true, false, false, 0, 0, leash, 0), "a disconnected or dead student's trainer goes back");
		ctx.Equal(LF_EFlightTrainerEnd.AWAY, LF_FlightTrainer.Judge(true, true, false, 0, leash, leash, 0), "a trainer flown off the course goes back");
		ctx.Equal(LF_EFlightTrainerEnd.TIMEOUT, LF_FlightTrainer.Judge(true, true, false, 0, 0, leash, LF_FlightTrainer.LEND_SECONDS), "a trainer out past the lend goes back");
		ctx.Equal(LF_EFlightTrainerEnd.LEFT, LF_FlightTrainer.Judge(true, true, false, LF_FlightTrainer.LEFT_SECONDS, 0, leash, 0), "a trainer left empty goes back");
		ctx.True(LF_FlightTrainer.EndFailsCheck(LF_EFlightTrainerEnd.AWAY) && LF_FlightTrainer.EndFailsCheck(LF_EFlightTrainerEnd.WRECKED) && LF_FlightTrainer.EndFailsCheck(LF_EFlightTrainerEnd.TIMEOUT), "off the course, out too long or wrecked fails the check");		ctx.False(LF_FlightTrainer.EndFailsCheck(LF_EFlightTrainerEnd.LEFT) || LF_FlightTrainer.EndFailsCheck(LF_EFlightTrainerEnd.GONE), "left empty or a disconnect keeps the check open");

		IEntity padEntity = LF_Test_HangarPad.SpawnPad(ctx);
		IEntity student = LF_TestCharacterFixture.Spawn(ctx);
		IEntity student2 = LF_TestCharacterFixture.Spawn(ctx);
		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(padEntity);
		if (!hangar || !student || !student2)
		{
			ctx.NotNull(hangar, "the hangar prop carries LF_HangarPadComponent");
			Cleanup(padEntity, student, student2);
			return;
		}

		// No check flight open: refused, nothing spawned.
		ctx.Equal(LF_EFlightTrainer.NO_FLIGHT, LF_FlightTrainer.TakeOutFor(student, UID, PLAYER_ID), "with no booking the desk lends no trainer");
		ctx.Equal(LF_EFlightCheck.BOOKED, LF_FlightCheck.BookFor(null, UID, LF_TestCashWallet.Create(LF_FlightCheck.FEE, 100000), 0), "the student books the check");
		ctx.Equal(LF_EFlightTrainer.NO_FLIGHT, LF_FlightTrainer.TakeOutFor(student, UID, PLAYER_ID), "booked with the sheet unpassed: no trainer yet");
		ctx.Equal(0, LF_FlightTrainer.OutCount(), "a refusal spawns nothing");
		ctx.EqualStr("#LF-FlightTrainer_NoFlight", LF_FlightTrainer.AnswerKey(LF_EFlightTrainer.NO_FLIGHT), "the refusal is in words");

		array<int> right = {};
		LF_FlightCheck.CorrectAnswers(right);
		ctx.Equal(LF_EFlightCheck.SHEET_PASSED, LF_FlightCheck.SubmitSheet(UID, right), "the student passes the written sheet");

		// The act: the trainer comes out on the hangar pad for this student only.
		LF_EFlightTrainer outcome = LF_EFlightTrainer.FAILED;
		if (!RedProof())
			outcome = LF_FlightTrainer.TakeOutFor(student, UID, PLAYER_ID);

		ctx.Equal(LF_EFlightTrainer.OK, outcome, "with the sheet passed the desk lends the trainer");
		IEntity trainer = LF_FlightTrainer.TrainerOf(UID);
		ctx.NotNull(trainer, "the trainer stands in the world");
		if (trainer)
		{
			ctx.True(vector.DistanceXZ(trainer.GetOrigin(), padEntity.GetOrigin()) < 40, "the trainer stands at the hangar pad");
			LF_VehicleLockComponent trainerLock = LF_Component<LF_VehicleLockComponent>.Find(trainer);
			ctx.NotNull(trainerLock, "the trainer carries a lock");
			if (trainerLock)
				ctx.Equal(PLAYER_ID, trainerLock.GetJobDriverPlayerId(), "only the student may fly the trainer");

			ctx.False(LF_VehicleWorldSave.IsSaved(trainer), "the trainer is not in the world save (a restart leaves nothing)");
			ctx.EqualStr(UID, LF_FlightTrainer.StudentOf(trainer), "the trainer names its student");
		}

		ctx.Equal(0, LF_VehicleOwnership.InWorldFor(UID).Count(), "the trainer is not owned: no garage, sale, tow or impound can take it");
		string vehicleId;
		string reasonKey;
		ctx.Equal(LF_EHangarResult.REFUSED, LF_HangarPad.PutAway(hangar, UID, vehicleId, reasonKey), "the hangar cannot put the trainer away");
		ctx.Equal(LF_EFlightTrainer.ALREADY_OUT, LF_FlightTrainer.TakeOutFor(student, UID, PLAYER_ID), "one trainer per student");

		// A second student with an open flight is refused while the pad is taken.
		LF_FlightCheck.BookFor(null, UID2, LF_TestCashWallet.Create(LF_FlightCheck.FEE, 100000), 0);
		LF_FlightCheck.SubmitSheet(UID2, right);
		ctx.Equal(LF_EFlightTrainer.PAD_BUSY, LF_FlightTrainer.TakeOutFor(student2, UID2, PLAYER_ID2), "a second trainer is refused while the pad is taken");
		ctx.Equal(1, LF_FlightTrainer.OutCount(), "only one trainer is out");

		// Nobody plays the student's body here (the fixture has no player: a disconnect): it goes back, the run stays open.
		LF_FlightTrainer.TickOne(UID, LF_JobGuards.Now());
		ctx.False(LF_FlightTrainer.HasTrainer(UID), "a trainer whose student is gone goes back to the school");
		ctx.True(LF_FlightCheck.IsRunning(UID), "the check flight stays open after the trainer went back");

		// The run ends (here failed): the trainer goes back on the next tick.
		ctx.Equal(LF_EFlightTrainer.OK, LF_FlightTrainer.TakeOutFor(student, UID, PLAYER_ID), "the student takes the trainer out again");
		LF_FlightCheck.FailGate(UID);
		LF_FlightTrainer.TickOne(UID, LF_JobGuards.Now());
		ctx.False(LF_FlightTrainer.HasTrainer(UID), "the trainer goes back when the check flight ends");
		ctx.EqualStr("#LF-FlightTrainer_EndFailed", LF_FlightTrainer.EndKey(LF_EFlightTrainerEnd.RUN_OVER, UID), "a failed run tells the student in words");

		Cleanup(padEntity, student, student2);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Cleanup(IEntity padEntity, IEntity student, IEntity student2)
	{
		LF_FlightTrainer.Return(UID);
		LF_FlightTrainer.Return(UID2);
		LF_FlightTrainer.ResetStatics();
		LF_FlightCheck.ResetStatics();
		LF_Progression.Forget(UID);
		LF_Progression.Forget(UID2);
		LF_TestCharacterFixture.Delete(student);
		LF_TestCharacterFixture.Delete(student2);
		LF_TestCharacterFixture.Delete(padEntity);
		LF_VehiclePricesConfig.Reload();
	}

	//------------------------------------------------------------------------------------------------
	//! The hangar row the pack would carry; a locked car is the airframe.
	protected static void AddRow()
	{
		LF_VehiclePricesConfig config = LF_VehiclePricesConfig.Get();
		if (!config || !config.m_aVehicles)
			return;

		LF_VehiclePriceEntry entry = LF_VehiclePriceEntry.Make(CATALOG, LF_VehicleCatalog.S105_LOCKED, 14000);
		entry.m_sLotId = LF_HangarPad.DEFAULT_LOT_ID;
		entry.m_sCapacityClass = "helicopter";
		entry.m_sNameKey = "#LF-Vehicle_UH1HCivil";
		config.m_aVehicles.InsertAt(entry, 0);
	}
}
