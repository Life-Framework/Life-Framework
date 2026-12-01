// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_HideoutCaptureGuard` printed RED PROOF OK: with RedProof() on the site is assigned without a rent row, so the challenger captures a lease nobody pays for and "a paid lease cannot be captured" fails.
//! hideouts/capture-guard (#5684, TU-7, D17): a base lease whose rent is paid cannot be captured. A
//! challenger who stands on the site for far longer than captureSeconds builds no progress, the lease
//! and its held ground stay the lessee's, and the guard names a reason. Once a day of rent is owed the
//! same challenger takes the site with the ordinary rules. A captured site pays no rent, so it is never
//! protected. Presence comes through the sweep's test seam (LF_SiteSighting rows).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutCaptureGuard : LF_Test
{
	protected static const int T0 = 1800000000;
	protected static const int DAY = 86400;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/capture-guard";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		RunWiped(ctx);
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	//! Sweeps the site with one challenger organisation alone and moving until it flips or the budget ends.
	//! \return True when the site flipped.
	protected bool Challenge(string site, string orgId, int sweeps, inout int now)
	{
		int step = LF_ContestedSites.SWEEP_SECONDS;
		for (int i = 0; i < sweeps; i++)
		{
			now = now + step;
			float x = 100;
			if (i - 2 * (i / 2) == 1)
				x = 102;

			array<ref LF_SiteSighting> rows = {};
			rows.Insert(LF_SiteSighting.Create("guard-b1", orgId, Vector(x, 0, 100), 30));
			rows.Insert(LF_SiteSighting.Create("guard-b2", orgId, Vector(x, 0, 104), 10));
			if (LF_ContestedSites.SweepSite(site, rows, now, step) == LF_ESiteHoldOutcome.CAPTURED)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWiped(LF_TestContext ctx)
	{
		LF_OrganizationManager.Reset();
		LF_Hideout.Reset();
		LF_HideoutRent.ResetStatics();
		LF_HideoutCaptureGuard.ResetStatics();
		LF_ContestedSites.ResetStatics();

		string site = LF_TestAnnex.HIDEOUT_ID;
		string founderA = "guard-founder-a";
		LF_Organization orgA = LF_OrganizationManager.Create(founderA, "Guard Crew A");
		LF_Organization orgB = LF_OrganizationManager.Create("guard-founder-b", "Guard Crew B");
		ctx.NotNull(orgA, "organization A exists");
		ctx.NotNull(orgB, "organization B exists");
		if (!orgA || !orgB)
			return;

		string idA = orgA.GetId();
		string idB = orgB.GetId();
		ctx.EqualStr("", LF_HideoutCaptureGuard.RefusalFor(site), "a free site has no refusal");

		orgA.Credit(1000);
		if (RedProof())
			ctx.True(LF_Hideout.Assign(site, idA), "A holds the site with no rent row (red proof)");
		else
			ctx.True(LF_OrgHideoutLease.Lease(founderA, site, T0), "A leases the site and pays the first day");

		ctx.True(LF_Hideout.SetHeldGround(site, idA, 120, 40), "A holds ground on it");
		ctx.EqualStr("lease paid", LF_HideoutCaptureGuard.RefusalFor(site), "a paid lease has a refusal reason");

		LF_SiteSettings settings = LF_SitesConfig.For(site);
		int step = LF_ContestedSites.SWEEP_SECONDS;
		int budget = 2 * (settings.m_iCaptureSeconds / step + 10);
		int now = T0;

		// 1. B alone, moving, for twice the capture time: the paid lease holds.
		bool flipped = Challenge(site, idB, budget, now);
		ctx.False(flipped, "a paid lease cannot be captured");
		ctx.EqualStr(idA, LF_Hideout.GetOwner(site), "the lease stays A's");
		ctx.EqualFloat(0, LF_ContestedSites.CaptureProgressOf(site), 0.001, "the challenger builds no progress");
		ctx.Equal(0, LF_ContestedSites.Captures(), "no capture is published");

		// 2. A day of rent goes unpaid: the lease stands but is no longer protected, so B takes it.
		ctx.True(orgA.Debit(orgA.GetFund()), "A empties its fund");
		LF_HideoutRent.Sweep(T0 + DAY);
		LF_HideoutRentState rent = LF_HideoutRent.Find(site);
		ctx.NotNull(rent, "the rent row stays after one unpaid day");
		if (rent)
			ctx.Equal(1, rent.m_iUnpaidDays, "one day is owed");
		ctx.EqualStr(idA, LF_Hideout.GetOwner(site), "one unpaid day keeps the lease");
		ctx.EqualStr("", LF_HideoutCaptureGuard.RefusalFor(site), "a lease with rent owed has no refusal");

		flipped = Challenge(site, idB, budget, now);
		ctx.True(flipped, "B captures once the lease is unpaid");
		ctx.EqualStr(idB, LF_Hideout.GetOwner(site), "the lease moved to B");

		// 3. A captured site pays no rent, so it is never protected.
		ctx.True(LF_Hideout.IsCaptured(site), "B holds the site as captured ground");
		ctx.EqualStr("", LF_HideoutCaptureGuard.RefusalFor(site), "a captured site has no refusal");

		LF_HideoutCaptureGuard.ResetStatics();
		LF_ContestedSites.ResetStatics();
		LF_HideoutRent.ResetStatics();
		LF_Hideout.Reset();
		LF_OrganizationManager.Reset();
	}
}
