// red-proof: RED-OK police/prison-number (RedProof() makes ForKey return one fixed number, as the old print did, so `two bookings give two numbers` fails). Recorded with `tools\cli test --no-build --red LF_Test_PrisonNumber`. Hook off: green. #5662 variants: the same hook also books every sweep prisoner into variant 3, so `100 prisoners fill the variants` fails.
//! #5662 (DT-9): each prisoner's coverall carries their own booking number instead of one fixed "NO. 4471".
//! The number is derived from the character key, so it is the same at every booking, restart and client.
//! The pack leg stamps real coveralls and reads the replicated component.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PrisonNumber : LF_Test
{
	override string GetName()
	{
		return "police/prison-number";
	}

	override void Run(LF_TestContext ctx)
	{
		string first = "prison-number-character-a";
		string second = "prison-number-character-b";
		int a = LF_PrisonNumber.ForKey(first);
		int b = LF_PrisonNumber.ForKey(second);
		if (RedProof())
		{
			a = 4471;
			b = 4471;
		}

		ctx.True(a >= LF_PrisonNumber.MIN_NUMBER && a < LF_PrisonNumber.MIN_NUMBER + LF_PrisonNumber.SPAN, "a booking number is four digits");
		ctx.True(b >= LF_PrisonNumber.MIN_NUMBER && b < LF_PrisonNumber.MIN_NUMBER + LF_PrisonNumber.SPAN, "the second number is four digits too");
		ctx.True(a != b, "two bookings give two numbers");
		ctx.True(LF_PrisonNumber.ForKey(first) == LF_PrisonNumber.ForKey(first), "the same prisoner keeps the same number at every booking");
		ctx.Equal(0, LF_PrisonNumber.ForKey(""), "no character, no number");
		ctx.EqualStr("", LF_PrisonNumber.Label(0), "no number prints nothing");
		ctx.EqualStr("NO. 4471", LF_PrisonNumber.Label(4471), "the label reads like the old stencil");

		// Many keys, few collisions: the number spreads over the range.
		map<int, bool> seen = new map<int, bool>();
		for (int i = 0; i < 50; i++)
		{
			seen.Set(LF_PrisonNumber.ForKey("prison-number-sweep-" + i.ToString()), true);
		}

		ctx.True(seen.Count() >= 45, string.Format("50 prisoners spread over the range (%1 distinct numbers)", seen.Count()));

		// The numbered coverall variants (#5662): a character id picks one of the pack's variants.
		int variants = 12;
		int pickA = LF_PrisonNumber.PickIndex(first, variants);
		ctx.True(pickA >= 0 && pickA < variants, "a character id picks one of the variants");
		ctx.Equal(pickA, LF_PrisonNumber.PickIndex(first, variants), "the same prisoner is booked into the same variant every time");
		ctx.Equal(-1, LF_PrisonNumber.PickIndex("", variants), "no character, no variant");
		ctx.Equal(-1, LF_PrisonNumber.PickIndex(first, 0), "no variants, no pick (the plain coverall is worn)");
		map<int, bool> picked = new map<int, bool>();
		for (int p = 0; p < 100; p++)
		{
			int index = LF_PrisonNumber.PickIndex("prison-number-sweep-" + p.ToString(), variants);
			if (RedProof())
				index = 3;

			picked.Set(index, true);
		}

		ctx.True(picked.Count() >= 10, string.Format("100 prisoners fill the variants (%1 of %2 used)", picked.Count(), variants));
	}
}
