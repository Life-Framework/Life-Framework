// red-proof: observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EveronWatcherFarmerVoice`: RedProof() skips loading the role conversation and the prefab's conversation, so `RED-OK everon/watcher-farmer-voice (fails with the hook on, 8 assertions)`.
//! everon/watcher-farmer-voice (#5289): the watchdog farmer is a farmer you can talk to. His prefab carries the
//! `farmer` role next to `LF_WatcherComponent`; that role's conversation (`role_farmer` with the pack's voiced
//! `role_farmer_everon` patch) loads under the Everon 1989 header, every line has a sound event, a length and a mouth
//! envelope and no node speaks a bare caption key.
//! The offline twin is `validate-dialogue-voices` (clip on disk, voice, hash).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronWatcherFarmerVoice : LF_Test
{
	static const ResourceName WATCHER_PREFAB = "{3C91D5E0B47A8F26}Prefabs/Characters/Residents/LF_Watcher_Farmer.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/watcher-farmer-voice";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.NotNull(LF_MissionHeader.GetCurrent(), "the pack leg runs under an LF mission header");
		LF_Roles.ResetStatics();

		LF_DialogueConfig config;
		if (!RedProof())
			config = LF_Roles.DialogueFor("farmer");

		CheckConversation(ctx, config);
		CheckPrefab(ctx);

		LF_Roles.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckConversation(LF_TestContext ctx, LF_DialogueConfig config)
	{
		ctx.NotNull(config, "the farmer role has a playable conversation");
		if (!config)
			return;

		ctx.True(!config.m_sSoundProject.IsEmpty(), "the farmer conversation names an audio project");
		if (!config.m_aLines || config.m_aLines.IsEmpty())
		{
			ctx.True(false, "the farmer conversation has lines");
			return;
		}

		foreach (LF_DialogueLine line : config.m_aLines)
		{
			if (!line)
				continue;

			string where = "farmer/" + line.m_sId;
			ctx.True(!line.m_sEvent.IsEmpty(), where + ": has a sound event");
			ctx.True(line.m_fSeconds > 0, where + ": has a length");
			ctx.True(!line.m_sMouth.IsEmpty(), where + ": has a mouth envelope");
		}

		foreach (LF_DialogueNode node : config.m_aNodes)
		{
			if (!node || node.m_sLine.IsEmpty())
				continue;

			ctx.False(LF_DialogueFlow.IsRaw(node.m_sLine), "farmer/" + node.m_sId + ": speaks a recorded line, not a bare caption key");
			ctx.NotNull(LF_DialogueFlow.FindLine(config, node.m_sLine), "farmer/" + node.m_sId + ": its line " + node.m_sLine + " exists");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The placed watcher: the farmer role and the watching component on one character, so he talks and he still watches.
	protected void CheckPrefab(LF_TestContext ctx)
	{
		IEntity farmer = LF_Utils.SpawnEntityPrefab(WATCHER_PREFAB, "0 0 0");
		ctx.NotNull(farmer, "the watchdog farmer prefab spawns");
		if (!farmer)
			return;

		ctx.True(LF_Roles.RoleOf(farmer) == "farmer", "the watchdog farmer carries the farmer role");
		ctx.NotNull(LF_Component<LF_WatcherComponent>.Find(farmer), "the watchdog farmer still carries LF_WatcherComponent");

		LF_DialogueConfig talk;
		if (!RedProof())
			talk = LF_Roles.DialogueOf(farmer);

		ctx.NotNull(talk, "the watchdog farmer has a conversation a player can start");

		LF_TestCharacterFixture.Delete(farmer);
		LF_Watcher.ResetStatics();
	}
}
