// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_PirateRadioPlayer` (with the pack test of the same feature in the pack leg): RED-OK comms/pirate-radio-playback (32 assertions fail with the hook on: the tune-in and the tune-away are skipped, so nothing starts and nothing stops).
//------------------------------------------------------------------------------------------------
//! A sink that records what the player asked of it instead of making a sound.
class LF_PirateRadioTestSink : LF_PirateRadioSink
{
	string m_sLast;
	int m_iPlays;
	int m_iStops;
	bool m_bFinished;

	override bool Play(string lineKey)
	{
		m_sLast = lineKey;
		m_iPlays++;
		m_bFinished = false;
		return true;
	}

	override void Stop()
	{
		m_iStops++;
	}

	override bool Finished()
	{
		return m_bFinished;
	}
}

//------------------------------------------------------------------------------------------------
//! comms/pirate-radio-playback (#5288, IN-14): a player whose radio is tuned to the station and who
//! stands inside its reach hears the week's line; the line loops while they stay; tuning away,
//! walking out of reach or switching the radio off stops it; a new boat week changes it. The sound
//! itself is checked in a session (the recorder stands in for the speaker here).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PirateRadioPlayer : LF_Test
{
	protected static const int STATION_KHZ = 43000;
	//! A Sunday 00:00 UTC, the first second of boat week 2001.
	protected static const int SUNDAY = 1209859200;
	protected static const int WEEK_S = 604800;

	override string GetName()
	{
		return "comms/pirate-radio-playback";
	}

	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PirateRadioRow> rows = {};
		rows.Insert(LF_PirateRadioRow.Make("a", "KEY_A"));
		rows.Insert(LF_PirateRadioRow.Make("b", "KEY_B"));
		rows.Insert(LF_PirateRadioRow.Make("c", "KEY_C"));
		rows.Insert(LF_PirateRadioRow.Make("d", "KEY_D"));
		LF_PirateRadio.UseForTest(STATION_KHZ, rows, 7);
		LF_PirateRadio.UseOriginForTest("1000 10 1000", 500);

		LF_PirateRadioTestSink sink = new LF_PirateRadioTestSink();
		LF_PirateRadioPlayer.UseSink(sink);

		vector near = "1100 10 1000";
		vector far = "3000 10 1000";

		// The range rule: a metre inside hears, a metre outside does not, a station with no range reaches nobody.
		ctx.True(LF_PirateRadioRules.InRange("1499 10 1000", "1000 10 1000", 500), "499 m from the outpost is in reach of a 500 m station");
		ctx.True(!LF_PirateRadioRules.InRange("1501 10 1000", "1000 10 1000", 500), "501 m from the outpost is out of reach");
		ctx.True(!LF_PirateRadioRules.InRange("1000 10 1000", "1000 10 1000", 0), "a station with no range reaches nobody, not even the outpost itself");

		// No radio of theirs on the band: silence.
		ctx.Equal(0, LF_PirateRadioPlayer.Update(0, near, SUNDAY), "a player with no radio on hears nothing");
		ctx.EqualStr("", LF_PirateRadioPlayer.Playing(), "nothing plays for a player with no radio on");
		ctx.Equal(0, sink.m_iPlays, "the speaker was never asked to play");

		// Tuning in starts the week's line (week 2001 of four rows: row b).
		if (!RedProof())
			ctx.Equal(1, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY), "tuning in near the outpost starts the line");

		ctx.EqualStr("KEY_B", LF_PirateRadioPlayer.Playing(), "the line that plays is the boat week's");
		ctx.EqualStr("KEY_B", sink.m_sLast, "the speaker was handed the boat week's line");
		ctx.Equal(1, sink.m_iPlays, "one start");

		// Staying tuned does not restart it; a line that ran out loops.
		ctx.Equal(0, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY + 3), "staying tuned changes nothing");
		ctx.Equal(1, sink.m_iPlays, "the line is not restarted while it plays");
		sink.m_bFinished = true;
		ctx.Equal(0, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY + 12), "a finished line loops without a change of state");
		ctx.Equal(2, sink.m_iPlays, "the finished line was started again");
		ctx.Equal(1, LF_PirateRadioPlayer.Loops(), "one loop counted");

		// A new boat week changes the line without a gap in tuning.
		ctx.Equal(1, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY + WEEK_S), "the next boat week starts the next line");
		ctx.EqualStr("KEY_C", LF_PirateRadioPlayer.Playing(), "the new week's line plays");
		ctx.Equal(1, sink.m_iStops, "the old line was cut off");

		// Tuning away stops it.
		int stopsBefore = sink.m_iStops;
		if (!RedProof())
			ctx.Equal(-1, LF_PirateRadioPlayer.Update(STATION_KHZ + 200, near, SUNDAY + WEEK_S), "tuning to the next channel stops the line");

		ctx.EqualStr("", LF_PirateRadioPlayer.Playing(), "nothing plays on a neighbouring channel");
		ctx.Equal(stopsBefore + 1, sink.m_iStops, "the speaker was told to stop");

		// Tuned again, then out of reach: stops; back in reach: plays.
		ctx.Equal(1, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY + WEEK_S), "tuning back in starts the line again");
		ctx.Equal(-1, LF_PirateRadioPlayer.Update(STATION_KHZ, far, SUNDAY + WEEK_S), "walking out of reach of the outpost stops the line");
		ctx.EqualStr("", LF_PirateRadioPlayer.Playing(), "nothing plays out of reach");
		ctx.Equal(1, LF_PirateRadioPlayer.Update(STATION_KHZ, near, SUNDAY + WEEK_S), "walking back in reach starts it");

		// Switching the radio off (the frequency reads 0) stops it too.
		ctx.Equal(-1, LF_PirateRadioPlayer.Update(0, near, SUNDAY + WEEK_S), "switching the radio off stops the line");
		ctx.EqualStr("", LF_PirateRadioPlayer.Playing(), "nothing plays with the radio off");

		LF_PirateRadioPlayer.ResetStatics();
		LF_PirateRadio.ResetStatics();
	}
}
