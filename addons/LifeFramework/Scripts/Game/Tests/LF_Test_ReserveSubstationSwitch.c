// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_ReserveSubstationSwitch` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the press (`red: the first press in prep answers with the success line (expected '#LF-ReserveSubstation_Cut', got '')`).
//! #5711 (RV-15): the substation switch's action row. One press in prep cuts the line and answers
//! with the success line; a press with no run and a second press answer with the refusal lines.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveSubstationSwitch : LF_Test
{
	protected static const string GANG = "reserve-switch-gang";
	protected static const string HOLDER = "reserve-switch-holder";
	protected static const int DAY = 20261203;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-substation-switch";
	}

	//------------------------------------------------------------------------------------------------
	protected void Person(string uid)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		if (!account)
			return;

		if (!account.GetActiveCharacter())
			account.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Res", "Switch", 30), true);

		account.SetFaction(LF_Faction.CIVILIAN);
		account.SetOnDuty(false);
		account.SetWantedLevel(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveSubstation.ResetStatics();
		LF_ReserveAlarm.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 7000;
		Cleanup();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		Person(HOLDER);

		ctx.EqualStr("#LF-ReserveSubstation_NotPrep", LF_ReserveSubstationCutAction.Press(now), "no run: nothing to cut");
		ctx.False(LF_ReserveSubstation.IsCut(), "a refused press cuts nothing");

		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "the run starts in prep");

		string key = "";
		if (!RedProof())
			key = LF_ReserveSubstationCutAction.Press(now + 5);

		ctx.EqualStr("#LF-ReserveSubstation_Cut", key, "the first press in prep answers with the success line");
		ctx.True(LF_ReserveSubstation.IsCut(), "the press cut the substation");
		ctx.EqualStr("#LF-ReserveSubstation_AlreadyCut", LF_ReserveSubstationCutAction.Press(now + 6), "a second press says it is already off");
		ctx.EqualStr("", LF_ReserveSubstationCutAction.RefusalKey("nope"), "an unknown code has no line");

		Cleanup();
	}
}
