// red-proof: 2026-12-02, cli test --no-build --red LF_Test_MapResultLabels: RED-OK (RedProof() skips the numbering, so the three clinic rows keep one name and the first check fails). Green without it.

//------------------------------------------------------------------------------------------------
//! map/result-labels (#6296): search rows that share a name are numbered in list order, so three clinics
//! do not read as three identical "Clinic, Saint-Philippe" rows; a name seen once is left as it is, and the
//! map key sheet keeps its Close button by scrolling the category rows in the body. Pure script.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_MapResultLabels : LF_Test
{
	override string GetName()
	{
		return "map/result-labels";
	}

	override void Run(LF_TestContext ctx)
	{
		array<string> names = {"Clinic, Saint-Philippe", "Bank, Saint-Philippe", "Clinic, Saint-Philippe", "Clinic, Saint-Philippe"};
		array<string> labels = {};
		if (!RedProof())
			LF_MapLegend.ResultLabels(names, labels);
		else
			labels = names;

		ctx.Equal(4, labels.Count(), "one label per result");
		if (labels.Count() != 4)
			return;

		ctx.EqualStr("Clinic, Saint-Philippe (1)", labels[0], "the first of three clinics is numbered 1");
		ctx.EqualStr("Bank, Saint-Philippe", labels[1], "a name seen once is unchanged");
		ctx.EqualStr("Clinic, Saint-Philippe (2)", labels[2], "the second clinic is numbered 2");
		ctx.EqualStr("Clinic, Saint-Philippe (3)", labels[3], "the third clinic is numbered 3");

		array<string> one = {"Bank, Saint-Philippe"};
		array<string> oneLabels = {};
		LF_MapLegend.ResultLabels(one, oneLabels);
		ctx.EqualStr("Bank, Saint-Philippe", oneLabels[0], "a single result has no number");

		// The key sheet: the heading and every category row scroll in the body; the Close button does not.
		array<string> categories = {"civic", "shop", "work"};
		array<string> hidden = {"work"};
		array<ref LF_UIPart> parts = LF_MapLegend.BuildParts(categories, hidden);
		int body;
		foreach (LF_UIPart part : parts)
		{
			if (part.IsInBody())
				body++;
		}

		ctx.Equal(4, body, "the heading and three category rows are in the scrolling body");
		ctx.False(parts[parts.Count() - 1].IsInBody(), "the Close button is pinned, not in the body");
	}
}
