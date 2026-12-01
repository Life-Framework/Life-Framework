// red-proof: RedProof() drops the pack table, so the tow truck is on no row and every assertion about the fleet fails (`tools\cli test --no-build --red LF_Test_EveronPoliceTowTruck`).
//! RF-1 (#5729) in game: under the Everon 1989 header (the pack leg of `tools\cli test`), the police tow truck is a loadable
//! prefab (the vanilla Ural4320 repair truck in the police livery) and an extra row of the Cadet, the first rank: the Cadet
//! draws it from the car pool board beside the white S105, which stays the Cadet's own car.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronPoliceTowTruck : LF_Test
{
	protected static const ResourceName TOW_TRUCK = "{0BF947604847325A}Prefabs/Vehicles/Liveries/LF_Ural4320_PoliceTow.et";
	protected static const ResourceName SMALL_CAR = "{D1C459F87589D01D}Prefabs/Vehicles/Liveries/LF_S105_Police.et";
	protected static const ResourceName PATROL_CAR = "{C61DA18B80835A63}Prefabs/Vehicles/Liveries/LF_UAZ469_Police.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/police-tow-truck";
	}

	//------------------------------------------------------------------------------------------------
	protected static int RankIndex(string id)
	{
		array<ref LF_PoliceRank> ranks = {};
		LF_PoliceConfig.Ranks(ranks);
		foreach (int i, LF_PoliceRank rank : ranks)
		{
			if (rank.m_sId == id)
				return i;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_RankFleet.Reload();
		// RedProof(): the pack table is replaced by an empty one, so the tow truck is on no row (`--red`).
		if (RedProof())
			LF_RankFleet.UseRowsForTest(new array<ref LF_RankFleetRow>());

		Resource resource = Resource.Load(TOW_TRUCK);
		ctx.True(resource && resource.IsValid(), "the police tow truck prefab loads");

		int cadet = RankIndex("patrol");
		ctx.True(cadet >= 0, "the pack ladder has the Cadet rung");
		ctx.Equal(cadet, LF_RankFleet.RankNeeded(TOW_TRUCK), "the tow truck is open from the Cadet, the first rank");

		string refusal;
		string needed;
		ctx.True(LF_RankFleet.MayDraw(cadet, TOW_TRUCK, refusal, needed), "the Cadet may draw the tow truck");
		ctx.True(LF_RankFleet.CarFor(cadet) == SMALL_CAR, "the Cadet's own car is still the white police S105");

		array<ResourceName> extras = {};
		LF_RankFleet.ExtraCarsFor(cadet, extras);
		ctx.Equal(1, extras.Count(), "the Cadet has one extra car");
		if (extras.Count() > 0)
			ctx.True(extras[0] == TOW_TRUCK, "the Cadet's extra car is the tow truck");

		array<ResourceName> board = {};
		LF_PoliceCarPool.Cars(board);
		ctx.Equal(3, board.Count(), "the board offers the S105, the tow truck and the UAZ469");
		if (board.Count() >= 3)
		{
			ctx.True(board[0] == SMALL_CAR, "slot 0 is the Cadet's S105");
			ctx.True(board[1] == TOW_TRUCK, "slot 1 is the tow truck");
			ctx.True(board[2] == PATROL_CAR, "slot 2 is the Patrol UAZ469");
		}

		LF_RankFleet.Reload();
	}
}
