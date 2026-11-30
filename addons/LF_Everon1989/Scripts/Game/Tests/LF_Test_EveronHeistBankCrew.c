// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_HeistCrewMin,LF_Test_EveronHeistBankCrew` printed `RED-OK everon/heist-bank-crew (fails with the hook on, 2 assertions)`, "the staff door names the pack's bank job"; RedProof() looks the job up by a door no row names, so no crew minimum loads.
//! #5504 in game: under the Everon 1989 header the bank job needs a crew of three from one
//! organization (the overlay's m_iMinCrew reaches the row through LF_HeistSiteList.PatchFromContainer,
//! as does its 3 h cooldown). The staff door and the vault both resolve to the job; a pair is refused
//! in words, three may start.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronHeistBankCrew : LF_Test
{
	static const string STAFF_DOOR = "bank_staff_door";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/heist-bank-crew";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_HeistRun.SetConfigForTests(null);
		string door = STAFF_DOOR;
		if (RedProof())
			door = "everon-crew-test-no-door";

		LF_HeistSiteRow row = LF_HeistRun.DoorRow(door);
		ctx.NotNull(row, "the staff door names the pack's bank job");
		if (!row)
			return;

		ctx.Equal(3, row.m_iMinCrew, "the bank needs a crew of three");
		ctx.Equal(10800, row.m_iCooldownSeconds, "the overlay's 3 h cooldown reaches the row");
		ctx.True(LF_HeistRun.VaultRow("bank_vault") == row, "the vault names the same job");

		string why;
		ctx.EqualStr(LF_HeistRun.NEED_CREW, LF_HeistRun.RowCrewRefusalWhy(row, 2, why), "a pair is refused");
		ctx.EqualStr("", LF_HeistRun.RowCrewRefusalWhy(row, 3, why), "three from one organization may start");
	}
}
