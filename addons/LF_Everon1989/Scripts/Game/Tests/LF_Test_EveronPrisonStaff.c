// red-proof: to be recorded from `tools\cli test --no-build --red LF_Test_EveronPrisonStaff`: RedProof() skips the spawn and the index lookup, so every `spawns` and `resolves through the pack index` assertion fails.
//! #5666 (DT-13 of the Correctional Center chapter, #5644): under the Everon 1989 header (the pack leg of
//! `tools\cli test`), the warden, the cook, the property clerk and the two inmates each spawn as a person with a
//! name, the `townsfolk` role, a place id and the authored clothes (the inmates in the pack's prison coverall),
//! reach a voiced dialogue by id through the pack's index overlay, and every line has its caption, a sound event,
//! a length and a mouth envelope. The warden promises supper, and both inmates talk about the laundry tokens.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPrisonStaff : LF_Test
{
	static const ResourceName WARDEN = "{E116B83B924EBAAB}Prefabs/Characters/Prison/LF_Npc_PrisonWarden.et";
	static const ResourceName COOK = "{A7FBEE7EE6395045}Prefabs/Characters/Prison/LF_Npc_PrisonCook.et";
	static const ResourceName CLERK = "{3183F6BC9C8B380C}Prefabs/Characters/Prison/LF_Npc_PrisonPropertyClerk.et";
	static const ResourceName INMATE_LAUNDRY = "{D853393E802E248B}Prefabs/Characters/Prison/LF_Npc_PrisonInmateLaundry.et";
	static const ResourceName INMATE_YARD = "{75EA0194066BE2B4}Prefabs/Characters/Prison/LF_Npc_PrisonInmateYard.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/prison-staff";
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountWorn(IEntity npc, array<string> wanted, out string wornNames)
	{
		int matched = 0;
		IEntity child = npc.GetChildren();
		while (child)
		{
			if (child.FindComponent(BaseLoadoutClothComponent))
			{
				string name = LF_Utils.GetPrefabName(child);
				wornNames += name + " ";
				foreach (string file : wanted)
				{
					if (name.IndexOf(file) != -1)
					{
						matched++;
						break;
					}
				}
			}

			child = child.GetSibling();
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPerson(LF_TestContext ctx, ResourceName prefab, string who, string fullName, string speaker, string id, array<string> clothes, array<string> lineIds)
	{
		// The act: spawn the person, and resolve the dialogue by id.
		IEntity npc;
		ResourceName conf;
		if (!RedProof())
		{
			npc = LF_Utils.SpawnEntityPrefab(prefab, "0 -50 0");
			conf = LF_DialogueRegistry.Resolve(id);
		}

		ctx.True(npc != null, who + " spawns");
		if (npc)
		{
			string actual;
			CharacterIdentityComponent identityComp = CharacterIdentityComponent.Cast(npc.FindComponent(CharacterIdentityComponent));
			if (identityComp && identityComp.GetIdentity())
				actual = identityComp.GetIdentity().GetName() + " " + identityComp.GetIdentity().GetSurname();

			ctx.True(actual.IndexOf(fullName) != -1, who + " has the name " + fullName + " (is: " + actual + ")");
			ctx.EqualStr("townsfolk", LF_Roles.RoleOf(npc), who + " has the townsfolk role");

			LF_PlaceComponent place = LF_PlaceComponent.Cast(npc.FindComponent(LF_PlaceComponent));
			ctx.NotNull(place, who + " has a place component");
			if (place)
				ctx.EqualStr(id, place.GetPlaceId(), who + " has the place id " + id);

			string wornNames;
			int matched = CountWorn(npc, clothes, wornNames);
			ctx.Equal(clothes.Count(), matched, who + " wears all " + clothes.Count() + " authored clothes (wears: " + wornNames + ")");

			ctx.NotNull(LF_DialogueComponent.ConfigOf(npc), who + " has a conversation through its dialogue component");
			SCR_EntityHelper.DeleteEntityAndChildren(npc);
		}

		ctx.True(!conf.IsEmpty(), who + "'s dialogue id " + id + " resolves through the pack index");
		if (conf.IsEmpty())
			return;

		LF_DialogueConfig config = LF_DialogueConfig.Load(conf);
		ctx.NotNull(config, who + "'s dialogue loads");
		if (!config)
			return;

		ctx.True(config.m_sSoundProject != "", who + " has an audio project");
		ctx.True(WidgetManager.Translate(config.m_sSpeakerKey) == speaker, who + "'s speaker caption is " + speaker);

		array<string> problems = {};
		LF_DialogueFlow.Problems(config, problems);
		ctx.Equal(0, problems.Count(), who + "'s dialogue is playable");

		foreach (string lineId : lineIds)
		{
			LF_DialogueLine line = LF_DialogueFlow.FindLine(config, lineId);
			ctx.NotNull(line, who + " has the line " + lineId);
			if (!line)
				continue;

			string caption = WidgetManager.Translate(line.m_sTextKey);
			ctx.True(caption != line.m_sTextKey && !caption.IsEmpty(), lineId + " has its caption in the string table");
			ctx.False(line.IsTextOnly(), lineId + " is voiced");
			ctx.True(!line.m_sEvent.IsEmpty(), lineId + " has a sound event");
			ctx.True(line.m_fSeconds > 0.5, lineId + " has a length");
			ctx.True(line.m_sMouth.Length() >= Math.Floor(line.m_fSeconds / LF_DialogueFlow.MOUTH_STEP) - 1, lineId + " has a mouth envelope as long as its recording");
		}

		LF_DialogueNode greet = LF_DialogueFlow.FindNode(config, config.m_sStart);
		ctx.NotNull(greet, who + "'s start node exists");
		if (!greet || !greet.m_aOptions)
			return;

		ctx.Equal(2, greet.m_aOptions.Count(), who + "'s greeting offers two replies");
		foreach (LF_DialogueOption option : greet.m_aOptions)
		{
			string reply = WidgetManager.Translate(option.m_sTextKey);
			ctx.True(reply != option.m_sTextKey && !reply.IsEmpty(), "reply " + option.m_sTextKey + " has its text in the string table");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSays(LF_TestContext ctx, string id, string lineId, string phrase)
	{
		LF_DialogueConfig config = LF_DialogueConfig.Load(LF_DialogueRegistry.Resolve(id));
		if (!config)
			return;

		LF_DialogueLine line = LF_DialogueFlow.FindLine(config, lineId);
		if (!line)
			return;

		ctx.True(WidgetManager.Translate(line.m_sTextKey).IndexOf(phrase) != -1, id + " " + lineId + " says: " + phrase);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");

		CheckPerson(ctx, WARDEN, "the warden", "Armand Thibault", "Warden Thibault", "prison_warden",
			{"Jacket_Suit_01_Grey_V1.et", "Pants_Suit_01_grey_V1.et", "CombatBoots_US_01.et"},
			{"greet", "out", "bye"});

		CheckPerson(ctx, COOK, "the cook", "Bastien Roux", "Bastien Roux", "prison_cook",
			{"Shirt_CottonShirt_01_V2.et", "Pants_Trousers_01_LightBrown.et", "CombatBoots_US_01.et", "Hat_FlatCap_01_lightgrey.et"},
			{"greet", "shift", "bye"});

		CheckPerson(ctx, CLERK, "the property clerk", "Lucien Faure", "Lucien Faure", "prison_property_clerk",
			{"Jacket_Suit_01_Brown_V1.et", "Pants_Trousers_01_DarkBrown.et", "CombatBoots_US_01.et"},
			{"greet", "bag", "bye"});

		CheckPerson(ctx, INMATE_LAUNDRY, "the laundry inmate", "Yves Garnier", "Yves Garnier", "prison_inmate_laundry",
			{"PrisonCoverall.et", "Pants_Trousers_01_DarkGrey.et", "CombatBoots_Soviet_01_Dirty.et"},
			{"greet", "tokens", "bye"});

		CheckPerson(ctx, INMATE_YARD, "the yard inmate", "Denis Colbert", "Denis Colbert", "prison_inmate_yard",
			{"PrisonCoverall.et", "Pants_Trousers_01_DarkGrey.et", "CombatBoots_US_01.et", "Hat_Knitted_01_black.et"},
			{"greet", "laundry", "bye"});

		CheckSays(ctx, "prison_warden", "out", "Behave and you're out by supper");
		CheckSays(ctx, "prison_cook", "shift", "a minute off your term");
		CheckSays(ctx, "prison_property_clerk", "bag", "your term is done");
		CheckSays(ctx, "prison_inmate_laundry", "greet", "tokens");
		CheckSays(ctx, "prison_inmate_yard", "laundry", "tokens");
	}
}
