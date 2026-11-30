// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_PirateRadio,LF_Test_EveronPirateRadio`: RED-OK everon/pirate-radio (the hook installs an empty station instead of loading the pack rows).
//------------------------------------------------------------------------------------------------
//! everon/pirate-radio (#5288, IN-14): under the Everon 1989 header (the pack leg) the pirate station is
//! on a frequency of its own (on the R148 grid, outside the gang range and the service radios), every
//! hint row's line key resolves to text, and a radio tuned to it hears one of those lines.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronPirateRadio : LF_Test
{
	override string GetName()
	{
		return "everon/pirate-radio";
	}

	override void Run(LF_TestContext ctx)
	{
		if (!RedProof())
			LF_PirateRadio.ResetStatics();
		else
			LF_PirateRadio.UseForTest(0, null);

		int frequency = LF_PirateRadio.Frequency();
		ctx.True(frequency >= 38000 && frequency < 44000 && (frequency - 38000) % 200 == 0, string.Format("the pack's station sits on the R148 grid below the gang range (got %1)", frequency));
		ctx.True(frequency != LF_ServiceCallsConfig.Frequency("police") && frequency != LF_ServiceCallsConfig.Frequency("medic"), "the station is not a service radio frequency");

		string line = LF_PirateRadio.Hear(frequency, 1209859200);
		ctx.True(!line.IsEmpty(), "a radio tuned to the pack's station hears a coded line");
		ctx.True(!WidgetManager.Translate(line).IsEmpty() && WidgetManager.Translate(line) != line, string.Format("the line key '%1' has text in the string table", line));

		// Four boat weeks, four different lines.
		map<string, bool> seen = new map<string, bool>();
		for (int week = 0; week < 4; week++)
			seen.Set(LF_PirateRadio.Hear(frequency, 1209859200 + week * 7 * 86400), true);

		ctx.Equal(4, seen.Count(), "the pack gives four different lines over four boat weeks");

		LF_PirateRadio.ResetStatics();
	}
}
