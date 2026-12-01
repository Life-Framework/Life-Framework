// red-proof: `tools\cli test --no-build --red LF_Test_OrgWarForfeitPole` (RedProof() skips the subscriber install): the lapse moves no pole, so "the declarer takes the target's newest pole" fails; see the PR for the RED-OK line.
//! org/war-forfeit-pole (#5679, turf chapter #5645): a declaration that lapses unanswered moves one turf pole
//! from the target to the declarer, the newest one the target holds (shortest hold). A target with no pole
//! only gets the lapse cooldown, an answered war and a forfeit move nothing, and a second lapse takes the
//! next newest pole. The lapse cooldown still applies in every case.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_OrgWarForfeitPole : LF_Test
{
	protected static const string POLE_OLD = "forfeitpole-old";
	protected static const string POLE_NEW = "forfeitpole-new";
	protected static const string POLE_MID = "forfeitpole-mid";
	protected static const string POLE_RIVAL = "forfeitpole-rival";

	override string GetName()
	{
		return "org/war-forfeit-pole";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_OrganizationManager.Reset();
		LF_OrgWars.ResetStatics();
		LF_OrgWarSweep.ResetStatics();
		LF_OrgWarAnnounce.ResetStatics();
		LF_OrgWarForfeitPole.ResetStatics();
		LF_TurfPoles.ClearState();
		if (!RedProof())
			LF_OrgWarSweep.Install();

		LF_Organization declarer = LF_OrganizationManager.Create("forfeitpole-founder-a", "Forfeit Pole Alpha");
		LF_Organization target = LF_OrganizationManager.Create("forfeitpole-founder-b", "Forfeit Pole Bravo");
		LF_Organization bystander = LF_OrganizationManager.Create("forfeitpole-founder-c", "Forfeit Pole Charlie");
		ctx.NotNull(declarer, "the declarer is registered");
		ctx.NotNull(target, "the target is registered");
		ctx.NotNull(bystander, "the bystander is registered");
		if (!declarer || !target || !bystander)
			return;

		string a = declarer.GetId();
		string b = target.GetId();
		string c = bystander.GetId();

		// The target holds three poles (held 5000, 100 and 900 seconds); the bystander holds one.
		array<string> poleIds = {POLE_OLD, POLE_NEW, POLE_MID, POLE_RIVAL};
		array<string> holders = {b, b, b, c};
		array<int> holdSeconds = {5000, 100, 900, 10};
		LF_TurfPoles.RestoreHolders(poleIds, holders, holdSeconds);
		ctx.EqualStr(POLE_NEW, LF_OrgWarForfeitPole.NewestHeldPole(b), "the newest held pole is the shortest hold");

		LF_OrgWarRules rules = new LF_OrgWarRules();
		rules.m_iAnswerSeconds = 600;
		rules.m_iLengthSeconds = 3600;
		rules.m_iCooldownSeconds = 7200;
		rules.m_iLapseCooldownSeconds = 3600;
		int t0 = 1800000000;

		// A lapse: the declarer takes the target's newest pole, nothing else moves.
		LF_OrgWarRecord first;
		LF_OrgWarRecord refused;
		ctx.EqualStr("", LF_OrgWars.Declare(a, b, t0, rules, first), "A declares on B");
		LF_OrgWarSweep.SweepAt(t0 + 601);
		ctx.Equal(LF_EOrgWarState.LAPSED, first.m_eState, "the unanswered declaration lapses");
		ctx.EqualStr(a, LF_TurfPoles.HolderOf(POLE_NEW), "the declarer takes the target's newest pole");
		ctx.EqualStr(b, LF_TurfPoles.HolderOf(POLE_OLD), "the target keeps its oldest pole");
		ctx.EqualStr(b, LF_TurfPoles.HolderOf(POLE_MID), "the target keeps its middle pole");
		ctx.EqualStr(c, LF_TurfPoles.HolderOf(POLE_RIVAL), "a third gang's pole does not move");
		ctx.Equal(1, LF_OrgWarForfeitPole.Forfeits(), "one pole moved");
		LF_SiteHoldState moved = LF_TurfPoles.StateOf(POLE_NEW);
		if (moved)
			ctx.Equal(0, moved.HoldSeconds(), "the new holder's hold clock starts at zero");

		ctx.Equal(t0 + 600 + 3600, first.m_iCooldownUntil, "the lapse cooldown still applies");
		ctx.EqualStr(LF_OrgWars.REFUSE_COOLDOWN, LF_OrgWars.Declare(a, b, first.m_iCooldownUntil - 1, rules, refused), "the pair is on cooldown after the lapse");

		// A second lapse takes the next newest pole (the 900 s one; the one just moved is not the target's any more).
		LF_OrgWarRecord second;
		ctx.EqualStr("", LF_OrgWars.Declare(a, b, first.m_iCooldownUntil, rules, second), "A declares on B again after the cooldown");
		LF_OrgWarSweep.SweepAt(first.m_iCooldownUntil + 601);
		ctx.EqualStr(a, LF_TurfPoles.HolderOf(POLE_MID), "the second lapse takes the next newest pole");
		ctx.EqualStr(b, LF_TurfPoles.HolderOf(POLE_OLD), "the target keeps its last pole");

		// An answered war that runs out moves no pole.
		int t1 = second.m_iCooldownUntil + 10;
		LF_OrgWarRecord answered;
		ctx.EqualStr("", LF_OrgWars.Declare(a, b, t1, rules, answered), "A declares a third time");
		ctx.EqualStr("", LF_OrgWars.Accept(answered.m_sWarId, t1 + 10, rules), "B answers");
		LF_OrgWarSweep.SweepAt(answered.m_iEndsAt);
		ctx.EqualStr(b, LF_TurfPoles.HolderOf(POLE_OLD), "a war that ran its course moves no pole");
		ctx.Equal(2, LF_OrgWarForfeitPole.Forfeits(), "still two poles moved");

		// A target with no pole only gets the cooldown.
		LF_TurfPoles.ClearState();
		int t2 = answered.m_iCooldownUntil + 10;
		LF_OrgWarRecord bare;
		ctx.EqualStr("", LF_OrgWars.Declare(a, b, t2, rules, bare), "A declares on a gang with no pole");
		LF_OrgWarSweep.SweepAt(t2 + 601);
		ctx.Equal(LF_EOrgWarState.LAPSED, bare.m_eState, "the declaration lapses");
		ctx.Equal(2, LF_OrgWarForfeitPole.Forfeits(), "no pole moved");
		ctx.Equal(t2 + 600 + 3600, bare.m_iCooldownUntil, "the cooldown applies");

		// An organisation that emptied forfeits by reason "forfeit": no pole moves.
		LF_TurfPoles.RestoreHolders(poleIds, holders, holdSeconds);
		LF_OrgWarRecord emptied;
		int t3 = bare.m_iCooldownUntil + 10;
		ctx.EqualStr("", LF_OrgWars.Declare(a, b, t3, rules, emptied), "A declares once more");
		LF_OrgWarSweep.ForfeitOf(b, t3 + 5);
		ctx.Equal(2, LF_OrgWarForfeitPole.Forfeits(), "a forfeit by an emptied org moves no pole");
		ctx.EqualStr(b, LF_TurfPoles.HolderOf(POLE_NEW), "the pole stays with the target");

		LF_OrgWarForfeitPole.ResetStatics();
		LF_OrgWarAnnounce.ResetStatics();
		LF_OrgWarSweep.ResetStatics();
		LF_OrgWars.ResetStatics();
		LF_TurfPoles.ClearState();
		LF_OrganizationManager.Reset();
	}
}
