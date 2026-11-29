// red-proof: RED-OK licence/flight-check-gate (fails with the hook on, 57 assertions), observed 2026-11-29 with `tools\cli test --no-build --red LF_Test_FlightCheckGate`: with Configure skipped no marker is in LF_Places, so `crossing gate 2 before the hover fails the run (expected 5, got 6)` and every gate check fails. Hook off: green (--only).
//! licence/flight-check-gate (#5342): the four check-flight markers are found through LF_Places by
//! order; a helicopter's state (height, inside the radius, speed, grounded, engine) fed to the course
//! meets lift off, a held hover, the cross and the landing in turn and the last grants PILOT; a parked
//! helicopter on the pad before lift off meets nothing; a marker flown out of order fails the run and
//! names the gate that was due. The shipped seizure rules take PILOT.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_FlightCheckGate : LF_Test
{
	protected static const ResourceName GATE = "{ABD59ED9FF9F2BEC}Prefabs/Props/License/LF_FlightCheckGate.et";
	protected static const string UID_A = "lf-test-flight-gate-a";
	protected static const string UID_B = "lf-test-flight-gate-b";
	protected static const float SPACING = 100;
	protected static const float RADIUS = 15;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "licence/flight-check-gate";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAt(vector transform[4], vector at)
	{
		Resource res = Resource.Load(GATE);
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixCopy(transform, params.Transform);
		params.Transform[3] = at;
		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	protected void Open(LF_TestContext ctx, string uid)
	{
		LF_TestCashWallet wallet = LF_TestCashWallet.Create(LF_FlightCheck.FEE, 100000);
		array<int> right = {};
		LF_FlightCheck.CorrectAnswers(right);
		ctx.Equal(LF_EFlightCheck.BOOKED, LF_FlightCheck.BookFor(null, uid, wallet, 0), uid + ": booked");
		ctx.Equal(LF_EFlightCheck.SHEET_PASSED, LF_FlightCheck.SubmitSheet(uid, right), uid + ": the sheet passes");
	}

	//------------------------------------------------------------------------------------------------
	protected LF_EFlightCheck Feed(string uid, vector at, float height, float speed, bool grounded, bool engineOn, float dt, out int gate)
	{
		LF_FlightGateState state = LF_FlightGateState.Make(at, height, speed, grounded, engineOn);
		return LF_FlightCheckGateComponent.FeedCourse(null, uid, state, dt, gate);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_Progression.Forget(UID_A);
		LF_Progression.Forget(UID_B);
		LF_FlightCheck.ResetStatics();

		IEntity anchor = LF_TestCharacterFixture.Spawn(ctx);
		if (!anchor)
			return;

		vector base[4];
		anchor.GetTransform(base);
		LF_TestCharacterFixture.Delete(anchor);

		array<IEntity> gates = {};
		array<vector> spots = {};
		for (int order = 0; order < LF_FlightCheck.GATE_COUNT; order++)
		{
			vector spot = base[3] + Vector(order * SPACING, 0, 80);
			IEntity gate = SpawnAt(base, spot);
			ctx.NotNull(gate, "marker " + order.ToString() + " spawned");
			if (!gate)
			{
				Cleanup(gates);
				return;
			}

			gates.Insert(gate);
			spots.Insert(spot);
			LF_FlightCheckGateComponent component = LF_FlightCheckGateComponent.Cast(gate.FindComponent(LF_FlightCheckGateComponent));
			ctx.NotNull(component, "marker " + order.ToString() + " carries the gate component");
			if (!component)
			{
				Cleanup(gates);
				return;
			}

			if (!RedProof())
				component.Configure(order, RADIUS);

			ctx.True(LF_FlightCheckGateComponent.Find(order) == component, "marker " + order.ToString() + " is found through LF_Places by its order");
		}

		// A full run.
		Open(ctx, UID_A);
		int gate;
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[3], 0, 0, true, false, 1, gate), "parked on the pad before lift off meets nothing");
		ctx.Equal(-1, gate, "no gate met while parked");
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[0], 2, 1, false, true, 1, gate), "two metres up is not a lift off yet");
		ctx.Equal(LF_EFlightCheck.GATE_OK, Feed(UID_A, spots[0], 6, 2, false, true, 1, gate), "six metres up lifts off");
		ctx.Equal(0, gate, "lift off is gate 0");

		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[1], 20, 1, false, true, 2, gate), "two seconds of hover are not enough");
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[1], 20, 8, false, true, 2, gate), "too fast breaks the hover");
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[1], 20, 1, false, true, 2, gate), "the hold starts again after the break");
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[1] + Vector(RADIUS + 5, 0, 0), 20, 1, false, true, 2, gate), "outside the radius is no hover");
		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[1], 20, 1, false, true, 2, gate), "two seconds again");
		ctx.Equal(LF_EFlightCheck.GATE_OK, Feed(UID_A, spots[1], 20, 1, false, true, 2, gate), "a held hover inside the radius meets gate 1");
		ctx.Equal(1, gate, "the hover is gate 1");

		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[2] + Vector(RADIUS + 5, 0, 0), 40, 30, false, true, 1, gate), "flying past outside the radius is no cross");
		ctx.Equal(LF_EFlightCheck.GATE_OK, Feed(UID_A, spots[2] + Vector(5, 0, 0), 40, 30, false, true, 1, gate), "flying through the radius crosses gate 2");
		ctx.Equal(2, gate, "the cross is gate 2");

		ctx.Equal(LF_EFlightCheck.NO_RUN, Feed(UID_A, spots[3], 0, 0, true, true, 1, gate), "on the pad with the engine running is not landed");
		ctx.Equal(LF_EFlightCheck.PASSED, Feed(UID_A, spots[3], 0, 0, true, false, 1, gate), "on the pad, stopped, engine off: the check passes");
		ctx.Equal(3, gate, "the landing is gate 3");
		ctx.True(LF_FlightCheck.HoldsPilotLicence(null, UID_A), "a full run grants PILOT");

		// Out of order: the cross before the hover fails and names the hover.
		Open(ctx, UID_B);
		Feed(UID_B, spots[0], 6, 2, false, true, 1, gate);
		ctx.Equal(LF_EFlightCheck.FAILED_GATE, Feed(UID_B, spots[2], 40, 30, false, true, 1, gate), "crossing gate 2 before the hover fails the run");
		ctx.Equal(2, gate, "the gate flown is gate 2");
		ctx.Equal(1, LF_FlightCheck.LastFailedGate(UID_B), "the failure names gate 1, the one that was due");
		ctx.False(LF_FlightCheck.HoldsPilotLicence(null, UID_B), "a failed flight grants nothing");

		// The seizure rules take PILOT.
		LF_LicenceSeizureRules.ResetStatics();
		ctx.True(LF_LicenceSeizureRules.BanDays({"#LF-Offence_DrunkDriving"}, LF_ELicenseType.PILOT) > 0, "drunk driving takes the pilot licence");
		LF_LicenceSeizureRules.ResetStatics();

		Cleanup(gates);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup(array<IEntity> gates)
	{
		foreach (IEntity gate : gates)
		{
			if (gate)
				SCR_EntityHelper.DeleteEntityAndChildren(gate);
		}

		for (int order = 0; order < LF_FlightCheck.GATE_COUNT; order++)
			LF_Places.Unregister(LF_FlightCheckGateComponent.PLACE_KIND, LF_Places.OrderedId(LF_FlightCheckGateComponent.COURSE_ID, order));

		LF_FlightCheck.ResetStatics();
		LF_Progression.Forget(UID_A);
		LF_Progression.Forget(UID_B);
	}
}
