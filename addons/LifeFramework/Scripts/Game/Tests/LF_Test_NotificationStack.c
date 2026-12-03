// red-proof: 2026-12-03, cli test --no-build --red LF_Test_NotificationStack: RED PROOF OK (RedProof() skips the stacking and sizing rules, so every figure reads 0 and every check fails). The unfixed rule (a count of the slips still up times a fixed step) put a slip sent after the first of two had left exactly on the second: session picture toasts_gap, 2026-12-03.

//------------------------------------------------------------------------------------------------
//! notifications/stack (#6300): a toast slip is as tall as its words, and a slip is placed in the first free place
//! below the slips still up, so one sent after an earlier slip left never lands on a later one. Pure script.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_NotificationStack : LF_Test
{
	override string GetName()
	{
		return "notifications/stack";
	}

	override void Run(LF_TestContext ctx)
	{
		float oneLine;
		float twoLines;
		float titled;
		float huge;
		if (!RedProof())
		{
			oneLine = LF_NotificationToastUI.HeightFor("", "Withdrew $20. Bank $8,430");
			twoLines = LF_NotificationToastUI.HeightFor("", "The pad in front of the garage is blocked. Move the car that is standing there.");
			titled = LF_NotificationToastUI.HeightFor("Town hall", "The pad in front of the garage is blocked. Move the car that is standing there.");
			huge = LF_NotificationToastUI.HeightFor("Town hall", "A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text. A very long line of text.");
		}

		ctx.True(oneLine >= LF_NotificationToastUI.SLIP_MIN_HEIGHT, "a one-line slip is at least the minimum height");
		ctx.True(twoLines > oneLine, "a two-line message makes a taller slip than a one-line one");
		ctx.True(titled > twoLines, "a title row makes the slip taller");
		ctx.EqualFloat(LF_NotificationToastUI.SLIP_MAX_HEIGHT, huge, 0.01, "a very long message is held at the maximum height");

		array<float> tops = {};
		array<float> heights = {};
		float first;
		if (!RedProof())
			first = LF_NotificationToastUI.FreeTop(tops, heights, 80);

		ctx.EqualFloat(LF_NotificationToastUI.STACK_TOP, first, 0.01, "with nothing up the first slip takes the top place");

		// Two slips are up, the first then the second; the first leaves and a third arrives.
		float gap = LF_NotificationToastUI.STACK_GAP;
		float secondTop = LF_NotificationToastUI.STACK_TOP + 80 + gap;
		tops.Insert(secondTop);
		heights.Insert(80);
		float third;
		if (!RedProof())
			third = LF_NotificationToastUI.FreeTop(tops, heights, 80);

		ctx.EqualFloat(LF_NotificationToastUI.STACK_TOP, third, 0.01, "a slip sent after the first left takes the free top place, not the second's");

		// A slip too tall for the free top place goes below the slip still up.
		float tall;
		if (!RedProof())
			tall = LF_NotificationToastUI.FreeTop(tops, heights, 200);

		ctx.EqualFloat(secondTop + 80 + gap, tall, 0.01, "a slip that does not fit above goes below the one still up");

		// Three slips up with a hole between the first and the third: a short slip fills the hole.
		array<float> tops3 = {};
		array<float> heights3 = {};
		tops3.Insert(LF_NotificationToastUI.STACK_TOP);
		heights3.Insert(60);
		tops3.Insert(LF_NotificationToastUI.STACK_TOP + 300);
		heights3.Insert(60);
		float filled;
		if (!RedProof())
			filled = LF_NotificationToastUI.FreeTop(tops3, heights3, 60);

		ctx.EqualFloat(LF_NotificationToastUI.STACK_TOP + 60 + gap, filled, 0.01, "a short slip fills the hole between two slips");
	}
}
