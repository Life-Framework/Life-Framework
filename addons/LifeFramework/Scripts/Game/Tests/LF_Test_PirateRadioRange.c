// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_PirateRadioRange`: RED-OK comms/pirate-radio-range (the 1 km tune-in is skipped, so nothing plays and the "plays" assertions fail).
//------------------------------------------------------------------------------------------------
//! comms/pirate-radio-range (#5578): a radio tuned to the station stays silent for a listener out of
//! reach of the outpost and plays for one inside it, with the real island numbers: the north outpost
//! site, the 2,500 m range, the hideout bunker 3.7 km away (the spot a replay round blamed for a line
//! that "played out of range"; its stand had in fact moved the body to the camp, #5578). Also: the
//! "plays" log line carries the listener's position, the station and the gap, so a range report
//! reads the numbers beside the verdict.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PirateRadioRange : LF_Test
{
	protected static const int STATION_KHZ = 43000;
	//! A Sunday 00:00 UTC.
	protected static const int SUNDAY = 1209859200;

	override string GetName()
	{
		return "comms/pirate-radio-range";
	}

	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PirateRadioRow> rows = {};
		rows.Insert(LF_PirateRadioRow.Make("a", "KEY_A"));
		LF_PirateRadio.UseForTest(STATION_KHZ, rows, 7);
		vector station = "7661 16.031 8395";
		LF_PirateRadio.UseOriginForTest(station, 2500);

		LF_PirateRadioTestSink sink = new LF_PirateRadioTestSink();
		LF_PirateRadioPlayer.UseSink(sink);

		vector bunker = "4032.5 8.7 9120.3";
		vector threeKm = "4661 16 8395";
		vector oneKm = "6661 16 8395";
		vector outpost = "7661 16 8393";

		ctx.False(LF_PirateRadio.Reaches(bunker), "the bunker, 3.7 km from the north outpost, is out of reach");
		ctx.False(LF_PirateRadio.Reaches(threeKm), "3 km from the outpost is out of reach");
		ctx.True(LF_PirateRadio.Reaches(oneKm), "1 km from the outpost is in reach");
		ctx.True(LF_PirateRadio.Reaches(outpost), "the camp itself is in reach");

		// A tuned radio at the bunker and 3 km out stays silent and says why.
		string why;
		ctx.EqualStr("", LF_PirateRadioPlayer.Wanted(STATION_KHZ, bunker, SUNDAY, why), "a radio tuned to the station at the bunker hears nothing");
		ctx.EqualStr("out of reach of the outpost", why, "the bunker is silent because it is out of reach");
		ctx.Equal(0, LF_PirateRadioPlayer.Update(STATION_KHZ, bunker, SUNDAY), "tuning in at the bunker starts nothing");
		ctx.Equal(0, LF_PirateRadioPlayer.Update(STATION_KHZ, threeKm, SUNDAY + 1), "tuning in 3 km out starts nothing");
		ctx.Equal(0, sink.m_iPlays, "the speaker was never asked to play out of reach");
		ctx.EqualStr("", LF_PirateRadioPlayer.Playing(), "nothing plays out of reach");

		// One kilometre out it plays.
		if (!RedProof())
			ctx.Equal(1, LF_PirateRadioPlayer.Update(STATION_KHZ, oneKm, SUNDAY + 2), "tuning in 1 km from the outpost starts the line");

		ctx.EqualStr("KEY_A", LF_PirateRadioPlayer.Playing(), "the line plays 1 km out");
		ctx.Equal(1, sink.m_iPlays, "one start");

		// The log note carries the numbers.
		string note = LF_PirateRadio.ReachNote(oneKm);
		ctx.True(note.Contains("1000 m apart"), "the note names the gap: " + note);
		ctx.True(note.Contains("range 2500 m"), "the note names the range: " + note);
		ctx.True(note.Contains("6661"), "the note names where the listener is: " + note);

		LF_PirateRadioPlayer.ResetStatics();
		LF_PirateRadio.ResetStatics();
	}
}
