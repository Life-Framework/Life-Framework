// red-proof: observed with `tools\cli test --no-build --only LF_Test_EveronBreakCast` before the prefabs, strings and recordings existed: `the Old Pascal prefab loads`, `the dialogue resolves through the index` and every line check failed; with the hook on, `tools\cli test --no-build --red LF_Test_EveronBreakCast` skips loading the prefabs and the dialogues so every assertion behind them fails (RED-OK everon/break-cast).
//! #5327 (BB-12 of #5215, the prison break cast): under the Everon 1989 header (the pack leg of `tools\cli test`)
//! Old Pascal's prefab carries the break contact component, the driver's prefab is a dressed man, every contact answer, the driver's refusal and the three police radio lines have a pack string, and
//! each is a recorded line (a sound event, a length and a mouth envelope) whose wav loads.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronBreakCast : LF_Test
{
	static const ResourceName PASCAL_PREFAB = "{5327D0A1C4E7B2A1}Prefabs/Characters/Break/LF_Npc_OldPascal.et";
	static const ResourceName DRIVER_PREFAB = "{5327D0A1C4E7B3A1}Prefabs/Characters/Break/LF_Npc_BreakDriver.et";
	static const ResourceName PASCAL_DIALOGUE = "{6161A5B91B90B6CE}Configs/Dialogue/LF_Dialogue_OldPascal.conf";
	static const ResourceName DRIVER_DIALOGUE = "{CDEF8FFC98C205ED}Configs/Dialogue/LF_Dialogue_BreakDriver.conf";
	static const ResourceName RADIO_DIALOGUE = "{905FDD950F127D60}Configs/Dialogue/LF_Dialogue_BreakRadio.conf";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/break-cast";
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasText(string key)
	{
		string text = WidgetManager.Translate(key);
		return !key.IsEmpty() && !text.IsEmpty() && text != key;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPrefabs(LF_TestContext ctx)
	{
		Resource pascal;
		if (!RedProof())
			pascal = Resource.Load(PASCAL_PREFAB);

		ctx.True(pascal && pascal.IsValid(), "the Old Pascal prefab loads");
		if (pascal && pascal.IsValid())
		{
			ctx.True(SCR_BaseContainerTools.FindComponentSource(pascal, LF_PrisonBreakContactComponent) != null, "Old Pascal carries the prison break contact component");
		}

		Resource driver;
		if (!RedProof())
			driver = Resource.Load(DRIVER_PREFAB);

		ctx.True(driver && driver.IsValid(), "the driver prefab loads");
		if (driver && driver.IsValid())
			ctx.True(SCR_BaseContainerTools.FindComponentSource(driver, BaseLoadoutManagerComponent) != null, "the driver is dressed from the loadout");

	}

	//------------------------------------------------------------------------------------------------
	//! One dialogue: every line is a recorded one with the audio project loading, and `keys` (each a string key
	//! the game speaks) all have a pack string and a line voiced for them.
	protected void CheckDialogue(LF_TestContext ctx, string id, ResourceName path, array<string> keys)
	{
		LF_DialogueConfig config;
		if (!RedProof())
			config = LF_DialogueConfig.Layered(path);

		ctx.NotNull(config, id + ": the dialogue loads");
		if (!config)
			return;

		ctx.True(!config.m_sSoundProject.IsEmpty() && Resource.Load(config.m_sSoundProject).IsValid(), id + ": the audio project loads");
		foreach (LF_DialogueLine line : config.m_aLines)
		{
			if (!line)
				continue;

			string where = id + "/" + line.m_sId;
			ctx.True(!line.m_sEvent.IsEmpty(), where + ": has a sound event");
			ctx.True(line.m_fSeconds > 0, where + ": has a length");
			ctx.True(!line.m_sMouth.IsEmpty(), where + ": has a mouth envelope");
			ctx.True(HasText(line.m_sTextKey), where + ": has a caption string");
		}

		foreach (string key : keys)
		{
			ctx.True(HasText(key), id + ": the pack has a string for " + key);
			bool voiced;
			foreach (LF_DialogueLine line2 : config.m_aLines)
			{
				if (line2 && line2.m_sForKey == key && !line2.m_sEvent.IsEmpty())
					voiced = true;
			}

			ctx.True(voiced, id + ": " + key + " is voiced");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every recorded wav loads (the resource database knows it and it carries a sample).
	protected void CheckWavs(LF_TestContext ctx, array<ResourceName> wavs)
	{
		foreach (ResourceName wav : wavs)
		{
			Resource res;
			if (!RedProof())
				res = Resource.Load(wav);

			ctx.True(res && res.IsValid(), "the recording loads: " + wav);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		CheckPrefabs(ctx);

		array<string> pascalKeys = {
			"#LF-PrisonBreak_NoneInside", "#LF-PrisonBreak_SentenceShort", "#LF-PrisonBreak_NeedOfficers",
			"#LF-PrisonBreak_Cooldown", "#LF-PrisonBreak_BigJob", "#LF-PrisonBreak_NotMember",
			"#LF-PrisonBreak_NotFree", "#LF-PrisonBreak_Off", "#LF-PrisonBreak_Running",
			"#LF-PrisonBreak_Unavailable", "#LF-PrisonBreak_Plan", "#LF-PrisonBreak_Ready"
		};
		CheckDialogue(ctx, "old_pascal", PASCAL_DIALOGUE, pascalKeys);

		array<string> driverKeys = {"#LF-PrisonBreakExtract_NotEscapee"};
		CheckDialogue(ctx, "break_driver", DRIVER_DIALOGUE, driverKeys);
		ctx.EqualStr("Not you.", WidgetManager.Translate("#LF-PrisonBreakExtract_NotEscapee"), "the driver's refusal is the pack's line");

		array<string> radioKeys = {"#LF-PrisonBreakCast_RadioStart", "#LF-PrisonBreakCast_RadioSpotted", "#LF-PrisonBreakCast_RadioOver"};
		CheckDialogue(ctx, "break_radio", RADIO_DIALOGUE, radioKeys);

		array<ResourceName> wavs = {
			"{98499E37FBA97410}Sounds/Dialogue/old_pascal/old_pascal_big_job.wav",
			"{C12908ED7A5E25C5}Sounds/Dialogue/old_pascal/old_pascal_cooldown.wav",
			"{684B6CEEA973ABEB}Sounds/Dialogue/old_pascal/old_pascal_none_inside.wav",
			"{671187349E3AC2E1}Sounds/Dialogue/old_pascal/old_pascal_not_free.wav",
			"{C1B0E189980F8E0B}Sounds/Dialogue/old_pascal/old_pascal_not_member.wav",
			"{29FF8FC1F1144F4A}Sounds/Dialogue/old_pascal/old_pascal_off.wav",
			"{94EE710753DAD8B0}Sounds/Dialogue/old_pascal/old_pascal_officers.wav",
			"{EC354AA8D62A7C8A}Sounds/Dialogue/old_pascal/old_pascal_plan.wav",
			"{C89B5167600AFC00}Sounds/Dialogue/old_pascal/old_pascal_ready.wav",
			"{C82C610D73697B76}Sounds/Dialogue/old_pascal/old_pascal_running.wav",
			"{E846B8E5A4B1C025}Sounds/Dialogue/old_pascal/old_pascal_sentence_short.wav",
			"{8AEC10D07B92634C}Sounds/Dialogue/old_pascal/old_pascal_unavailable.wav",
			"{D848F9C43C0D475C}Sounds/Dialogue/break_driver/break_driver_get_in.wav",
			"{06CD17B7695E32FE}Sounds/Dialogue/break_driver/break_driver_not_you.wav",
			"{B2E3F2FA56A12BDA}Sounds/Dialogue/break_radio/break_radio_over.wav",
			"{FE105736310D1ACA}Sounds/Dialogue/break_radio/break_radio_spotted.wav",
			"{26E0C9EAA5D44D5E}Sounds/Dialogue/break_radio/break_radio_start.wav"
		};
		CheckWavs(ctx, wavs);
	}
}
