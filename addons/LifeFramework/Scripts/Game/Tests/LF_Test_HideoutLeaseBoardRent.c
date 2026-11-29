// red-proof: observed 2026-11-29 `tools/cli test --no-build --red LF_Test_HideoutLeaseBoardRent,LF_Test_HideoutLeaseBoardRentSave`: RED PROOF OK; with the sweeps skipped hideouts/lease-board-rent fails "the sweep 24 h later takes the second day" through "a lease given up pays no more rent". Before #5293 the lease took nothing ("the lease takes the first day: $700 left" fails). Green with `--only`. #5408: the debt rows re-proven the same way (`--red LF_Test_HideoutLeaseBoardRent,LF_Test_HideoutLeaseBoardPaper`, RED PROOF OK, "the members hear the lease ended" among the failures); under #5293's rule a fund of one day cleared the count, so "today's day stays owed" and "skipping every other day ... ends the lease" would fail on that code (derived from the old rule; that combination was never booted).
//! Hideout rent (#5293, HO-2), the sweep driven with a fake clock: a lease with $1,000 in the fund leaves
//! $700; a sweep 24 h later leaves $400; with $100 in the fund a sweep counts one unpaid day and takes
//! nothing; the next sweep releases the hideout with reason "rent" (LF_OnHideoutReleased). A member without
//! the buy right is refused and the fund is unchanged; a fund short of the first day is refused. An unpaid
//! day is a debt the next sweep takes with the day (#5408), so emptying the fund before every other sweep
//! runs the debt up and ends the lease; the members hear each charge (LF_HideoutRentNotices).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HideoutLeaseBoardRent : LF_Test
{
	protected static const string FOUNDER = "rent-test-founder";
	protected static const string MEMBER = "rent-test-member";
	protected static const string SITE = "rent-test-site";
	protected static const int T0 = 1800000000;
	protected static const int DAY = 86400;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/lease-board-rent";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_OrganizationManager.Reset();
		LF_OrgInvites.Reset();
		LF_Hideout.Reset();
		LF_HideoutRent.ResetStatics();
		LF_HideoutRentNotices.ResetStatics();

		LF_Test_HideoutLeaseBoardRentWatch watch = new LF_Test_HideoutLeaseBoardRentWatch();
		LF_EventBus.Subscribe(LF_OnHideoutReleased, watch);

		Body(ctx, watch);

		LF_EventBus.Unsubscribe(LF_OnHideoutReleased, watch);
		LF_HideoutRent.ResetStatics();
		LF_OrgInvites.Reset();
		LF_Hideout.Reset();
		LF_OrganizationManager.Reset();
	}

	//------------------------------------------------------------------------------------------------
	protected void Body(LF_TestContext ctx, LF_Test_HideoutLeaseBoardRentWatch watch)
	{
		ctx.Equal(300, LF_OrgConfig.HideoutRentPerDay(), "rent is $300 a day by default (D4)");
		ctx.Equal(2, LF_OrgConfig.HideoutRentUnpaidDays(), "two unpaid days release the hideout by default");

		LF_Organization org = LF_OrganizationManager.Create(FOUNDER, "Rent Test Crew");
		ctx.NotNull(org, "the founder registers an organization");
		if (!org)
			return;

		ctx.Equal(LF_EOrgOfferResult.OFFERED, LF_OrgInvites.Offer(FOUNDER, 1, MEMBER, 1000), "the founder offers a place");
		ctx.Equal(LF_EOrgOfferResult.JOINED, LF_OrgInvites.Accept(MEMBER, FOUNDER, 1000), "the member joins");

		// A fund short of the first day: refused, nothing taken.
		org.Credit(100);
		ctx.False(LF_OrgHideoutLease.Lease(FOUNDER, SITE, T0), "a fund short of the first day's rent cannot lease");
		ctx.Equal(100, org.GetFund(), "the short fund is unchanged");
		ctx.True(LF_Hideout.GetOwner(SITE).IsEmpty(), "the site stays free");
		org.Credit(900);

		// A member without the buy right: refused, the fund unchanged.
		ctx.False(LF_OrgHideoutLease.Lease(MEMBER, SITE, T0), "a member without the buy right is refused");
		ctx.Equal(1000, org.GetFund(), "the refusal leaves the fund at $1,000");

		ctx.True(LF_OrgHideoutLease.Lease(FOUNDER, SITE, T0), "the founder leases with $1,000 in the fund");
		ctx.Equal(700, org.GetFund(), "the lease takes the first day: $700 left");
		LF_HideoutRentState rent = LF_HideoutRent.Find(SITE);
		ctx.NotNull(rent, "the lease starts a rent row");
		if (rent)
			ctx.Equal(T0 + DAY, rent.m_iPaidUntil, "the first day is paid until 24 h after the lease");

		// RedProof(): the sweeps are skipped, so every later rent assertion fails (`--red`).
		Sweep(T0 + DAY - 1);
		ctx.Equal(700, org.GetFund(), "a sweep before the day is up takes nothing");

		Sweep(T0 + DAY);
		ctx.Equal(400, org.GetFund(), "the sweep 24 h later takes the second day: $400 left");

		// The fund drops to $100: one unpaid day, nothing taken.
		ctx.True(org.Debit(300), "the gang spends $300");
		Sweep(T0 + 2 * DAY);
		ctx.Equal(100, org.GetFund(), "a short fund pays nothing");
		rent = LF_HideoutRent.Find(SITE);
		if (rent)
			ctx.Equal(1, rent.m_iUnpaidDays, "the short day counts one unpaid day");
		else
			ctx.Fail("the rent row stays after one unpaid day");
		ctx.EqualStr(org.GetId(), LF_Hideout.GetOwner(SITE), "one unpaid day keeps the lease");

		// The second unpaid day releases the hideout.
		Sweep(T0 + 3 * DAY);
		ctx.True(LF_Hideout.GetOwner(SITE).IsEmpty(), "the second unpaid day in a row releases the hideout");
		ctx.Equal(100, org.GetFund(), "the eviction takes nothing");
		ctx.EqualStr(LF_HideoutRent.REASON_RENT, watch.m_sReason, "LF_OnHideoutReleased fires with reason rent");
		ctx.EqualStr(SITE, watch.m_sHideoutId, "the event names the released site");
		ctx.True(!LF_HideoutRent.Find(SITE), "the released site has no rent row");

		// The eviction keeps the two owed days: the next lease costs them on top of the first day.
		ctx.Equal(2, LF_HideoutRent.CarriedDays(org.GetId()), "the eviction leaves two days owed with the gang");
		org.Credit(500);
		ctx.False(LF_OrgHideoutLease.Lease(FOUNDER, SITE, T0 + 4 * DAY), "a fund of $600 cannot lease while $600 is owed");
		ctx.Equal(600, org.GetFund(), "the refused lease takes nothing");
		org.Credit(600);
		ctx.True(LF_OrgHideoutLease.Lease(FOUNDER, SITE, T0 + 4 * DAY), "the gang leases again");
		ctx.Equal(300, org.GetFund(), "the new lease takes its first day and the two owed: $900");
		ctx.Equal(0, LF_HideoutRent.CarriedDays(org.GetId()), "the new lease settles the owed days");

		// An unpaid day is a debt (#5408): the next sweep that can pay takes it with the day.
		ctx.True(org.Debit(300), "the gang empties the fund");
		Sweep(T0 + 5 * DAY);
		ctx.EqualStr(LF_HideoutRentNotices.KEY_UNPAID, LF_HideoutRentNotices.LastKey(), "the members hear the rent went unpaid");
		org.Credit(600);
		Sweep(T0 + 6 * DAY);
		ctx.Equal(0, org.GetFund(), "the next sweep takes the owed day with today's: $600");
		rent = LF_HideoutRent.Find(SITE);
		if (rent)
			ctx.Equal(0, rent.m_iUnpaidDays, "a paid debt leaves nothing owed");
		else
			ctx.Fail("the rent row stays after the debt is paid");
		ctx.EqualStr(LF_HideoutRentNotices.KEY_PAID, LF_HideoutRentNotices.LastKey(), "the members hear the rent was paid");

		// Emptying the fund before every other sweep no longer halves the rent.
		Sweep(T0 + 7 * DAY);
		org.Credit(300);
		Sweep(T0 + 8 * DAY);
		ctx.Equal(0, org.GetFund(), "a fund of one day pays the oldest owed day");
		rent = LF_HideoutRent.Find(SITE);
		if (rent)
			ctx.Equal(1, rent.m_iUnpaidDays, "today's day stays owed");
		else
			ctx.Fail("the rent row stays while one day is owed");
		ctx.EqualStr(org.GetId(), LF_Hideout.GetOwner(SITE), "one owed day keeps the lease");
		Sweep(T0 + 9 * DAY);
		ctx.True(LF_Hideout.GetOwner(SITE).IsEmpty(), "skipping every other day runs the debt up to two days and ends the lease");
		ctx.EqualStr(LF_HideoutRentNotices.KEY_EVICTED, LF_HideoutRentNotices.LastKey(), "the members hear the lease ended");

		// Given up at the board path: the rent row goes with the next sweep.
		org.Credit(900);
		ctx.True(LF_OrgHideoutLease.Lease(FOUNDER, SITE, T0 + 10 * DAY), "the gang leases once more, paying the owed days");
		ctx.Equal(0, org.GetFund(), "evicted twice, the gang still paid every day: $900");
		ctx.True(LF_OrgHideoutLease.Release(FOUNDER, SITE), "the founder gives the lease up");
		Sweep(T0 + 11 * DAY);
		ctx.True(!LF_HideoutRent.Find(SITE), "a lease given up pays no more rent");
	}

	//------------------------------------------------------------------------------------------------
	protected void Sweep(int now)
	{
		if (!RedProof())
			LF_HideoutRent.Sweep(now);
	}
}

//------------------------------------------------------------------------------------------------
//! Keeps the last LF_OnHideoutReleased the test saw.
class LF_Test_HideoutLeaseBoardRentWatch : LF_EventSubscriber
{
	string m_sHideoutId;
	string m_sReason;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Test_HideoutLeaseBoardRent";
	}

	//------------------------------------------------------------------------------------------------
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnHideoutReleased released = LF_OnHideoutReleased.Cast(busEvent);
		if (!released)
			return false;

		m_sHideoutId = released.m_sHideoutId;
		m_sReason = released.m_sReason;
		return true;
	}
}
