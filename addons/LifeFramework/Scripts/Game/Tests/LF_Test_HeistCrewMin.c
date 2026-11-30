// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_HeistCrewMin,<the pack crew test>` printed `RED-OK crime/heist-crew-min (fails with the hook on, 26 assertions)`, first "a lone robber is refused (expected '#LF-Heist_NeedCrew', got '')"; RedProof() leaves the job row's m_iMinCrew at 0, so no crew refusal comes and the vault check is never due.
//! #5504: a configured heist job can need a crew. LF_HeistSiteRow.m_iMinCrew counts the starter and
//! the armed members of the starter's organization near them (LF_HeistRun.SameOrgCount over the fuel
//! crew job's gather); under it, arming the door or starting on the vault is refused with
//! NEED_CREW. 0 or 1 is no rule. The vault counts only while the job's run is not underway (the
//! big-job lock is not this job's), so a running heist is never re-checked. Pure logic: rows built here.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HeistCrewMin : LF_Test
{
	protected static const string DOOR = "crewmin-test-door";
	protected static const string VAULT = "crewmin-test-vault";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/heist-crew-min";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_HeistStageRow Stage(string kind, string targetId)
	{
		LF_HeistStageRow stage = new LF_HeistStageRow();
		stage.m_sKind = kind;
		stage.m_sTargetId = targetId;
		return stage;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_HeistRun.ResetStatics();

		LF_HeistSiteRow bank = LF_HeistSiteRow.Make("crewmin-bank");
		if (!RedProof())
			bank.m_iMinCrew = 3;

		bank.m_aStages.Insert(Stage(LF_HeistKinds.DOOR, DOOR));
		bank.m_aStages.Insert(Stage(LF_HeistKinds.VAULT, VAULT));
		bank.m_aStages.Insert(Stage(LF_HeistKinds.GETAWAY, ""));

		LF_HeistSiteRow freeJob =LF_HeistSiteRow.Make("crewmin-open");

		string why;
		ctx.EqualStr(LF_HeistRun.NEED_CREW, LF_HeistRun.RowCrewRefusalWhy(bank, 1, why), "a lone robber is refused");
		ctx.True(!why.IsEmpty(), "the refusal says why for the log");
		ctx.EqualStr(LF_HeistRun.NEED_CREW, LF_HeistRun.RowCrewRefusalWhy(bank, 2, why), "a pair is refused");
		ctx.EqualStr("", LF_HeistRun.RowCrewRefusalWhy(bank, 3, why), "a crew of three may start");
		ctx.True(why.IsEmpty(), "no reason when not refused");
		ctx.EqualStr("", LF_HeistRun.RowCrewRefusalWhy(bank, 5, why), "a bigger crew may start");
		ctx.EqualStr("", LF_HeistRun.RowCrewRefusalWhy(freeJob, 1, why), "a job with no crew rule (the core default) never refuses");
		ctx.EqualStr("", LF_HeistRun.RowCrewRefusalWhy(null, 0, why), "no row: no refusal");

		// Only the starter's organization counts; a starter in none is a crew of one.
		array<string> others = {"org-a", "org-b", "", "org-a"};
		ctx.Equal(3, LF_HeistRun.SameOrgCount("org-a", others), "the starter and two org-a members");
		ctx.Equal(2, LF_HeistRun.SameOrgCount("org-b", others), "the starter and one org-b member");
		ctx.Equal(1, LF_HeistRun.SameOrgCount("", others), "a starter in no organization is a crew of one");
		ctx.Equal(1, LF_HeistRun.SameOrgCount("org-a", null), "nobody else near: a crew of one");

		// The vault counts the crew only when the job's run is not underway.
		ctx.True(LF_HeistRun.VaultCrewCheckDue(bank, ""), "no big job running: the vault counts the crew");
		ctx.True(LF_HeistRun.VaultCrewCheckDue(bank, "pharmacy"), "another job running: the vault still counts this crew");
		ctx.False(LF_HeistRun.VaultCrewCheckDue(bank, "crewmin-bank"), "this job's run underway: the vault does not re-check");
		ctx.False(LF_HeistRun.VaultCrewCheckDue(freeJob, ""), "no crew rule: never due");

		// The doors and vaults resolve to the row; a scripted arm (no starter) is never refused.
		LF_HeistConfig config = new LF_HeistConfig();
		config.m_aSites = new array<ref LF_HeistSiteRow>();
		config.m_aSites.Insert(bank);
		config.m_aSites.Insert(freeJob);
		LF_HeistRun.SetConfigForTests(config);
		ctx.True(LF_HeistRun.DoorRow(DOOR) == bank, "the door names the job");
		ctx.True(LF_HeistRun.VaultRow(VAULT) == bank, "the vault names the job");
		ctx.True(LF_HeistRun.VaultRow(DOOR) == null, "the door is not a vault");
		ctx.EqualStr("", LF_HeistRun.ArmCrewRefusal(DOOR, null, why), "a scripted arm has no crew to count");
		ctx.EqualStr("", LF_HeistRun.VaultCrewRefusal(VAULT, null, why), "a scripted rob has no crew to count");
		LF_HeistRun.ResetStatics();
	}
}
