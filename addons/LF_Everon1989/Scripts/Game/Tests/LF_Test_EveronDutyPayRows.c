// red-proof: 2026-11-29 `tools/cli.mjs test --no-build --only LF_Test_EveronDutyPayRows` failed on the unfixed rows (police 900, medic 790, best civilian 700) and passes on 400/500.
//! everon/duty-pay-rows (#5350): the F2 "Next" tab's police and medic rows quote the pay ladder that duty really pays
//! (`tools\cli economy`): police is the lowest rung, $350 to $450 an hour; medics $480 to $600; the best civilian
//! row out-earns both. The rows once said $900 and $790, the pre-ladder duty rates.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronDutyPayRows : LF_Test
{
	static const int POLICE_LOW = 350;
	static const int POLICE_HIGH = 450;
	static const int MEDIC_LOW = 480;
	static const int MEDIC_HIGH = 600;

	override string GetName()
	{
		return "everon/duty-pay-rows";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ActivityTable.ResetStatics();
		LF_ActivityConfig config;
		if (!RedProof())
			config = LF_ActivityTable.Get();

		ctx.NotNull(config, "the activity table loads");
		if (!config)
			return;

		LF_ActivityDef police = config.Find("police");
		LF_ActivityDef medic = config.Find("medic");
		ctx.NotNull(police, "the police duty row is listed");
		ctx.NotNull(medic, "the medic duty row is listed");
		if (!police || !medic)
			return;

		int bestCivilian = 0;
		foreach (LF_ActivityDef def : config.m_aActivities)
		{
			if (def.m_sJob == "POLICE" || def.m_sJob == "MEDIC")
				continue;

			bestCivilian = LF_Utils.MaxInt(bestCivilian, def.m_iPayPerHour);
		}

		ctx.True(police.m_iPayPerHour >= POLICE_LOW && police.m_iPayPerHour <= POLICE_HIGH, "the police row reads $350 to $450 an hour: " + police.m_iPayPerHour);
		ctx.True(medic.m_iPayPerHour >= MEDIC_LOW && medic.m_iPayPerHour <= MEDIC_HIGH, "the medic row reads $480 to $600 an hour: " + medic.m_iPayPerHour);
		ctx.True(police.m_iPayPerHour < medic.m_iPayPerHour, "police pays less than medic duty");
		ctx.True(police.m_iPayPerHour < bestCivilian, "the best civilian row out-earns police: " + bestCivilian);
		ctx.True(medic.m_iPayPerHour < bestCivilian, "the best civilian row out-earns medic duty: " + bestCivilian);
	}
}
