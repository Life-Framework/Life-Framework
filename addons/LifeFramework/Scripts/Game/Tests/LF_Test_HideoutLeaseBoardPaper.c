// red-proof: observed 2026-11-29 `tools/cli test --no-build --red LF_Test_HideoutLeaseBoardRent,LF_Test_HideoutLeaseBoardPaper`: RED PROOF OK; with the first Give up press skipped it fails "a second press inside the window gives up" and "the ask is used up: the next press asks again". Green with `--only`.
//! The lease board's paper and the Give up confirm (#5408). "Give up the lease" asks first: the first
//! press ends nothing, a second press of the same character for the same hideout within the confirm
//! window does, and a late second press only asks again. The lease paper prints the holder, the hours
//! paid, the rent owed and the terms, and a free lease says so; it always has a close button.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HideoutLeaseBoardPaper : LF_Test
{
	protected static const string CHARACTER = "lease-paper-test-character";
	protected static const string OTHER = "lease-paper-test-other";
	protected static const string SITE = "lease-paper-test-site";
	protected static const int T0 = 1800000000;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/lease-board-paper";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_HideoutLeaseBoard.ResetStatics();
		Confirm(ctx);
		LF_HideoutLeaseBoard.ResetStatics();
		Paper(ctx);
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm(LF_TestContext ctx)
	{
		ctx.False(LF_HideoutLeaseBoard.MayGiveUp(CHARACTER, SITE), "a character with no gang holding the lease is never asked");
		int window = LF_HideoutLeaseBoard.CONFIRM_SECONDS;
		// RedProof(): the first press is skipped, so the second one is only an ask and fails below.
		if (!RedProof())
			ctx.False(LF_HideoutLeaseBoard.ConfirmGiveUp(CHARACTER, SITE, T0), "the first press only asks");

		ctx.False(LF_HideoutLeaseBoard.ConfirmGiveUp(OTHER, SITE, T0 + 1), "another character's press is their own ask");
		ctx.True(LF_HideoutLeaseBoard.ConfirmGiveUp(CHARACTER, SITE, T0 + window), "a second press inside the window gives up");
		ctx.False(LF_HideoutLeaseBoard.ConfirmGiveUp(CHARACTER, SITE, T0 + window + 1), "the ask is used up: the next press asks again");
		ctx.False(LF_HideoutLeaseBoard.ConfirmGiveUp(CHARACTER, SITE, T0 + 3 * window), "a press after the window asks again");
		ctx.True(LF_HideoutLeaseBoard.ConfirmGiveUp(CHARACTER, SITE, T0 + 3 * window + 2), "and its own second press confirms");
	}

	//------------------------------------------------------------------------------------------------
	protected void Paper(LF_TestContext ctx)
	{
		LF_HideoutLeaseTerms held = new LF_HideoutLeaseTerms();
		held.m_sHideoutId = SITE;
		held.m_sHolderName = "Paper Test Crew";
		held.m_iRentPerDay = 300;
		held.m_iHoursPaid = 5;
		held.m_iOwedDays = 1;
		held.m_iOwedLimit = 2;

		array<ref LF_UIPart> parts = LF_HideoutLeasePaper.BuildParts(held);
		ctx.True(Has(parts, "LeaseTitle"), "the paper has its title");
		ctx.True(Text(parts, "LeaseHolder").Contains("Paper Test Crew"), "the paper names the holder");
		ctx.True(Text(parts, "LeasePaid").Contains("5"), "the paper prints the hours paid");
		ctx.True(Text(parts, "LeaseOwed").Contains("300"), "the paper prints the rent owed");
		ctx.True(Has(parts, "LeaseDebt"), "the paper states the debt term");
		ctx.True(Has(parts, "LeaseClose"), "the paper can be put down");

		held.m_iOwedDays = 0;
		parts = LF_HideoutLeasePaper.BuildParts(held);
		ctx.EqualStr("#LF-HideoutLease_PaperNothingOwed", Text(parts, "LeaseOwed"), "nothing owed says so");

		LF_HideoutLeaseTerms free = new LF_HideoutLeaseTerms();
		free.m_sHideoutId = SITE;
		free.m_iRentPerDay = 300;
		free.m_iOwedLimit = 2;
		ctx.False(free.IsHeld(), "terms with no holder are a free lease");
		parts = LF_HideoutLeasePaper.BuildParts(free);
		ctx.EqualStr("#LF-HideoutLease_PaperFree", Text(parts, "LeaseHolder"), "a free lease says nobody holds it");
		ctx.False(Has(parts, "LeasePaid"), "a free lease prints no paid hours");
		ctx.True(Text(parts, "LeaseRent").Contains("300"), "a free lease prints the daily rent");
	}

	//------------------------------------------------------------------------------------------------
	protected bool Has(array<ref LF_UIPart> parts, string name)
	{
		foreach (LF_UIPart part : parts)
		{
			if (part && part.GetName() == name)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected string Text(array<ref LF_UIPart> parts, string name)
	{
		foreach (LF_UIPart part : parts)
		{
			if (part && part.GetName() == name)
				return part.GetText();
		}

		return "";
	}
}
