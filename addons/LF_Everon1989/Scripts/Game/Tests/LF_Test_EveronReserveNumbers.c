// red-proof: RedProof() puts D14's core defaults in place of the pack overlay, so "the numbers come from the pack" fails (run `tools\cli test --no-build --red LF_Test_EveronReserveNumbers`).
//! The pack's reserve numbers (RV-11, #5707, D14), pack leg. LF_ReserveJob_Everon1989.conf sets the crew,
//! the police weight, the boxes, the box cash and the alarm window; LF_ReserveRota_Everon1989.conf sets the
//! rota. The job's start gates read the config: a crew of 3 or a police weight of 2 is refused, and a
//! second run the same real day is refused. The test spawns nothing.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronReserveNumbers : LF_Test
{
	static const string GANG = "lf-test-reserve-numbers-gang";
	static const int TODAY = 20261201;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/reserve-numbers";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ReserveJobSettings.ResetStatics();
		if (RedProof())
			LF_ReserveJobSettings.SetConfigForTests(LF_ReserveJobConfig.Defaults());

		string source = LF_ReserveJobSettings.Source();
		ctx.True(source.Contains("LF_ReserveJob_Everon1989.conf"), "the numbers come from the pack overlay, got '" + source + "'");

		LF_ReserveJobConfig job = LF_ReserveJobSettings.Get();
		ctx.Equal(4, job.m_iMinCrew, "a crew of 4 from one gang");
		ctx.Equal(3, job.m_iMinPoliceWeight, "police weight 3 on duty");
		ctx.Equal(4, job.m_iBoxCount, "4 armored boxes in the vault");
		ctx.Equal(10000, job.m_iBoxCash, "$10,000 marked in each box");
		ctx.Equal(600, job.m_iAlarmWindowSeconds, "the alarm timer runs 10 minutes");
		ctx.Equal(600, LF_ReserveAlarm.WindowSeconds(), "the alarm reads the pack's window");

		LF_ReserveRotaConfig rota = LF_ReserveRota.Config();
		ctx.Equal(1500, rota.m_iPrice, "the rota costs $1,500");
		ctx.Equal(3, rota.m_iMinTier, "the rota needs underworld tier 3");
		ctx.Equal(7, rota.m_iValidDays, "the rota is valid 7 days");
		ctx.EqualStr("north", rota.m_sOutpostId, "the north outpost sells the rota");

		// The start gates read the config. The crew and police gates come before the day; the day before the lock.
		LF_ReserveJob.ResetStatics();
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_ReserveJob.SetDayForTests(TODAY);
		int now = LF_BigJobLock.Now();
		ctx.EqualStr(LF_ReserveJob.REFUSE_CREW, LF_ReserveJob.Refuse(GANG, 3, 3, now), "a crew of 3 is refused");
		ctx.EqualStr(LF_ReserveJob.REFUSE_POLICE, LF_ReserveJob.Refuse(GANG, 4, 2, now), "police weight 2 is refused");
		LF_ReserveJob.ApplyLastRunDay(TODAY);
		ctx.EqualStr(LF_ReserveJob.REFUSE_DAY, LF_ReserveJob.Refuse(GANG, 4, 3, now), "one run per real day server-wide");

		LF_ReserveJob.ResetStatics();
		LF_ReserveJobSettings.ResetStatics();
	}
}
