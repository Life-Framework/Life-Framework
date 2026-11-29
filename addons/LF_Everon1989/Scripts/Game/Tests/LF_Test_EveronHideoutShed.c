// red-proof: RED-OK everon/hideout-shed (fails with the hook on, 10 assertions), 2026-11-29 `tools/cli test --no-build --red LF_Test_EveronHideoutShed`: the hook skips the pad lookup, so `the farm shed pad resolves` fails; hook off: green (--only, 11 assertions).
//! #5417 (HO-9b) in game, under the Everon 1989 header (pack leg): the farm compound garage kit placed in the pack
//! grid is wired. The bench carries the garage component for the farm hideout and the pad id the lot-style spawn
//! point answers to; that pad resolves to a free spot inside the shed's open bay, and a car placed there with the
//! pad's angles points out of the open front. The lease board names the same hideout. The test spawns nothing.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronHideoutShed : LF_Test
{
	static const string SHED = "Grid_slice_ho_9_Shed";
	static const string BENCH = "Grid_slice_ho_9_Bench";
	static const string BOARD = "Grid_slice_ho_9_LeaseBoard";
	static const string PAD = "farm_compound_shed";
	static const string HIDEOUT = "farm_compound";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/hideout-shed";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		BaseWorld world = GetGame().GetWorld();
		IEntity shed = world.FindEntityByName(SHED);
		IEntity bench = world.FindEntityByName(BENCH);
		IEntity board = world.FindEntityByName(BOARD);
		ctx.NotNull(shed, "the farm shed is placed");
		ctx.NotNull(bench, "the garage bench is placed");
		ctx.NotNull(board, "the lease board is placed");
		if (!shed || !bench || !board)
			return;

		LF_HideoutGarageComponent garage = LF_Component<LF_HideoutGarageComponent>.Find(bench);
		ctx.NotNull(garage, "the bench carries the hideout garage component");
		if (garage)
		{
			ctx.EqualStr(HIDEOUT, garage.GetHideoutId(), "the bench belongs to the farm compound");
			ctx.EqualStr(PAD, garage.GetPadId(), "the bench names the farm shed pad");
		}

		LF_HideoutLeaseBoardComponent lease = LF_Component<LF_HideoutLeaseBoardComponent>.Find(board);
		ctx.NotNull(lease, "the lease board carries the lease board component");
		if (lease)
			ctx.EqualStr(HIDEOUT, lease.GetHideoutId(), "the lease board belongs to the farm compound");

		vector origin;
		vector angles;
		bool found;
		if (!RedProof())
			found = LF_VehicleSpawnPointComponent.FindFreePad(PAD, origin, angles);

		ctx.True(found, "the farm shed pad resolves");
		if (!found)
			return;

		// The shed's bay: its pivot is the middle of the shed, the open front is +z, the walls stand 8 m either side and 5 m back.
		vector bay = shed.CoordToLocal(origin);
		ctx.True(bay[0] > -7.5 && bay[0] < 7.5 && bay[2] > -4.5 && bay[2] < 5, "the pad stands inside the shed bay (shed-local " + bay.ToString() + ")");

		// A car put on the pad with the pad's angles drives out of the open front (+z of the shed).
		vector matrix[4];
		Math3D.AnglesToMatrix(angles, matrix);
		vector front = shed.VectorToParent("0 0 1");
		ctx.True(vector.Dot(matrix[2], front) > 0.99, "a car on the pad faces out of the open front");
	}
}
