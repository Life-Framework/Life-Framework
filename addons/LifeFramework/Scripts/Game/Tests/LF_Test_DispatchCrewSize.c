// red-proof: Observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_DispatchCrewSize`: `RED-OK dispatch/crew-size (fails with the hook on, 14 assertions)`, `red: the crew call carries the crew line (expected '#LF-CrewRob_Suspects2', got '#LF-Offence_Robbery')`. Hook off; green.
//! dispatch/crew-size (#5220, CN-2 of #5213): the call a crew robbery files carries the crew-size
//! line, so the radio line officers hear says "Armed robbery in progress: 2 suspects" and not the bare
//! offence. Every other call reads as before, and the dispatcher's voice still reads a crew call as the
//! robbery it is.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_DispatchCrewSize : LF_Test
{
	protected static const string ROBBER = "dispatch-crew-size-robber";

	override string GetName()
	{
		return "dispatch/crew-size";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_Dispatch.ResetStatics();
		LF_WantedReports.ResetStatics();

		LF_PlayerAccount robber = LF_PlayerAccountManager.GetOrCreate(ROBBER);
		ctx.NotNull(robber, "the robber has an account");
		if (!robber)
			return;

		if (!robber.GetActiveCharacter())
			robber.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Rob", "Tilly", 25), true);

		robber.SetFaction(LF_Faction.CIVILIAN);
		robber.SetWantedLevel(0);

		// A plain call keeps the offence: nothing about it changes.
		LF_DispatchRecord plain = LF_Dispatch.Report(ROBBER, null, LF_WantedReports.OFFENCE_ROBBERY, vector.Zero, 1);
		ctx.NotNull(plain, "the plain robbery is logged");
		if (plain)
		{
			ctx.EqualStr(LF_WantedReports.OFFENCE_ROBBERY, plain.m_sOffence, "a plain call names the offence");
			string plainLine = LF_Dispatch.RadioLine(plain.m_sOffence, "", "", "Fuel station");
			ctx.True(plainLine.Contains(WidgetManager.Translate(LF_WantedReports.OFFENCE_ROBBERY)), "the plain radio line names the robbery: " + plainLine);
			ctx.False(plainLine.Contains("suspects"), "the plain radio line has no crew size: " + plainLine);
		}

		// A crew call carries the crew line to the radio, and the crime on record stays a robbery.
		string crewKey = "";
		if (!RedProof())
			crewKey = LF_CrewRobLookout.CrewOffenceKey(2);

		LF_DispatchRecord crew = LF_Dispatch.Report(ROBBER, null, LF_WantedReports.OFFENCE_ROBBERY, vector.Zero, 1, false, "", false, crewKey);
		ctx.NotNull(crew, "the crew robbery is logged");
		if (crew)
		{
			ctx.EqualStr("#LF-CrewRob_Suspects2", crew.m_sOffence, "the crew call carries the crew line");
			string crewLine = LF_Dispatch.RadioLine(crew.m_sOffence, "", "", "Fuel station");
			ctx.True(crewLine.Contains(WidgetManager.Translate("#LF-CrewRob_Suspects2")), "the radio line officers hear names the crew size: " + crewLine);
			ctx.True(crewLine.Contains("Fuel station"), "the crew radio line still names the place: " + crewLine);
		}

		// The dispatcher voices a crew call as the robbery; any other key is its own.
		ctx.EqualStr(LF_WantedReports.OFFENCE_ROBBERY, LF_CrewRobLookout.VoicedOffence("#LF-CrewRob_Suspects3"), "a crew line is voiced as the robbery");
		ctx.EqualStr(LF_WantedReports.OFFENCE_ROBBERY, LF_CrewRobLookout.VoicedOffence(LF_CrewRobLookout.KEY_MANY), "a large crew is voiced as the robbery");
		ctx.EqualStr(LF_WantedReports.OFFENCE_BREAK_IN, LF_CrewRobLookout.VoicedOffence(LF_WantedReports.OFFENCE_BREAK_IN), "another offence is voiced as itself");

		LF_Dispatch.ResetStatics();
		LF_WantedReports.ResetStatics();
	}
}
