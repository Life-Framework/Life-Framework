// red-proof: new test, red first: with no LF_SupplyRun the file does not compile; the RedProof() hook skips the first hand-in, so "the first crate pays $370" and "the crate leaves the shoulder" fail.
//! The lighthouse supply run (#5299): a Hauling 15 player takes a crate at the depot, hands it in at a
//! lighthouse drop spot and is paid once; a second crate at the same lighthouse the same real day is
//! refused in words and stays with the hauler; another lighthouse, or the next day, pays again; a player
//! below Hauling 15 is refused at the depot and at the drop spot. A run pays above the $600 an hour
//! medic cap.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SupplyRun : LF_Test
{
	protected static const ResourceName SPOT = "{897C2A6F02D75762}Prefabs/Props/LF_ExportCraneSpot.et";	// a vanilla pallet box: any prop stands in for a spot
	protected static const string HAULER = "test-supply-run-hauler";
	protected static const string LIGHT_A = "test-lighthouse-a";
	protected static const string LIGHT_B = "test-lighthouse-b";
	protected static const string DEPOT = "test-supply-depot";
	protected static const int PAY = 370;
	protected static const int MEDIC_CAP_HOURLY = 600;	// the duty pay ladder's medic cap, docs/roadmap/next-release-0.3.0.md "The economy table"
	protected static const int DAY = 20400;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jobs/supply-run";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_SupplyRunConfig MakeConfig()
	{
		LF_SupplyRunConfig config = LF_SupplyRunConfig.CreateDefault();
		config.m_aSites.Insert(MakeSite(LIGHT_A, "Test Point"));
		config.m_aSites.Insert(MakeSite(LIGHT_B, "Test Rock"));
		return config;
	}

	//------------------------------------------------------------------------------------------------
	protected LF_SupplyRunSite MakeSite(string id, string name)
	{
		LF_SupplyRunSite site = new LF_SupplyRunSite();
		site.m_sId = id;
		site.m_sName = name;
		site.m_iPay = PAY;
		site.m_iRunMinutes = 30;
		return site;
	}

	//------------------------------------------------------------------------------------------------
	protected void Clean()
	{
		LF_SupplyRun.ResetStatics();
		LF_SupplyRunConfig.Reload();
		LF_JobLevels.Forget(HAULER);
		LF_Places.Unregister(LF_SupplyRun.DEPOT_KIND, DEPOT);
		LF_Places.Unregister(LF_SupplyRun.DROP_KIND, LIGHT_A);
		LF_Places.Unregister(LF_SupplyRun.DROP_KIND, LIGHT_B);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity MakeSpot(string kind, string id, IEntity near, float x)
	{
		IEntity spot = LF_Utils.SpawnEntityPrefab(SPOT, near.GetOrigin() + Vector(x, 0, 2));
		if (spot)
			LF_Places.Register(kind, id, spot);

		return spot;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetLevel(int level)
	{
		LF_JobLevels.SetLevelUnchecked(HAULER, "DELIVERY", level);
	}

	//------------------------------------------------------------------------------------------------
	protected string Hand(IEntity hauler, IEntity drop, out int paid)
	{
		string siteName;
		return LF_SupplyRun.Deliver(hauler, drop, paid, siteName);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Clean();
		LF_SupplyRunConfig.UseForTest(MakeConfig());
		LF_SupplyRun.SetDayForTest(DAY);

		IEntity hauler = LF_TestCharacterFixture.Spawn(ctx);
		ctx.NotNull(hauler, "the hauler spawns");
		IEntity depot;
		IEntity dropA;
		IEntity dropB;
		if (hauler)
		{
			LF_Utils.SetUidForTests(hauler, HAULER);
			depot = MakeSpot(LF_SupplyRun.DEPOT_KIND, DEPOT, hauler, -2);
			dropA = MakeSpot(LF_SupplyRun.DROP_KIND, LIGHT_A, hauler, 0);
			dropB = MakeSpot(LF_SupplyRun.DROP_KIND, LIGHT_B, hauler, 2);
			ctx.True(depot && dropA && dropB, "the depot and both drop spots spawn");
		}

		if (hauler && depot && dropA && dropB)
			RunChecks(ctx, hauler, depot, dropA, dropB);

		if (hauler)
		{
			IEntity left = LF_ShoulderCarry.Carried(hauler);
			if (left)
			{
				LF_ShoulderCarry.Drop(hauler);
				SCR_EntityHelper.DeleteEntityAndChildren(left);
			}
		}

		LF_Utils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(hauler);
		if (depot)
			SCR_EntityHelper.DeleteEntityAndChildren(depot);
		if (dropA)
			SCR_EntityHelper.DeleteEntityAndChildren(dropA);
		if (dropB)
			SCR_EntityHelper.DeleteEntityAndChildren(dropB);

		Clean();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunChecks(LF_TestContext ctx, IEntity hauler, IEntity depot, IEntity dropA, IEntity dropB)
	{
		int paid;
		int cash = LF_MoneyUtils.GetCash(hauler);

		// Below Hauling 15: refused at the depot and at the drop spot, nothing moves.
		SetLevel(14);
		ctx.EqualStr(LF_SupplyRun.REFUSE_LEVEL, LF_SupplyRun.Take(hauler, depot), "a Hauling 14 player is refused a crate at the depot");
		ctx.True(LF_ShoulderCarry.Carried(hauler) == null, "a refused take puts no crate on the shoulder");
		ctx.EqualStr(LF_SupplyRun.REFUSE_LEVEL, Hand(hauler, dropA, paid), "a Hauling 14 player is refused at the drop spot");
		ctx.Equal(0, paid, "a refused hand-in pays nothing");

		// Hauling 15 takes a crate; far from the depot is refused.
		SetLevel(15);
		ctx.EqualStr(LF_SupplyRun.REFUSE_NO_CRATE, Hand(hauler, dropA, paid), "no crate on the shoulder: the hand-in is refused");
		ctx.EqualStr("", LF_SupplyRun.Take(hauler, depot), "a Hauling 15 player takes a crate");
		ctx.True(LF_ShoulderCarry.Carried(hauler) != null, "the crate rides on the shoulder");
		ctx.EqualStr(LF_SupplyRun.REFUSE_CARRYING, LF_SupplyRun.Take(hauler, depot), "a second crate while carrying one is refused");

		// First hand-in at lighthouse A: the crate goes, the keeper pays once.
		if (!RedProof())
			ctx.EqualStr("", Hand(hauler, dropA, paid), "the first crate is accepted");

		ctx.Equal(PAY, paid, "the first crate pays $370");
		ctx.Equal(cash + PAY, LF_MoneyUtils.GetCash(hauler), "the cash lands once");
		ctx.True(LF_ShoulderCarry.Carried(hauler) == null, "the crate leaves the shoulder");
		ctx.True(LF_SupplyRun.IsServed(HAULER, LIGHT_A, DAY), "lighthouse A has the hauler's crate for the day");

		// A second crate at the same lighthouse the same day: refused in words, kept, unpaid.
		ctx.EqualStr("", LF_SupplyRun.Take(hauler, depot), "a second crate is taken");
		string refusal = Hand(hauler, dropA, paid);
		ctx.EqualStr(LF_SupplyRun.REFUSE_SERVED, refusal, "a second crate at the same lighthouse is refused in words");
		ctx.True(refusal.StartsWith("#"), "the refusal is a string key the player reads");
		ctx.Equal(0, paid, "the refused crate pays nothing");
		ctx.Equal(cash + PAY, LF_MoneyUtils.GetCash(hauler), "the cash did not move");
		ctx.True(LF_ShoulderCarry.Carried(hauler) != null, "the refused crate stays with the hauler");

		// The other lighthouse has not had its crate: it pays.
		ctx.EqualStr("", Hand(hauler, dropB, paid), "lighthouse B takes the crate");
		ctx.Equal(cash + 2 * PAY, LF_MoneyUtils.GetCash(hauler), "lighthouse B pays too");

		// The next real day, lighthouse A wants a crate again.
		LF_SupplyRun.SetDayForTest(DAY + 1);
		ctx.EqualStr("", LF_SupplyRun.Take(hauler, depot), "a crate is taken the next day");
		ctx.EqualStr("", Hand(hauler, dropA, paid), "lighthouse A takes the next day's crate");
		ctx.Equal(cash + 3 * PAY, LF_MoneyUtils.GetCash(hauler), "the next day pays again");

		// The pay per hour of a run sits above the medic cap.
		LF_SupplyRunConfig config = LF_SupplyRunConfig.Get();
		LF_SupplyRunSite site = config.FindSite(LIGHT_A);
		ctx.NotNull(site, "the planted lighthouse is configured");
		if (site)
			ctx.True(site.HourlyPay() > MEDIC_CAP_HOURLY, string.Format("a run pays %1 an hour, above the $%2 medic cap", site.HourlyPay(), MEDIC_CAP_HOURLY));
	}
}
