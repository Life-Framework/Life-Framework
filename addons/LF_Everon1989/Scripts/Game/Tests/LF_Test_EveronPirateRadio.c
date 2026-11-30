// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_PirateRadioPlayer,LF_Test_EveronPirateRadio`: RED-OK everon/pirate-radio (15 assertions fail: the hook installs an empty station, so no frequency, no rows, no dialogue and no reach).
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

		// #5288 playback: every row's key has a recording in the pack dialogue, and the station has a reach.
		ctx.True(LF_PirateRadio.RangeM() > 0, "the station reaches some distance around its outpost");
		string dialogueId = LF_PirateRadio.DialogueId();
		ctx.True(!dialogueId.IsEmpty(), "the pack names the dialogue that holds the recordings");
		LF_DialogueConfig voiced = LF_Dialogue.ConfigById(dialogueId);
		ctx.NotNull(voiced, "the recordings' dialogue '" + dialogueId + "' resolves through the pack index");
		if (voiced)
		{
			ctx.True(!voiced.m_sSoundProject.IsEmpty() && Resource.Load(voiced.m_sSoundProject).IsValid(), "the dialogue's audio project loads");
			foreach (string key, bool unused : seen)
			{
				LF_DialogueLine clip = LF_DialogueFlow.FindLine(voiced, LF_DialogueFlow.SpokenFor(voiced, key));
				ctx.NotNull(clip, "the key " + key + " has a recorded line");
				if (!clip)
					continue;

				ctx.True(!clip.m_sEvent.IsEmpty() && clip.m_fSeconds > 3, "the line for " + key + " has a sound event and a real length");
				ctx.EqualStr(WidgetManager.Translate(key), WidgetManager.Translate(clip.m_sTextKey), "the caption of " + key + " is the line's own text");
			}
		}

		LF_PirateRadio.ResetStatics();
	}
}
