// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_StreetTaxCap`: RED PROOF OK with the first Book skipped (the tally and room assertions fail). Green with `--only`: PASS sites/street-tax-cap. Radio tax line (TU-17, #5694): failed on the unwired Book ("the first tax of the day goes out on the gang radio"), green with NoticeTax wired.
//! Street tax cap (#5680, D17): a carton sale inside a held village pays 10% into the holder's fund, the
//! $1,500 cap per pole holds across the real day, a sale outside every pole (or at an unheld pole) pays
//! nothing, two overlapping poles tax a sale once, and the next real day reopens the cap. Large ints stay
//! exact (Cut and the cap through LF_Utils.MinInt).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_StreetTaxCap : LF_Test
{
	protected static const string POLE = "streettax-test-pole";
	protected static const string NEAR_POLE = "streettax-test-near";
	protected static const string UNHELD = "streettax-test-unheld";
	protected static const int CARTON = 240;
	protected static const int DAY_UNIX = 1800000480;

	override string GetName()
	{
		return "sites/street-tax-cap";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_OrganizationManager.Reset();
		LF_TurfPoles.ClearState();
		LF_StreetTax.ResetStatics();
		LF_GangRadioTurf.ResetStatics();

		LF_Organization org = LF_OrganizationManager.Create("streettax-test-founder", "Street Tax Crew");
		ctx.NotNull(org, "a gang to hold the pole");
		if (!org)
			return;

		array<string> poles = {POLE, NEAR_POLE};
		array<string> holders = {org.GetId(), org.GetId()};
		array<int> holds = {0, 0};
		LF_TurfPoles.RestoreHolders(poles, holders, holds);
		ctx.EqualStr(org.GetId(), LF_TurfPoles.HolderOf(POLE), "the gang holds the village pole");

		int day = LF_StreetTax.RealDay(DAY_UNIX);
		ctx.Equal(day, LF_StreetTax.RealDay(day * LF_StreetTax.SECONDS_PER_DAY + LF_StreetTax.SECONDS_PER_DAY - 1), "the last second is the same real day");
		int fund = org.GetFund();

		// A carton sale in the village pays 10% into the holder's fund.
		int owed = LF_StreetTax.Owed(POLE, CARTON, day);
		ctx.Equal(CARTON / 10, owed, "a carton sale owes 10%");
		// RedProof(): the tax is never booked, so the fund and tally assertions fail (`--red`).
		if (!RedProof())
			ctx.Equal(owed, LF_StreetTax.Book(POLE, owed, day), "the tax is credited");

		ctx.Equal(fund + CARTON / 10, org.GetFund(), "the holder's fund grew by 10% of the sale");
		ctx.Equal(CARTON / 10, LF_StreetTax.PaidOn(POLE, day), "the day's tally holds the tax");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(org.GetId(), LF_GangRadioTurf.KIND_TAX), "the first tax of the day goes out on the gang radio");

		// The cap holds across the day: a big sale fills the room, the next pays nothing.
		int room = LF_StreetTax.DAILY_CAP - CARTON / 10;
		ctx.Equal(room, LF_StreetTax.Owed(POLE, 50000, day), "a big sale owes only the day's room");
		ctx.Equal(room, LF_StreetTax.Book(POLE, 50000, day), "booking clips to the day's room");
		ctx.Equal(LF_StreetTax.DAILY_CAP, LF_StreetTax.PaidOn(POLE, day), "the pole took its $1,500 cap");
		ctx.Equal(0, LF_StreetTax.Owed(POLE, CARTON, day), "a capped pole owes nothing more today");
		ctx.Equal(0, LF_StreetTax.Book(POLE, CARTON / 10, day), "a capped pole credits nothing more today");
		ctx.Equal(fund + LF_StreetTax.DAILY_CAP, org.GetFund(), "the fund grew by exactly the cap");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(org.GetId(), LF_GangRadioTurf.KIND_TAX), "one radio tax line per pole per day");

		// The cap is per pole: the other pole still has its own room.
		ctx.Equal(CARTON / 10, LF_StreetTax.Owed(NEAR_POLE, CARTON, day), "another pole has its own cap");

		// Outside: no pole's radius holds the point; an unheld pole owes nothing.
		array<string> ids = {POLE, NEAR_POLE};
		array<vector> origins = {"0 0 0", "300 0 0"};
		array<float> radii = {200, 200};
		ctx.EqualStr("", LF_StreetTax.NearestPole("1000 0 1000", ids, origins, radii), "a sale outside every village has no pole");
		ctx.EqualStr(POLE, LF_StreetTax.NearestPole("50 0 0", ids, origins, radii), "a sale in the village finds its pole");
		ctx.EqualStr(NEAR_POLE, LF_StreetTax.NearestPole("160 0 0", ids, origins, radii), "overlapping villages tax a sale once, at the nearest pole");
		ctx.Equal(0, LF_StreetTax.Owed("", CARTON, day), "no pole, no tax");
		ctx.Equal(0, LF_StreetTax.Owed(UNHELD, CARTON, day), "an unheld pole owes nothing");
		ctx.Equal(0, LF_StreetTax.Book(UNHELD, CARTON / 10, day), "an unheld pole credits nothing");
		ctx.Equal(0, LF_StreetTax.Quote(null, CARTON, DAY_UNIX), "no seller, no tax quoted");
		ctx.Equal(0, LF_StreetTax.Collect(null, CARTON / 10, true, DAY_UNIX), "no seller, nothing collected");

		// Marked notes: the tally counts the whole tax, the fund gets it less the laundering cut.
		int share = LF_StreetTax.FundShare(CARTON / 10, true);
		ctx.Equal(CARTON / 10, LF_StreetTax.FundShare(CARTON / 10, false), "clean tax reaches the fund whole");
		ctx.True(share >= 0 && share <= CARTON / 10, "marked tax reaches the fund at most whole");
		LF_LaunderConfig rules = LF_LaunderConfig.GetRules();
		if (rules && rules.m_iCutPct > 0)
			ctx.True(share < CARTON / 10, "marked tax pays the laundering cut on its way to the fund");

		int fundBefore = org.GetFund();
		ctx.Equal(CARTON / 10, LF_StreetTax.Book(NEAR_POLE, CARTON / 10, day, true), "a marked tax books whole on the tally");
		ctx.Equal(fundBefore + share, org.GetFund(), "the fund grows by the marked tax less the cut");
		ctx.Equal(CARTON / 10, LF_StreetTax.PaidOn(NEAR_POLE, day), "the tally counts what the seller paid");

		// The next real day reopens the cap.
		ctx.Equal(CARTON / 10, LF_StreetTax.Owed(POLE, CARTON, day + 1), "the next real day reopens the cap");
		ctx.Equal(0, LF_StreetTax.PaidOn(POLE, day + 1), "a new day starts at zero");
		ctx.Equal(CARTON / 10, LF_StreetTax.Book(POLE, CARTON / 10, day + 1), "the new day credits again");
		ctx.Equal(3, LF_GangRadioTurf.SentTo(org.GetId(), LF_GangRadioTurf.KIND_TAX), "each pole's day sends its own radio tax line");

		// Large ints stay exact.
		ctx.Equal(214748364, LF_StreetTax.Cut(int.MAX), "10% of int.MAX does not overflow");
		ctx.Equal(LF_StreetTax.DAILY_CAP, LF_StreetTax.Owed(POLE, int.MAX, day + 2), "a huge sale owes the cap");

		LF_StreetTax.ResetStatics();
		LF_GangRadioTurf.ResetStatics();
		LF_TurfPoles.ClearState();
		LF_OrganizationManager.Reset();
	}
}
