// red-proof: `tools\cli test --no-build --red LF_Test_ShopRowCase` hands the raw prefab names through and fails the "Gravel Bag" and
// "Apple Juice" assertions (the sheet showed them in title case beside "Wooden plank").
//! 2026-12 UI sweep (#6293): every line of a price list reads in one case. A prefab's own "Gravel Bag" becomes "Gravel bag";
//! model names, acronyms, "Item - Colour" lines and proper nouns keep what the pack wrote.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ShopRowCase : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "shop/row-case";
	}

	//------------------------------------------------------------------------------------------------
	protected string Shown(string name)
	{
		if (RedProof())
			return name;

		return LF_ShopPriceList.SentenceCase(name);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.EqualStr("Gravel bag", Shown("Gravel Bag"), "a title-case prefab name drops the second capital");
		ctx.EqualStr("Apple juice", Shown("Apple Juice"), "Apple Juice reads like Dried sausage");
		ctx.EqualStr("Wooden plank", Shown("Wooden plank"), "a sentence-case name stays");
		ctx.EqualStr("Water", Shown("Water"), "one word stays");
		ctx.EqualStr("Sterile gauze pack", Shown("Sterile Gauze Pack"), "three words all lower after the first");
		ctx.EqualStr("M21 SWS", Shown("M21 SWS"), "a model name stays");
		ctx.EqualStr("ART II Scope", Shown("ART II Scope"), "an acronym name stays whole");
		ctx.EqualStr("M14 Magazine Pouch", Shown("M14 Magazine Pouch"), "a model-led name stays whole");
		ctx.EqualStr("Suit - Black Pants", Shown("Suit - Black Pants"), "an Item - Colour line stays");
		ctx.EqualStr("Cap Everon", Shown("Cap Everon"), "a proper noun keeps its capital");
		ctx.EqualStr("", Shown(""), "an empty name stays empty");
	}
}
