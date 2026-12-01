// red-proof: the first run of `tools\cli test --no-build --only LF_Test_EveronRumors050` before the rows existed failed every row, line and clip check (RED-OK line in the PR); RedProof() skips the config read, so no row is found.
//! #5740 (IS-4 of the 0.5.0 hour hooks): the bar's voiced rumors lead to the prison, the poles, the reserve rota and
//! the supply board. Four rows of `Configs/Residents/LF_Rumors_Everon1989.conf` (told by the bar, plain rows, no
//! crime flag) each point at a place the island layers register and speak a recorded line of the bar's conversation
//! (`LF_Dialogue_RumorsBar.conf`): a caption in US English, a sound event, a length, and the line's clip in the
//! bar's audio project. The prison, pole, rota and supply lines say what is placed in the world now.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronRumors050 : LF_Test
{
	static const string BAR_CONVERSATION = "{1DD15AB2CC99721A}Configs/Dialogue/LF_Dialogue_RumorsBar.conf";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/rumors-050";
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_RumorDef FindRow(LF_RumorsConfig config, string id)
	{
		foreach (LF_RumorDef def : config.m_aRumors)
		{
			if (def && def.m_sId == id)
				return def;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! One hour-hook row: it exists, points at its place, is a plain row told by the bar, and its line is recorded
	//! (event, length, clip in the audio project) and its caption holds the hook words and nothing French.
	protected static void CheckHook(LF_TestContext ctx, LF_RumorsConfig config, LF_DialogueConfig bar, string id, string place, string hook)
	{
		LF_RumorDef row = FindRow(config, id);
		ctx.NotNull(row, id + ": the pack has the row");
		if (!row)
			return;

		ctx.EqualStr(place, row.m_sPlaceId, id + ": points at its place");
		ctx.False(row.m_bCrime, id + ": is a plain row, not a crime row");
		ctx.True(row.m_aGivers && row.m_aGivers.Find("bar") != -1, id + ": is told by the bar");

		LF_DialogueLine line;
		if (bar && bar.m_aLines)
		{
			foreach (LF_DialogueLine candidate : bar.m_aLines)
			{
				if (candidate && candidate.m_sTextKey == row.m_sLineKey)
					line = candidate;
			}
		}

		ctx.NotNull(line, id + ": its line is recorded in the bar's conversation");
		if (line)
		{
			ctx.True(!line.m_sEvent.IsEmpty(), id + ": has a sound event");
			ctx.True(line.m_fSeconds > 0, id + ": has a length");
			ctx.True(!line.m_sMouth.IsEmpty(), id + ": has a mouth envelope");
		}

		LF_DialogueConfig voiceConfig;
		ctx.True(LF_RumorVoice.FindLine(row, voiceConfig) != null, id + ": the game finds its recorded line");
		Resource project;
		if (bar && !bar.m_sSoundProject.IsEmpty())
			project = Resource.Load(bar.m_sSoundProject);
		ctx.True(project && project.IsValid(), id + ": the bar's audio project loads");

		string text = WidgetManager.Translate(row.m_sLineKey);
		ctx.True(!text.IsEmpty() && text != row.m_sLineKey, id + ": its caption translates");
		string plain = text;
		plain.ToLower();
		ctx.True(plain.Contains(hook), id + ": the caption carries the hook (" + hook + ")");
		array<string> french = {"bonjour", "merci", "monsieur", "madame", "gendarmerie", "mairie", "au revoir"};
		foreach (string word : french)
			ctx.False(plain.Contains(word), id + ": no French word (" + word + ")");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.NotNull(LF_MissionHeader.GetCurrent(), "the pack leg runs under an LF mission header");

		// The act: read the rows the way the game does, through the mission header's overlay list.
		// Red proof: no read, so there are no rows.
		LF_RumorsConfig.ResetStatics();
		LF_RumorVoice.ResetStatics();
		LF_RumorsConfig config;
		if (!RedProof())
			config = LF_RumorsConfig.Get();

		ctx.NotNull(config, "the header loads the pack's rumor rows");
		if (!config || !config.m_aRumors)
			return;

		LF_DialogueConfig bar = LF_DialogueConfig.Layered(BAR_CONVERSATION);
		ctx.NotNull(bar, "the bar's recorded conversation loads");

		CheckHook(ctx, config, bar, "bar_laundry", "saint-philippe.jail", "laundry");
		CheckHook(ctx, config, bar, "bar_pole", "meaux.turf", "meaux");
		CheckHook(ctx, config, bar, "bar_rota", "north", "rota");
		CheckHook(ctx, config, bar, "bar_supply", "saint-philippe.labour", "supply board");

		// The bar offers each hook to a neutral player: plain rows are not behind the crime rule.
		LF_RumorsConfig.ResetStatics();
		LF_RumorsConfig.UseForTest(config);
		LF_RumorState state = new LF_RumorState();
		array<ref LF_RumorDef> offers = LF_RumorPool.Offers("ev-rumor050-char", "bar", LF_ResidentMemory.TIER_NEUTRAL, state);
		bool laundry, pole, rota, supply;
		foreach (LF_RumorDef offered : offers)
		{
			if (!offered)
				continue;

			if (offered.m_sId == "bar_laundry")
				laundry = true;
			else if (offered.m_sId == "bar_pole")
				pole = true;
			else if (offered.m_sId == "bar_rota")
				rota = true;
			else if (offered.m_sId == "bar_supply")
				supply = true;
		}

		ctx.True(laundry && pole && rota && supply, "the bar offers all four hooks to a neutral player");
		LF_RumorsConfig.ResetStatics();
	}
}
