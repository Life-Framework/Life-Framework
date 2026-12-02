// red-proof: observed 2026-11-30 with `tools\cli test --no-build --only LF_Test_EveronCrewRobVoice` before the dialogue conf, the recordings and the three attendant strings existed: FAIL "the crew dialogue loads", every line check behind it, and "the pack has a string for #LF-CrewRob_ClerkOkay". Green after the pipeline wrote them; `--red` skips the loads so every assertion behind them fails.
//! #5221 (CN-3 of #5213): under the Everon 1989 header (the pack leg of `tools\cli test`) the crew job at the fuel
//! till is heard. The pack dialogue `crew_fuel_attendant` has the robber's "Hands where I can see them!" and the
//! attendant's three answers; each line key resolves to a recorded `.wav` under `Sounds/Dialogue/crew_fuel_attendant/`
//! (Piper ljspeech, licence-safe for public videos), and its caption is the pack table's US English text.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronCrewRobVoice : LF_Test
{
	static const ResourceName CONF = "{845172CC6A9BDA88}Configs/Dialogue/LF_Dialogue_CrewFuelAttendant.conf";
	static const string SOUND_DIR = "Sounds/Dialogue/crew_fuel_attendant/";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/crew-rob-voice";
	}

	//------------------------------------------------------------------------------------------------
	//! One expected line: its id, the string key the till speaks it for, and what the table must say.
	protected void CheckLine(LF_TestContext ctx, LF_DialogueConfig config, string id, string forKey, string text)
	{
		LF_DialogueLine line = LF_DialogueFlow.FindLine(config, id);
		ctx.NotNull(line, id + ": the line is in the dialogue");
		if (!line)
			return;

		ctx.EqualStr(forKey, line.m_sForKey, id + ": spoken for " + forKey);
		ctx.True(!line.m_sEvent.IsEmpty(), id + ": has a sound event");
		ctx.True(line.m_fSeconds > 0, id + ": has a length");
		ctx.True(!line.m_sMouth.IsEmpty(), id + ": has a mouth envelope");
		ctx.EqualStr(text, WidgetManager.Translate(forKey), id + ": the key is the pack's US English text");
		ctx.EqualStr(text, WidgetManager.Translate(line.m_sTextKey), id + ": the caption is the same text");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_DialogueConfig config;
		if (!RedProof())
			config = LF_DialogueConfig.Layered(CONF);

		ctx.NotNull(config, "the crew dialogue loads");
		if (!config)
			return;

		ctx.EqualStr("crew_fuel_attendant", config.m_sId, "the dialogue is the crew fuel attendant");
		ctx.True(config.m_sSoundProject.Contains(SOUND_DIR), "the audio project is under " + SOUND_DIR);
		ctx.True(Resource.Load(config.m_sSoundProject).IsValid(), "the audio project loads");
		ctx.Equal(4, config.m_aLines.Count(), "the robber's line and the attendant's three answers");

		CheckLine(ctx, config, "hands_up", "#LF-CrewRob_HandsUp", "Hands where I can see them!");
		CheckLine(ctx, config, "okay", "#LF-CrewRob_ClerkOkay", "Okay, okay, take it!");
		CheckLine(ctx, config, "register", "#LF-CrewRob_ClerkRegister", "The register's open, don't shoot!");
		CheckLine(ctx, config, "gone", "#LF-CrewRob_ClerkGone", "They're gone, call the gendarmes!");

		// Every line's recording is a .wav under the dialogue's folder, and it loads.
		array<ResourceName> wavs = {
			"{A01B758284A82050}Sounds/Dialogue/crew_fuel_attendant/crew_fuel_attendant_hands_up.wav",
			"{65611EB420020C5B}Sounds/Dialogue/crew_fuel_attendant/crew_fuel_attendant_okay.wav",
			"{8C63E6BD448E72C6}Sounds/Dialogue/crew_fuel_attendant/crew_fuel_attendant_register.wav",
			"{8E89024F83564693}Sounds/Dialogue/crew_fuel_attendant/crew_fuel_attendant_gone.wav"
		};

		foreach (LF_DialogueLine line : config.m_aLines)
		{
			if (!line)
				continue;

			string suffix = SOUND_DIR + "crew_fuel_attendant_" + line.m_sId + ".wav";
			bool found;
			foreach (ResourceName wav : wavs)
			{
				if (wav.Contains(suffix))
					found = true;
			}

			ctx.True(found, line.m_sId + ": has a recording under " + SOUND_DIR);
		}

		foreach (ResourceName wav2 : wavs)
		{
			Resource res;
			if (!RedProof())
				res = Resource.Load(wav2);

			ctx.True(res && res.IsValid(), "the recording loads: " + wav2);
		}
	}
}
