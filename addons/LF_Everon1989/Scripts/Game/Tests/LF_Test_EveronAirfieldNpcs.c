// red-proof: 2026-12-03 (#6248, Talk radius): with the instructor prefab at the old `Radius 3` `--only LF_Test_EveronAirfieldNpcs` fails `- the flight instructor's Talk context stays within a person's reach (radius 3)`; at 0.6 it passes. Earlier: observed 2026-11-30 (#5292) with `tools\cli test --no-build --red LF_Test_EveronAirfieldNpcs`: RedProof() skips the spawn and the index lookup, so `- the helicopter dealer spawns` and `- the helicopter dealer's dialogue id heli_dealer resolves through the pack index` fail, RED PROOF OK. Green without the hook (pack leg, worlds=LF_Everon1989_Test).
//! #5292 in game: under the Everon 1989 header (the pack leg of `tools\cli test`), the flight instructor
//! (Pete Harlan) and the helicopter dealer (Walter Vance) each spawn as a person with a name, the
//! `townsfolk` role, a place id and the authored clothes, reach a voiced dialogue by id through the pack's
//! index overlay, and every line has its caption, a sound event, a length and a mouth envelope. The
//! instructor says the four gates and the dealer asks for the license first. Found by prefab and place id.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronAirfieldNpcs : LF_Test
{
	static const ResourceName INSTRUCTOR = "{6B6B8C458D2572A7}Prefabs/Characters/Airfield/LF_Npc_FlightInstructor.et";
	static const ResourceName DEALER = "{6C15AD6764DB04FB}Prefabs/Characters/Airfield/LF_Npc_HeliDealer.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/airfield-npcs";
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
	//! Radius of the NPC's "Talk" action context, 0 when it has none.
	protected static float TalkRadius(IEntity npc)
	{
		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(npc.FindComponent(BaseActionsManagerComponent));
		if (!manager)
			return 0;

		array<UserActionContext> contexts = {};
		manager.GetContextList(contexts);
		foreach (UserActionContext context : contexts)
		{
			if (context && context.GetContextName() == "Talk")
				return context.GetRadius();
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPerson(LF_TestContext ctx, ResourceName prefab, string who, string fullName, string id, array<string> clothes, array<string> lineIds)
	{
		// The act: spawn the NPC, and resolve its dialogue by id.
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

			// A Talk sphere wider than a person swallows the props beside the NPC: at 3 m the flight instructor's Talk row won
			// the aim over the flight desk's own rows (#6248, f49e0e35a), so the desk could not be used from any side.
			float talkRadius = TalkRadius(npc);
			ctx.True(talkRadius > 0 && talkRadius <= 1.0, who + "'s Talk context stays within a person's reach (radius " + talkRadius + ")");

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
		ctx.True(WidgetManager.Translate(config.m_sSpeakerKey) == fullName, who + "'s speaker caption is " + fullName);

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
			ctx.True(line.m_fSeconds > 1.0, lineId + " has a length");
			ctx.True(line.m_sMouth.Length() >= Math.Floor(line.m_fSeconds / LF_DialogueFlow.MOUTH_STEP) - 1, lineId + " has a mouth envelope as long as its recording");
		}

		LF_DialogueNode greet = LF_DialogueFlow.FindNode(config, config.m_sStart);
		ctx.NotNull(greet, who + "'s start node exists");
		if (!greet || !greet.m_aOptions)
			return;

		ctx.Equal(4, greet.m_aOptions.Count(), who + "'s greeting offers four replies");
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

		CheckPerson(ctx, INSTRUCTOR, "the flight instructor", "Pete Harlan", "flight_instructor",
			{"Jacket_Denim_01_brownShirt.et", "Pants_Trousers_01_DarkBrown.et", "CombatBoots_US_01.et", "Hat_FlatCap_01_darkgrey.et"},
			{"greet", "brief", "pass", "fail", "retake", "bye"});

		CheckPerson(ctx, DEALER, "the helicopter dealer", "Walter Vance", "heli_dealer",
			{"Jacket_Suit_01_black_V1.et", "Pants_Suit_01_black_V1.et", "CombatBoots_US_01.et"},
			{"greet", "pitch", "license", "sold", "bye"});

		CheckSays(ctx, "flight_instructor", "brief", "Hover at the first marker");
		CheckSays(ctx, "flight_instructor", "fail", "name the gate");
		CheckSays(ctx, "heli_dealer", "license", "No pilot license, no sale");
	}
}
