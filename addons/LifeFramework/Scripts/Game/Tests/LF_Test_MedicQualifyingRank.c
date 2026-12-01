// red-proof: 2026-12-01 `test --red LF_Test_MedicQualifyingRank,LF_Test_EveronPharmacyMedicGate` RED-OK medic/qualifying-rank (8 assertions): with the RedProof() hook skipping the clock-in, `an on-duty medic qualifies at rank 0 (expected 0, got -1)` and `... at their rank (expected 2, got -1)` fail.
//! medic/qualifying-rank (#5065): the pharmacy and the clinic stores gate on the medic job, and nothing
//! issues the ambulance service ID, so being clocked in at the clinic duty desk is the qualification.
//! The rank a gate reads is the medic rank while on duty as a medic, and -1 for anyone else: a civilian,
//! a medic who clocked out, or an on-duty officer.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_MedicQualifyingRank : LF_Test
{
	protected static const string UID = "medic-qualifying-rank";

	override string GetName()
	{
		return "medic/qualifying-rank";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_TestPoliceKit.Account(UID, false);

		ctx.Equal(-1, LF_MedicDuty.QualifyingRank(null), "no account qualifies");
		ctx.Equal(-1, LF_MedicDuty.QualifyingRank(account), "an off-duty civilian does not qualify");

		if (!RedProof())
		{
			account.SetFaction(LF_Faction.MEDIC);
			account.SetOnDuty(true);
		}

		ctx.Equal(0, LF_MedicDuty.QualifyingRank(account), "an on-duty medic qualifies at rank 0");

		account.SetMedicRank(2);
		ctx.Equal(2, LF_MedicDuty.QualifyingRank(account), "an on-duty medic qualifies at their rank");

		account.SetOnDuty(false);
		ctx.Equal(-1, LF_MedicDuty.QualifyingRank(account), "a medic who clocked out does not qualify");

		account.SetFaction(LF_Faction.POLICE);
		account.SetOnDuty(true);
		ctx.Equal(-1, LF_MedicDuty.QualifyingRank(account), "an on-duty officer is not a medic");

		account.SetMedicRank(0);
		account.SetOnDuty(false);
		account.SetFaction(LF_Faction.CIVILIAN);
		LF_TestPoliceKit.Release(UID);
	}
}

//------------------------------------------------------------------------------------------------
//! A buyer with no body: the medic job rank is what LF_EntityBuyerFacts reads off the account.
class LF_Test_PharmacyBuyer : LF_BuyerFacts
{
	LF_PlayerAccount m_Account;

	//------------------------------------------------------------------------------------------------
	override int JobRank(string job)
	{
		if (job == LF_EntityBuyerFacts.JOB_MEDIC)
			return LF_MedicDuty.QualifyingRank(m_Account);

		return -1;
	}
}
