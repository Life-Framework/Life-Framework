// red-proof: observed 2026-11-16 (#1776): before the overlay rows and strings, `tools\cli test --no-build --only LF_Test_EveronHandbookPages` failed `- the handbook lists the seven flagship pages (expected 7, got 2)` (passed=0 failed=1); with them it passes (passed=1 failed=0, pack leg worlds=LF_Everon1989_Test). Extended for #4710 (four 0.3.0 pages): the run before the four pages existed failed `the handbook lists the eleven pages`. Extended for #5246 (hideout, behind bars, hauling, flying): the run before the four pages existed failed `the handbook lists the fifteen pages (expected 15, got 11)` (2026-11-30, passed=1 failed=1), and with them it passes.
//! #1776, #4710 and #5246 in game: under the Everon 1989 header (the pack leg of `tools\cli test`), the handbook lists
//! the fifteen flagship pages in reading order (0.4.0 adds `hideout`, `behind-bars`, `hauling`, `flying`, each naming the shipped numbers), and every title and body key is in a string table, so
//! no `#LF-` key shows raw on the page. The core file ships two neutral pages; the pack overlay adds
//! the other nine and patches the rules page into the law and the permit. The four 0.3.0 pages
//! (`trades`, `law-and-order`, `underworld`, `crews`) each have a title and two to five paragraphs, and
//! every text passes the US English check (no British spelling, no French sign word).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronHandbookPages : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/handbook-pages";
	}

	//------------------------------------------------------------------------------------------------
	//! Words a US reader should not meet: British spellings with a US form and French sign words. The full
	//! list is validate-us-english; this is the part a handbook paragraph is likely to hold.
	protected static void NonUsWords(array<string> words)
	{
		words.InsertAll({
			"licence", "licences", "organisation", "organisations", "harbour", "colour", "colours", "favourite",
			"neighbour", "neighbours", "armoury", "armour", "offence", "offences", "tyre", "tyres", "kerb", "metre",
			"metres", "kilometre", "kilometres", "litre", "litres", "centre", "cheque", "petrol", "grey", "labour",
			"programme", "judgement", "defence", "behaviour", "mum", "whilst",
			"bonjour", "merci", "mairie", "gendarmerie", "boulangerie", "pharmacie", "ouvert", "ferme"
		});
	}

	//------------------------------------------------------------------------------------------------
	//! The lower-cased text with its punctuation as spaces, padded, so a whole word is " word ".
	protected static string Plain(string text)
	{
		string plain = text;
		plain.ToLower();
		array<string> marks = { ".", ",", "!", "?", ";", ":", "\"", "(", ")", "-", "$" };
		foreach (string mark : marks)
			plain.Replace(mark, " ");

		return " " + plain + " ";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");

		// Layer the overlay again so an earlier test's cached config cannot hide it.
		LF_Handbook.Reload();

		array<LF_HandbookPage> pages = {};
		int skipped = LF_Handbook.GetPages(pages);
		ctx.Equal(0, skipped, "no handbook page is skipped under the pack");

		array<string> expected = {"how-to-read", "parcel", "jobs", "trades", "hauling", "flying", "police", "law-and-order", "medic", "crime", "underworld", "behind-bars", "crews", "hideout", "find-the-rules"};
		ctx.Equal(expected.Count(), pages.Count(), "the handbook lists the fifteen pages");
		if (pages.Count() != expected.Count())
			return;

		array<string> nonUs = {};
		NonUsWords(nonUs);

		foreach (int i, string id : expected)
		{
			LF_HandbookPage page = pages[i];
			ctx.EqualStr(id, page.m_sId, string.Format("page %1 is '%2'", i + 1, id));
			CheckKey(ctx, page.m_sId, page.m_sTitleKey, nonUs);
			ctx.True(page.m_aBodyKeys.Count() >= 2 && page.m_aBodyKeys.Count() <= 5, string.Format("page '%1' has two to five paragraphs", id));
			foreach (string body : page.m_aBodyKeys)
			{
				CheckKey(ctx, page.m_sId, body, nonUs);
			}
		}

		// The rules page keeps its core id but carries the pack's words.
		LF_HandbookPage rules = LF_Handbook.Find("find-the-rules");
		ctx.NotNull(rules, "the rules page is readable");
		if (rules)
			ctx.True(rules.m_sTitleKey != "#LF-Handbook_RulesTitle", "the pack patched the rules page title");

		// Each 0.3.0 page is findable by its id, so the contents list and a deep link reach it.
		array<string> fresh = {"trades", "law-and-order", "underworld", "crews", "hideout", "behind-bars", "hauling", "flying"};
		foreach (string freshId : fresh)
			ctx.NotNull(LF_Handbook.Find(freshId), string.Format("the %1 page is readable by its id", freshId));

		// The 0.4.0 pages (#5246) quote the shipped numbers; a retune that moves one must move the page.
		CheckFacts(ctx, "hideout", {"$300", "two"});
		CheckFacts(ctx, "behind-bars", {"five minutes", "90 minutes", "24 hours"});
		CheckFacts(ctx, "hauling", {"car", "pickup", "van", "truck"});
		CheckFacts(ctx, "flying", {"$750", "$14,000", "pad"});

		LF_Handbook.Reload();
	}

	//------------------------------------------------------------------------------------------------
	//! Every fact appears somewhere in the page's translated paragraphs (title included).
	protected void CheckFacts(LF_TestContext ctx, string pageId, array<string> facts)
	{
		LF_HandbookPage page = LF_Handbook.Find(pageId);
		if (!page)
			return;

		string all = WidgetManager.Translate(page.m_sTitleKey);
		foreach (string body : page.m_aBodyKeys)
			all = all + " " + WidgetManager.Translate(body);

		foreach (string fact : facts)
			ctx.True(all.Contains(fact), string.Format("page '%1' names '%2'", pageId, fact));
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckKey(LF_TestContext ctx, string pageId, string key, array<string> nonUs)
	{
		ctx.True(key.StartsWith("#"), string.Format("page '%1': '%2' is a localization key", pageId, key));
		string text = WidgetManager.Translate(key);
		ctx.True(text != key && !text.IsEmpty(), string.Format("page '%1': key '%2' resolves to text", pageId, key));
		ctx.True(!text.Contains("#LF-"), string.Format("page '%1': key '%2' shows no raw key", pageId, key));

		string plain = Plain(text);
		foreach (string word : nonUs)
			ctx.False(plain.Contains(" " + word + " "), string.Format("page '%1': key '%2' is US English (no '%3')", pageId, key, word));
	}
}
