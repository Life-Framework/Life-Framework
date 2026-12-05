// red-proof: 2026-12-05 (#7238): on main every resident spoke with their dialogue's one speaker key, so
//   `a live resident's talk window shows their own name` failed (`#LF-Dialogue_Resident_Name` for
//   `LF-Resident_speaker_probe_Name`). RedProof() skips the spawn sweep for the batched --red run.
//! residents/speaker-name: the talk window shows the resident's own name (#7238). Residents share prefabs and so
//! a dialogue, and a dialogue has one speaker key; the spawner puts the resident's `LF-Resident_<id>_Name` on the
//! character (replicated) and `LF_DialogueComponent.SpeakerKeyOf` is what the scene shows. A character with no
//! name of its own (a placed NPC, a resident with no name row) keeps its dialogue's speaker.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ResidentSpeakerName : LF_Test
{
	protected static const string SHOP_KIND = "test_residents_speaker_shop";
	protected static const string HOME_KIND = "test_residents_speaker_home";
	protected static const string PROBE_ID = "speaker_probe";
	protected static const string NAMELESS_ID = "speaker_nameless";
	protected static const ResourceName PLACE_PREFAB = "{25C8B889A777399D}Prefabs/Props/Infrastructure/ConeTraffic/ConeTraffic_01_red.et";
	protected static const ResourceName ANCHOR_PREFAB = "{CCED18E36D627B1D}Prefabs/Systems/Residents/LF_ResidentAnchor.et";
	protected static const int WORK_MINUTE = 450;	// 07:30

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "residents/speaker-name";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAnchor(LF_TestContext ctx, string id, vector at)
	{
		IEntity anchor = LF_Utils.SpawnEntityPrefab(ANCHOR_PREFAB, at, "0 0 0", false);
		ctx.NotNull(anchor, "anchor '" + id + "' spawns");
		if (!anchor)
			return null;

		LF_ResidentAnchorComponent comp = LF_ResidentAnchorComponent.Cast(anchor.FindComponent(LF_ResidentAnchorComponent));
		if (comp)
			comp.SetAnchorId(id);

		return anchor;
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ResidentDef MakeResident(string id)
	{
		LF_ResidentDef def = LF_ResidentDef.Make(id, HOME_KIND, SHOP_KIND);
		def.Add("06:00", "home", "bench");
		def.Add("07:00", "work", "counter", "wave");
		def.Add("18:00", "home", "bench");
		return def;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The choice itself: an own key wins, an empty one leaves the dialogue's.
		ctx.EqualStr("#own", LF_DialogueComponent.PickSpeaker("#own", "#shared"), "an own speaker key wins");
		ctx.EqualStr("#shared", LF_DialogueComponent.PickSpeaker("", "#shared"), "no own key keeps the dialogue's");
		ctx.EqualStr("#" + "LF-Resident_morton_girard_Name", LF_ResidentSpawner.SpeakerKeyOf("morton_girard"), "a resident's speaker key is their name row");

		IEntity vault = LF_Places.Find(LF_Bank.PLACE_KIND, LF_TestAnnex.BANK_VAULT);
		ctx.NotNull(vault, "the annex vault is placed, to spawn the stand-ins near");
		if (!vault)
			return;

		vector shopAt = vault.GetOrigin() + "0 -20 0";
		vector homeAt = shopAt + "600 0 0";
		IEntity shop = LF_Utils.SpawnEntityPrefab(PLACE_PREFAB, shopAt, "0 0 0", false);
		IEntity home = LF_Utils.SpawnEntityPrefab(PLACE_PREFAB, homeAt, "0 0 0", false);
		ctx.True(shop && home, "the test shop and home spawn");
		if (!shop || !home)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(shop);
			SCR_EntityHelper.DeleteEntityAndChildren(home);
			return;
		}

		ctx.True(LF_Places.Register(SHOP_KIND, "speaker_shop", shop), "the shop is placed");
		ctx.True(LF_Places.Register(HOME_KIND, "speaker_home", home), "the home is placed");
		vector counterAt = shopAt + "3 0 4";
		IEntity counter = SpawnAnchor(ctx, "counter", counterAt);
		IEntity bench = SpawnAnchor(ctx, "bench", homeAt + "2 0 2");

		// Two residents on the one default prefab (so one dialogue): one has a name row, one has none.
		LF_ResidentsConfig config = new LF_ResidentsConfig();
		config.m_iSpawnRadiusM = 150;
		config.m_iDespawnRadiusM = 200;
		config.m_iMaxLive = 24;
		config.m_aResidents = {};
		config.m_aResidents.Insert(MakeResident(PROBE_ID));
		config.m_aResidents.Insert(MakeResident(NAMELESS_ID));
		LF_ResidentsConfig.UseForTest(config);
		LF_ResidentTimetable.Load(config);
		LF_ResidentSpawner.ResetStatics();

		LF_Test_ResidentSpawner_Players players = new LF_Test_ResidentSpawner_Players();
		players.m_aAt.Insert(shopAt + "30 0 0");
		if (!RedProof())
			LF_ResidentSpawner.SweepAt(WORK_MINUTE, players);

		IEntity probe = LF_ResidentSpawner.GetLive(PROBE_ID);
		IEntity nameless = LF_ResidentSpawner.GetLive(NAMELESS_ID);
		ctx.NotNull(probe, "the resident with a name row is live");
		ctx.NotNull(nameless, "the resident with no name row is live");
		if (probe && nameless)
		{
			LF_DialogueConfig shared = LF_DialogueComponent.ConfigOf(probe);
			ctx.NotNull(shared, "both share one playable dialogue");
			if (shared)
			{
				ctx.EqualStr("#" + "LF-Resident_speaker_probe_Name", LF_DialogueComponent.SpeakerKeyOf(probe, shared), "a live resident's talk window shows their own name");
				ctx.True(LF_DialogueComponent.SpeakerKeyOf(probe, shared) != shared.m_sSpeakerKey, "the speaker is not the dialogue's shared one");
				ctx.EqualStr(shared.m_sSpeakerKey, LF_DialogueComponent.SpeakerKeyOf(nameless, shared), "a resident with no name row keeps the dialogue's speaker");
			}
		}

		// A placed NPC (no resident id) keeps the speaker of its dialogue.
		IEntity placed = LF_Utils.SpawnEntityPrefab(LF_ResidentSpawner.DEFAULT_PREFAB, shopAt + "0 0 25", "0 0 0", true);
		ctx.NotNull(placed, "a placed NPC spawns on the same prefab");
		if (placed)
		{
			LF_DialogueConfig placedConfig = LF_DialogueComponent.ConfigOf(placed);
			ctx.NotNull(placedConfig, "the placed NPC has a playable dialogue");
			if (placedConfig)
				ctx.EqualStr(placedConfig.m_sSpeakerKey, LF_DialogueComponent.SpeakerKeyOf(placed, placedConfig), "a placed NPC keeps its dialogue's speaker");

			SCR_EntityHelper.DeleteEntityAndChildren(placed);
		}

		LF_ResidentSpawner.DespawnAll();
		LF_ResidentSpawner.ResetStatics();
		LF_ResidentTimetable.ResetStatics();
		LF_ResidentsConfig.Reload();
		LF_Places.Unregister(SHOP_KIND, "speaker_shop");
		LF_Places.Unregister(HOME_KIND, "speaker_home");
		SCR_EntityHelper.DeleteEntityAndChildren(counter);
		SCR_EntityHelper.DeleteEntityAndChildren(bench);
		SCR_EntityHelper.DeleteEntityAndChildren(shop);
		SCR_EntityHelper.DeleteEntityAndChildren(home);
	}
}
