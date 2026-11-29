// red-proof: run on the bounds-based bay check (a sphere query that counts a car whose box merely reaches the sphere) the draw with a car 4.1 m from the bay centre is refused and "a car beside the bay does not block it" fails (#5227).
//! #5227: the first police car draw on a fresh world was refused with "a vehicle stands in the bay" by a car parked
//! beside the bay. The check counted any vehicle whose bounds reached 3.5 m of the bay centre. The bay is blocked
//! by a vehicle whose origin is within `BAY_CLEAR_METRES` of the centre (it would overlap the new car); a car at
//! 4.1 m does not block it, a car 2 m off does, and the refusal line names that car's prefab.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PoliceBayEdge : LF_Test
{
	protected static const ResourceName BOARD = "{AEFD4F9B8A69C66E}Prefabs/Props/Police/LF_PoliceCarPoolBoard.et";
	protected static const ResourceName CAR = "{E1A105BE1A000001}Prefabs/Vehicles/Wheeled/S105/EL_S105_beige.et";
	protected static const string OFFICER = "police-bay-edge-officer";
	//! Metres along the bay's long axis: past the clear radius, where the bounds of a car whose length lies along it still reach the old sphere.
	protected static const float BESIDE_METRES = 4.1;
	protected static const float ON_BAY_METRES = 2.0;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/bay-edge";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PoliceRank> ranks = {};
		LF_PoliceConfig.Ranks(ranks);
		ctx.True(ranks.Count() >= 1, "the police ladder has a rung");
		if (ranks.Count() < 1)
			return;

		LF_PoliceCarPool.ResetStatics();
		array<ref LF_RankFleetRow> rows = new array<ref LF_RankFleetRow>();
		rows.Insert(LF_RankFleetRow.Create(ranks[0].m_sId, CAR));
		LF_RankFleet.UseRowsForTest(rows);

		IEntity officer = LF_TestCharacterFixture.Spawn(ctx);
		if (!officer)
			return;

		IEntity board = LF_Utils.SpawnEntityPrefab(BOARD, officer.GetOrigin() + "2 0 0");
		ctx.NotNull(board, "the police pool board spawns");
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(OFFICER);
		LF_PoliceCarPoolComponent pool;
		if (board)
			pool = LF_Component<LF_PoliceCarPoolComponent>.Find(board);

		array<IEntity> cars = {};
		if (pool && account)
			RunBay(ctx, officer, board, pool, account, cars);

		foreach (IEntity car : cars)
		{
			LF_TestCharacterFixture.Delete(car);
		}

		LF_TestCharacterFixture.Delete(LF_PoliceCarPool.CarOf(OFFICER));
		LF_TestCharacterFixture.Delete(board);
		LF_TestCharacterFixture.Delete(officer);
		if (account)
		{
			account.SetOnDuty(false);
			account.SetPoliceRank(0);
			account.SetFaction(LF_Faction.CIVILIAN);
		}

		LF_PoliceCarPool.ResetStatics();
		LF_RankFleet.Reload();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunBay(LF_TestContext ctx, IEntity officer, IEntity board, LF_PoliceCarPoolComponent pool, LF_PlayerAccount account, notnull array<IEntity> cars)
	{
		account.SetFaction(LF_Faction.POLICE);
		account.SetPoliceRank(0);
		account.SetOnDuty(true);

		vector bay[4];
		pool.BayTransform(bay);
		vector angles = Math3D.MatrixToAngles(bay);
		string refusal;
		string arg;

		// A car 2 m from the bay centre blocks it, and the refusal line names that car's prefab.
		IEntity onBay = LF_Utils.SpawnEntityPrefab(CAR, bay[3] + bay[2] * ON_BAY_METRES + "0 0.3 0", angles);
		ctx.NotNull(onBay, "a car stands near the bay centre");
		if (onBay)
			cars.Insert(onBay);

		ctx.True(LF_PoliceCarPool.Draw(OFFICER, officer, board, 0, refusal, arg) == null, "a car near the bay centre blocks the draw");
		ctx.EqualStr(LF_PoliceCarPool.REFUSED_BAY_BLOCKED, refusal, "the refusal says the bay is blocked");
		ctx.True(LF_PoliceCarPool.LastBayBlocker().Contains("EL_S105_beige"), "the refusal line names the blocking car's prefab");
		LF_TestCharacterFixture.Delete(onBay);
		cars.RemoveItem(onBay);

		// A car beside the bay, origin 4.1 m off and its bounds reaching inside 3.5 m: not a blocker.
		IEntity beside = LF_Utils.SpawnEntityPrefab(CAR, bay[3] + bay[2] * BESIDE_METRES + "0 0.3 0", angles);
		ctx.NotNull(beside, "a car stands beside the bay");
		if (beside)
			cars.Insert(beside);

		LF_PoliceCarPool.ClearCooldownForTest(OFFICER);
		IEntity drawn = LF_PoliceCarPool.Draw(OFFICER, officer, board, 0, refusal, arg);
		ctx.NotNull(drawn, "a car beside the bay does not block it");
		ctx.EqualStr("", refusal, "a draw beside a parked car has no refusal");
		if (drawn)
			cars.Insert(drawn);
	}
}
