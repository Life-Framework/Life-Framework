// red-proof: observed 2026-12-03 in the full-profile ui-sweep papers run on the unfixed sheet: rota line 'RotaShift2=22:00 to 06:00, 1 guards'
// and 'RotaValid=Good for 5 more day(s).' (tmp/ui-sweep/rich.json); the old single keys cannot pass these assertions. Green on the fix.
//! papers/rota-words (#6304): the rota papers read "1 guard" and "1 more day", never "1 guards" or "day(s)".
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveRotaSheetWords : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "papers/rota-words";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string one = LF_ReserveRotaSheet.ShiftLine(LF_ReserveRotaShift.Make(22, 6, 1));
		string two = LF_ReserveRotaSheet.ShiftLine(LF_ReserveRotaShift.Make(6, 14, 2));
		// A server build may leave a key untranslated; either way the singular must not be the plural row.
		ctx.False(one.Contains("1 guards"), "one guard is not '1 guards': " + one);
		ctx.True(one.Contains("ShiftOne") || one.Contains("1 guard"), "the one-guard row is its own row: " + one);
		ctx.False(two.Contains("ShiftOne") || two.Contains("1 guard"), "two guards use the plural row: " + two);

		string day = LF_ReserveRotaSheet.ValidLine(1);
		string days = LF_ReserveRotaSheet.ValidLine(5);
		ctx.False(day.Contains("day(s)"), "one day is not 'day(s)': " + day);
		ctx.False(days.Contains("day(s)"), "five days is not 'day(s)': " + days);
		ctx.False(day == days, "one day and five days are different lines");
	}
}
