// red-proof (page packing, #6306): observed 2026-12-03, the unpacked pager showed "Page 1 of 26" in ui-sweep for 17
// headings, so the "short sections share a page" assertion (<= headings + 4 = 21) is false on it; the packed pager
// reads 20 pages (test log "20 pages for 17 headings") and passes.
// red-proof: observed 2026-11-14, tools\cli test --no-build --only LF_Test_Credits with the key-count assertion
// changed to expect 1 missing key instead of 0: "SUMMARY tier=only passed=0 failed=1 total=1"; restored, passed=1.

//------------------------------------------------------------------------------------------------
//! The credits screen (#481) opens as a kit sheet and lists every generated row of docs/credits.md;
//! every row's keys are in the string table.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_Credits : LF_Test
{
	override string GetName()
	{
		return "credits/screen";
	}

	override void Run(LF_TestContext ctx)
	{
		array<string> rows = LF_CreditsData.GetRows();
		ctx.True(rows.Count() > 10, "the credits source gave rows: " + rows.Count().ToString());

		int keys = 0;
		int missing = 0;
		foreach (string row : rows)
		{
			array<string> cells = {};
			row.Split("|", cells, false);
			ctx.True(cells.Count() >= 2, "row has a label key: " + row);
			if (cells.Count() < 2)
				continue;

			keys++;
			if (!LF_CreditsSheet.CheckKey(cells[1]))
				missing++;

			if (cells.Count() > 2 && !cells[2].IsEmpty())
			{
				keys++;
				if (!LF_CreditsSheet.CheckKey(cells[2]))
					missing++;
			}
		}

		ctx.Equal(0, missing, string.Format("every one of %1 credits keys is in the string table", keys));
		ctx.False(LF_CreditsSheet.CheckKey("#Credits-NoSuchKey"), "a missing key is reported");

		LF_UIScreen screen = LF_CreditsSheet.Open();
		ctx.NotNull(screen, "the credits screen opens");
		if (!screen)
			return;

		ctx.True(screen.IsOpen(), "the credits screen is open");
		ctx.True(LF_UIScreen.IsActionPromptSuppressed(), "an open sheet holds the world interaction prompt off (#1738)");
		ctx.Equal(rows.Count(), LF_CreditsSheet.RowCount(), "the sheet read every credits row");
		ctx.True(LF_CreditsSheet.Pages() > 3, "the credits are paged by section: " + LF_CreditsSheet.Pages().ToString());
		// #6306: short sections share a page; before, every heading opened its own page (26 pages, several of two lines).
		int headings = 0;
		foreach (string headRow : rows)
		{
			if (headRow.StartsWith("H|"))
				headings++;
		}

		ctx.True(LF_CreditsSheet.Pages() <= headings + 4, string.Format("short sections share a page: %1 pages for %2 headings (it was 26 for 17)", LF_CreditsSheet.Pages(), headings));
		LF_CreditsSheet.Hide();
		ctx.False(screen.IsOpen(), "Close removes the credits screen");
		ctx.False(LF_UIScreen.IsActionPromptSuppressed(), "closing the last sheet lets the prompt back (#1738)");
	}
}
