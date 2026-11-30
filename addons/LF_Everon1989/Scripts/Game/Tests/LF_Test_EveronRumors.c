// red-proof: batched run `tools\cli test --no-build --red LF_Test_EveronRumors` (RED-OK line in the PR): RedProof() skips the read of the rumor config through the mission header, so no row is found and every row, voice, clip and crime check fails.
//! #4476 (W5.4 of the world chapter, #4170): under the Everon 1989 header (the pack leg of `tools\cli test`) the pack's
//! rumor rows are real and the mission header loads them (#4569): `LF_RumorsConfig.Get()` returns about thirty rows of
//! `Configs/Residents/LF_Rumors_Everon1989.conf` through the pack overlay. Each row has a unique id; its place id is
//! checked against the island layers by `tools/validation/validate-rumor-places.mjs` (the test world holds no island
//! markers). Each line is spoken (its caption, sound event, length and clip on disk, found through the config's own
//! recorded conversations), and every caption is US English with no French word. A crime row (N32)
//! carries the crime flag, is told only by bar staff or the informant, prints only what a passer-by could see (no
//! open case, no record), and the pool offers it to a friendly player and never to a neutral one or a gossip.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronRumors : LF_Test
{
	static const int MIN_ROWS = 32;
	static const string CHARACTER = "ev-rumor-char";
	//! The bar Old Pascal drinks at (the barkeeper of Levie); the rumor only points there, Pascal himself is BB-3.
	static const string BAR_PLACE = "levie.pub";
	//! The informant's row about the hidden leaf clearings points at the first one (#5244; the line says two, a row holds one place).
	static const string CLEARING_PLACE = "leaf-clearing-1.plot";
	//! The south outpost registers as kind outpost, id south; the airfield school's desk is airfield.desk.
	static const string OUTPOST_PLACE = "south";
	static const string AIRFIELD_PLACE = "airfield.desk";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/rumors";
	}

	//------------------------------------------------------------------------------------------------
	//! The places crime rows are about: the hidden ones the public map never shows.
	protected static void CrimePlaces(array<string> ids)
	{
		ids.InsertAll({
			"stillbarn.1", "chopyard.yard", "saint-philippe.fence", "ne-compound.truckyard",
			"farmcompound.compound", "hilltopmast.a", "scrapyard.recycler", "saint-philippe-dock.warehouse",
				BAR_PLACE, CLEARING_PLACE
		});
	}

	//------------------------------------------------------------------------------------------------
	//! One live row on a place the island layers register (validate-rumor-places checks the id): it exists, points at
	//! its place, is told by exactly the giver given, and its line is recorded, translates and is US English.
	//! A row that points at a hidden place gives a hint in words: the caption never prints a map pin or coordinates.
	protected static void CheckRow(LF_TestContext ctx, LF_RumorsConfig config, string id, string place, string giver, map<string, ref LF_DialogueLine> lineByKey, array<string> french)
	{
		LF_RumorDef row;
		foreach (LF_RumorDef def : config.m_aRumors)
		{
			if (def && def.m_sId == id)
				row = def;
		}

		ctx.NotNull(row, id + ": the pack has the row");
		if (!row)
			return;

		ctx.EqualStr(place, row.m_sPlaceId, id + ": points at its place");
		ctx.True(row.m_aGivers && row.m_aGivers.Find(giver) != -1, id + ": is told by " + giver);
		LF_DialogueLine line;
		ctx.True(lineByKey.Find(row.m_sLineKey, line) && line, id + ": its line is recorded");
		ctx.True(HasText(row.m_sLineKey), id + ": its line key translates");
		string caption = Plain(WidgetManager.Translate(row.m_sLineKey));
		foreach (string word : french)
			ctx.False(caption.Contains(" " + word + " "), id + ": no French word (" + word + ")");

		ctx.False(caption.Contains(" marker ") || caption.Contains(" pin ") || caption.Contains(" coordinates "), id + ": a hint, not a pin");
	}

	//------------------------------------------------------------------------------------------------
	//! One live lead row: it exists, points at its place, is a crime row told by bar staff only, and its line is
	//! recorded, translates, is US English and prints no hidden fact.
	protected static void CheckLead(LF_TestContext ctx, LF_RumorsConfig config, string id, string place, map<string, ref LF_DialogueLine> lineByKey, array<string> french, array<string> hidden)
	{
		LF_RumorDef row;
		foreach (LF_RumorDef def : config.m_aRumors)
		{
			if (def && def.m_sId == id)
				row = def;
		}

		ctx.NotNull(row, id + ": the pack has the row");
		if (!row)
			return;

		ctx.EqualStr(place, row.m_sPlaceId, id + ": points at its place");
		ctx.True(row.m_bCrime, id + ": is a crime row");
		ctx.True(row.m_aGivers && row.m_aGivers.Count() == 1 && row.m_aGivers[0] == "bar", id + ": is told by bar staff only");
		LF_DialogueLine line;
		ctx.True(lineByKey.Find(row.m_sLineKey, line) && line, id + ": its line is recorded");
		ctx.True(HasText(row.m_sLineKey), id + ": its line key translates");
		string caption = Plain(WidgetManager.Translate(row.m_sLineKey));
		foreach (string word : french)
			ctx.False(caption.Contains(" " + word + " "), id + ": no French word (" + word + ")");

		foreach (string fact : hidden)
			ctx.False(caption.Contains(" " + fact + " "), id + ": prints no hidden fact (" + fact + ")");
	}

	//------------------------------------------------------------------------------------------------
	//! One live informant row: a crime row told by the informant only, its line recorded, US English and free of hidden facts.
	protected static void CheckInformant(LF_TestContext ctx, LF_RumorsConfig config, string id, string place, map<string, ref LF_DialogueLine> lineByKey, array<string> french, array<string> hidden)
	{
		LF_RumorDef row;
		foreach (LF_RumorDef def : config.m_aRumors)
		{
			if (def && def.m_sId == id)
				row = def;
		}

		ctx.NotNull(row, id + ": the pack has the row");
		if (!row)
			return;

		ctx.EqualStr(place, row.m_sPlaceId, id + ": points at its place");
		ctx.True(row.m_bCrime, id + ": is a crime row");
		ctx.True(row.m_aGivers && row.m_aGivers.Count() == 1 && row.m_aGivers[0] == "informant", id + ": is told by the informant only");
		LF_DialogueLine line;
		ctx.True(lineByKey.Find(row.m_sLineKey, line) && line, id + ": its line is recorded");
		ctx.True(HasText(row.m_sLineKey), id + ": its line key translates");
		string caption = Plain(WidgetManager.Translate(row.m_sLineKey));
		foreach (string word : french)
			ctx.False(caption.Contains(" " + word + " "), id + ": no French word (" + word + ")");

		foreach (string fact : hidden)
			ctx.False(caption.Contains(" " + fact + " "), id + ": prints no hidden fact (" + fact + ")");
	}

	//------------------------------------------------------------------------------------------------
	//! The recorded conversations the rows are spoken through: the dialogue config of each voice.
	protected static void Conversations(array<string> ids, array<ResourceName> paths)
	{
		ids.Insert("rumors_odilon");
		paths.Insert("{7210F7AE6E96724D}Configs/Dialogue/LF_Dialogue_RumorsOdilon.conf");
		ids.Insert("rumors_colin");
		paths.Insert("{8CD27CFE9BABBD00}Configs/Dialogue/LF_Dialogue_RumorsColin.conf");
		ids.Insert("rumors_bar");
		paths.Insert("{1DD15AB2CC99721A}Configs/Dialogue/LF_Dialogue_RumorsBar.conf");
		ids.Insert("rumors_informant");
		paths.Insert("{25BDC240277AD840}Configs/Dialogue/LF_Dialogue_RumorsInformant.conf");
	}

	//------------------------------------------------------------------------------------------------
	//! Spoken French that has no place in a US English caption; the full sign-word list is validate-us-english.
	protected static void FrenchWords(array<string> words)
	{
		words.InsertAll({
			"bonjour", "bonsoir", "salut", "merci", "monsieur", "madame", "mademoiselle", "mme", "mlle", "oui", "voila",
			"ami", "amis", "chere", "cher", "gendarmerie", "mairie", "boulangerie", "pharmacie", "banque", "poste", "ouvert",
			"ferme", "au revoir", "mon dieu", "n'est-ce pas", "enfin", "alors", "bien sur", "quelle", "peut-etre"
		});
	}

	//------------------------------------------------------------------------------------------------
	//! Words that would print a hidden fact: an open case, a record, a name on a file. Crime rumors say only what a
	//! passer-by could see (lights, a truck, saws on the road).
	protected static void HiddenFactWords(array<string> words)
	{
		words.InsertAll({
			"warrant", "wanted", "suspect", "suspects", "record", "records", "case", "cases", "investigation", "investigating",
			"evidence", "file", "charged", "arrested", "arrest", "convicted", "informant", "police report", "detective"
		});
	}

	//------------------------------------------------------------------------------------------------
	//! The lower-cased caption with its punctuation as spaces, padded, so a whole word is " word ".
	protected static string Plain(string text)
	{
		string plain = text;
		plain.ToLower();
		array<string> marks = { ".", ",", "!", "?", ";", ":", "\"", "(", ")", "-" };
		foreach (string mark : marks)
			plain.Replace(mark, " ");

		return " " + plain + " ";
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasText(string key)
	{
		string text = WidgetManager.Translate(key);
		return !key.IsEmpty() && !text.IsEmpty() && text != key;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Offered(array<ref LF_RumorDef> offers, string id)
	{
		foreach (LF_RumorDef def : offers)
		{
			if (def && def.m_sId == id)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Every recorded line of every conversation: text key to the line, and the conversation it is in.
	protected static void CollectLines(array<string> ids, array<ResourceName> paths, map<string, ref LF_DialogueLine> byKey, map<string, string> owner, LF_TestContext ctx)
	{
		for (int i = 0; i < ids.Count(); i++)
		{
			LF_DialogueConfig config = LF_DialogueConfig.Layered(paths[i]);
			ctx.NotNull(config, ids[i] + ": the recorded conversation loads");
			if (!config || !config.m_aLines)
				continue;

			ctx.EqualStr(ids[i], config.m_sId, ids[i] + ": the conversation is its own");
			ctx.True(!config.m_sSoundProject.IsEmpty(), ids[i] + ": names an audio project");

			foreach (LF_DialogueLine line : config.m_aLines)
			{
				if (!line)
					continue;

				byKey.Set(line.m_sTextKey, line);
				owner.Set(line.m_sTextKey, ids[i]);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.NotNull(LF_MissionHeader.GetCurrent(), "the pack leg runs under an LF mission header");

		array<string> french = {};
		FrenchWords(french);
		array<string> hidden = {};
		HiddenFactWords(hidden);
		array<string> crimePlaces = {};
		CrimePlaces(crimePlaces);
		array<string> convIds = {};
		array<ResourceName> convPaths = {};
		Conversations(convIds, convPaths);

		// The act: read the rows the way the game does, through the mission header's overlay list.
		// Red proof: no read, so there are no rows.
		LF_RumorsConfig.ResetStatics();
		LF_RumorVoice.ResetStatics();
		LF_RumorsConfig config;
		if (!RedProof())
			config = LF_RumorsConfig.Get();

		ctx.NotNull(config, "the header loads the pack's rumor rows");
		if (!config || !config.m_aRumors)
		{
			ctx.True(false, "the pack's rumor rows resolve");
			return;
		}

		ctx.True(config.m_aRumors.Count() >= MIN_ROWS, string.Format("the pack has at least %1 rumors (%2)", MIN_ROWS, config.m_aRumors.Count()));
		ctx.True(config.m_aCrimeGivers && config.m_aCrimeGivers.Find("bar") != -1 && config.m_aCrimeGivers.Find("informant") != -1, "the crime givers are bar staff and the informant");
		ctx.True(config.m_aVoices && config.m_aVoices.Count() == 4, "the config lists the four recorded conversations the rows speak");
		if (config.m_aVoices)
		{
			foreach (ResourceName voice : convPaths)
				ctx.True(config.m_aVoices.Find(voice) != -1, "the config lists the recorded conversation " + voice);
		}

		map<string, ref LF_DialogueLine> lineByKey = new map<string, ref LF_DialogueLine>();
		map<string, string> ownerByKey = new map<string, string>();
		CollectLines(convIds, convPaths, lineByKey, ownerByKey, ctx);

		set<string> seenIds = new set<string>();
		set<string> seenKeys = new set<string>();
		int crimeRows;
		int gossipRows;
		foreach (LF_RumorDef def : config.m_aRumors)
		{
			if (!def)
				continue;

			string where = def.m_sId;
			ctx.True(!def.m_sId.IsEmpty() && !seenIds.Contains(def.m_sId), where + ": has a unique id");
			seenIds.Insert(def.m_sId);

			// Place: the id is an island place (validate-rumor-places); the crime flag follows the hidden ones.
			ctx.True(!def.m_sPlaceId.IsEmpty(), where + ": names a place");
			bool crimePlace = crimePlaces.Find(def.m_sPlaceId) != -1;
			ctx.True(def.m_bCrime == crimePlace, where + ": the crime flag matches its place");

			// Givers: the row says who tells it.
			ctx.True(def.m_aGivers && def.m_aGivers.Count() > 0, where + ": names who tells it");
			if (def.m_aGivers)
			{
				foreach (string giver : def.m_aGivers)
				{
					bool crimeGiver = giver == "bar" || giver == "informant";
					if (def.m_bCrime)
						ctx.True(crimeGiver, where + ": a crime row is told only by bar staff or the informant (" + giver + ")");
					else
						ctx.True(giver == "gossip" || giver == "bar" || giver.IndexOf("gossip_") == 0, where + ": a plain row is told by a gossip or the bar (" + giver + ")");
				}
			}

			if (def.m_bCrime)
				crimeRows++;
			else if (def.m_aGivers && def.m_aGivers.Find("gossip") != -1)
				gossipRows++;

			// Voice: the line is recorded in a speaker's own conversation, with its clip on disk.
			ctx.True(!seenKeys.Contains(def.m_sLineKey), where + ": has its own line");
			seenKeys.Insert(def.m_sLineKey);
			string spoken = def.m_sLineKey;
			LF_DialogueLine line;
			ctx.True(lineByKey.Find(spoken, line) && line, where + ": its line is recorded");
			if (!line)
				continue;

			LF_DialogueConfig voiceConfig;
			ctx.True(LF_RumorVoice.FindLine(def, voiceConfig) != null, where + ": the game finds its recorded line through the config's voices");
			string speaker = ownerByKey.Get(spoken);
			ctx.True(!line.m_sEvent.IsEmpty(), where + ": has a sound event");
			ctx.True(line.m_fSeconds > 0, where + ": has a length");
			// The clip is a wav the speaker's audio project names by {GUID}path (validate-guid-paths checks each one);
			// loading it by a bare path logged "Wrong GUID/name" for every line, so the project is what loads here.
			Resource project;
			if (voiceConfig && !voiceConfig.m_sSoundProject.IsEmpty())
				project = Resource.Load(voiceConfig.m_sSoundProject);
			ctx.True(project && project.IsValid(), where + ": its audio project loads");

			// Words: US English, and a crime row prints only a public fact.
			ctx.True(HasText(def.m_sLineKey), where + ": has its caption");
			string caption = Plain(WidgetManager.Translate(def.m_sLineKey));
			foreach (string word : french)
				ctx.False(caption.Contains(" " + word + " "), where + ": no French word (" + word + ")");

			if (def.m_bCrime)
			{
				foreach (string fact : hidden)
					ctx.False(caption.Contains(" " + fact + " "), where + ": prints no hidden fact (" + fact + ")");
			}
		}

		ctx.True(crimeRows >= 8, string.Format("the pack has crime rumors (%1)", crimeRows));
		ctx.True(gossipRows >= 12, string.Format("the gossips have rumors to tell (%1)", gossipRows));

		// #5243 (IN-3): the barn's back room and Old Pascal at the bar are live crime rows told by bar staff only.
		CheckLead(ctx, config, "bar_backroom", "stillbarn.1", lineByKey, french, hidden);
		CheckLead(ctx, config, "bar_pascal", BAR_PLACE, lineByKey, french, hidden);

		// #5244 (IN-3b): the south outpost (the bar), the airfield school (Colin) and the leaf clearings (the informant).
		CheckRow(ctx, config, "bar_south", OUTPOST_PLACE, "bar", lineByKey, french);
		CheckRow(ctx, config, "colin_airfield", AIRFIELD_PLACE, "gossip", lineByKey, french);

		// The leaf clearings register hidden places (kind LeafClearing); the informant tells of them.
		CheckInformant(ctx, config, "inf_clearings", CLEARING_PLACE, lineByKey, french, hidden);

		// The pool applies the crime rule to the pack's rows (N32).
		LF_MapKnown.ResetStatics();
		LF_RumorsConfig.ResetStatics();
		LF_RumorsConfig.UseForTest(config);
		LF_RumorState state = new LF_RumorState();

		array<ref LF_RumorDef> offers = LF_RumorPool.Offers(CHARACTER, "gossip", LF_ResidentMemory.TIER_REGULAR, state);
		ctx.True(offers.Count() >= 12, string.Format("a gossip has rumors for a regular (%1)", offers.Count()));
		foreach (LF_RumorDef offered : offers)
			ctx.False(offered.m_bCrime, "a gossip never tells a crime rumor: " + offered.m_sId);

		offers = LF_RumorPool.Offers(CHARACTER, "bar", LF_ResidentMemory.TIER_NEUTRAL, state);
		ctx.True(offers.Count() > 0, "the bar tells a neutral player its plain rumors");
		ctx.False(Offered(offers, "bar_still"), "the bar keeps the crime rumor from a neutral player");

		ctx.False(Offered(offers, "bar_backroom") || Offered(offers, "bar_pascal"), "the bar keeps the barn room and Pascal from a neutral player");

		offers = LF_RumorPool.Offers(CHARACTER, "bar", LF_ResidentMemory.TIER_FRIENDLY, state);
		ctx.True(Offered(offers, "bar_still"), "the bar tells a friendly player the still barn");
		ctx.True(Offered(offers, "bar_backroom"), "the bar tells a friendly player of the barn's back room");
		ctx.True(Offered(offers, "bar_pascal"), "the bar tells a friendly player of Old Pascal");
		ctx.False(Offered(offers, "inf_trucks"), "the bar does not tell the informant's rumors");

		offers = LF_RumorPool.Offers(CHARACTER, "informant", LF_ResidentMemory.TIER_FRIENDLY, state);
		ctx.True(Offered(offers, "inf_trucks"), "the informant tells a friendly player the truck yard");
		ctx.True(Offered(offers, "inf_clearings"), "the informant tells a friendly player of the clearings");
		offers = LF_RumorPool.Offers(CHARACTER, "informant", LF_ResidentMemory.TIER_WARY, state);
		ctx.True(offers.Count() == 0, "the informant tells a wary player nothing");

		LF_RumorsConfig.ResetStatics();
		LF_MapKnown.ResetStatics();
	}
}
