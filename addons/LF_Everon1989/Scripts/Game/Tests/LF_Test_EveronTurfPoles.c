// red-proof: RedProof() skips the last 5 seconds of the raise, so the CAPTURED and holder assertions fail (run `tools\cli test --no-build --red LF_Test_EveronTurfPoles`). Table rows (#7015): with the table as on main (six rows) `--only LF_Test_EveronTurfPoles` printed `[LFTEST] FAIL everon/turf-poles` (no row for tyrone); with the thirteen rows it passes.
//! The pack's turf pole table and prop (#5685, turf chapter #5645, D17), pack leg. The table
//! `Configs/Sites/LF_TurfPoles_Everon1989.conf` names the thirteen villages by place slug with no
//! coordinates, each a 30 m pole (an LF_SitesConfig overlay read through LF_SitesConfig.For). The pack's
//! pole prop, placed by the pack grid cell slice-tu-8, registers with LF_Places under kind `turf-pole`, reports the
//! table-or-attribute radius, and a gang's members at it feed the scoring loop (LF_TurfPoles.SweepPole,
//! the call the 5 s world sweep makes) until the pole is raised. The test spawns nothing.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronTurfPoles : LF_Test
{
	static const string NEUTRAL_ID = "turf-demo-neutral";
	static const string HELD_ID = "turf-demo-held";
	static const string ORG = "lf-test-turfpoles-gang";
	static const int POLE_RADIUS = 30;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/turf-poles";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The table: every village that has a pole, by place slug, each with its pole radius (a pole placed on
		// the island with no row here fails the validator validate-turf-pole-rows).
		array<string> slugs = {"meaux", "levie", "chotain", "montignac", "laruns", "entre-deux", "tyrone", "gravette", "figari", "villeneuf", "morton", "lamentin", "lemoule"};
		array<string> ids = {};
		LF_SitesConfig.SiteIds(ids);
		foreach (string slug : slugs)
		{
			ctx.True(ids.Find(slug) >= 0, "the pole table has a row for " + slug);
			LF_SiteSettings settings = LF_SitesConfig.For(slug);
			ctx.True(settings.m_bConfigured, "the row for " + slug + " is configured");
			ctx.Equal(POLE_RADIUS, settings.m_iRadius, "the " + slug + " pole radius is 30 m");
		}

		// The prop: the pack's debug grid places both poles (cell slice-tu-8); each registers as a turf pole.
		IEntity placed = LF_Places.Find(LF_TurfPoles.PLACE_KIND, NEUTRAL_ID);
		ctx.NotNull(placed, "the grid cell's neutral pole registers with LF_Places as a turf pole");
		ctx.NotNull(LF_Places.Find(LF_TurfPoles.PLACE_KIND, HELD_ID), "the grid cell's held-look pole registers under its own id");
		LF_TurfPoleComponent pole = LF_Component<LF_TurfPoleComponent>.Find(placed);
		ctx.NotNull(pole, "the placed pole carries the turf pole component");
		if (!pole)
			return;

		ctx.EqualStr(NEUTRAL_ID, pole.GetPoleId(), "the pole reports its id");
		ctx.True(pole.GetRadius() == POLE_RADIUS, "the pole's radius is 30 m");

		// The scoring loop: the world sweep sees nobody (no player stands there), then a gang's
		// members at the pole raise it in 30 minutes.
		LF_TurfPoles.ClearState();
		LF_TurfPoles.SweepAll(LF_TurfPoles.SWEEP_SECONDS);
		ctx.True(LF_TurfPoles.HolderOf(NEUTRAL_ID).IsEmpty(), "an empty square leaves the pole unheld");

		LF_SiteRules rules = LF_TurfPoles.Rules();
		int crew = LF_Utils.MaxInt(rules.m_iMinMembersPresent, 1) + 1;
		array<ref LF_SiteSighting> seen = {};
		for (int i = 0; i < crew; i++)
			seen.Insert(LF_SiteSighting.Create(string.Format("%1-member-%2", ORG, i), ORG, placed.GetOrigin(), 1));

		string poleId = pole.GetPoleId();
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(poleId, seen, LF_TurfPoles.RAISE_SECONDS - 5), "the gang at the placed pole starts raising it");
		ctx.True(LF_TurfPoles.HolderOf(poleId).IsEmpty(), "the pole is unheld before the raise completes");
		if (!RedProof())
			ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, LF_TurfPoles.SweepPole(poleId, seen, 5), "the last seconds raise the placed pole");

		ctx.EqualStr(ORG, LF_TurfPoles.HolderOf(poleId), "the gang holds the placed pole");
		ctx.True(LF_TurfPoles.HolderOf(HELD_ID).IsEmpty(), "the other pole is untouched");

		LF_TurfPoles.ClearState();
	}
}
