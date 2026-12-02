// red-proof: RedProof() installs an empty table, so the helicopter prefab and the rank both read as absent and every assertion below fails (`tools\cli test --no-build --red LF_Test_EveronPoliceHeli`).
//! #5734 in game, pack leg: under the Everon 1989 header the police helicopter table (`LF_PoliceHeli_Everon1989.conf`)
//! names the white and navy UH-1H (`LF_UH1H_Police`) and the rank id "lieutenant", which is on the pack ladder.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronPoliceHeli : LF_Test
{
	protected static const ResourceName POLICE_HELI = "{869BF35FCBCA692B}Prefabs/Vehicles/Air/LF_UH1H_Police.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/police-heli";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PoliceHeli.Reload();
		// RedProof(): an empty table, so nothing is named.
		if (RedProof())
			LF_PoliceHeli.UseConfigForTest(ResourceName.Empty, string.Empty);

		ctx.True(LF_PoliceHeli.Prefab() == POLICE_HELI, "the pack table names the police UH-1H");
		array<ref LF_PoliceRank> ranks = {};
		LF_PoliceConfig.Ranks(ranks);
		int lieutenant = -1;
		foreach (int i, LF_PoliceRank rank : ranks)
		{
			if (rank.m_sId == "lieutenant")
				lieutenant = i;
		}

		ctx.True(lieutenant > 0, "the pack ladder has a lieutenant rung above the Cadet");
		ctx.Equal(lieutenant, LF_PoliceHeli.NeededRank(), "the helicopter is for the lieutenant rung");
		LF_PoliceHeli.Reload();
	}
}
