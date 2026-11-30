// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_SupplyRunPerHauler`: RED-OK jobs/supply-run-per-hauler (RedProof skips hauler B's hand-in; "hauler B's cash lands (expected 370, got 0)"). On the old server-wide day book hauler B was refused at the same lighthouse; green with the per-hauler key.
//! The lighthouse supply run's day book is per hauler (#5211, the lead's D8 decision of 2026-11-30): a keeper
//! takes one crate a real day from each hauler, so a second hauler at the same lighthouse the same day is paid,
//! while the first hauler's second crate there is still refused in words and stays with them. Several haulers
//! can each run every lighthouse a day: the loop that pays the helicopter back.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SupplyRunPerHauler : LF_Test
{
	protected static const ResourceName SPOT = "{897C2A6F02D75762}Prefabs/Props/LF_ExportCraneSpot.et";	// a vanilla pallet box: any prop stands in for a spot
	protected static const string HAULER_A = "test-supply-per-hauler-a";
	protected static const string HAULER_B = "test-supply-per-hauler-b";
	protected static const string LIGHT = "test-lighthouse-per-hauler";
	protected static const string DEPOT = "test-supply-depot-per-hauler";
	protected static const int PAY = 370;
	protected static const int DAY = 20401;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jobs/supply-run-per-hauler";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_SupplyRunConfig MakeConfig()
	{
		LF_SupplyRunConfig config = LF_SupplyRunConfig.CreateDefault();
		LF_SupplyRunSite site = new LF_SupplyRunSite();
		site.m_sId = LIGHT;
		site.m_sName = "Test Light";
		site.m_iPay = PAY;
		site.m_iRunMinutes = 30;
		config.m_aSites.Insert(site);
		return config;
	}

	//------------------------------------------------------------------------------------------------
	protected void Clean()
	{
		LF_SupplyRun.ResetStatics();
		LF_SupplyRunConfig.Reload();
		LF_JobLevels.Forget(HAULER_A);
		LF_JobLevels.Forget(HAULER_B);
		LF_Places.Unregister(LF_SupplyRun.DEPOT_KIND, DEPOT);
		LF_Places.Unregister(LF_SupplyRun.DROP_KIND, LIGHT);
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
	protected void DropCarried(IEntity hauler)
	{
		if (!hauler)
			return;

		IEntity left = LF_ShoulderCarry.Carried(hauler);
		if (!left)
			return;

		LF_ShoulderCarry.Drop(hauler);
		SCR_EntityHelper.DeleteEntityAndChildren(left);
	}

	//------------------------------------------------------------------------------------------------
	//! One hauler (`uid` acting through the test uid hook) takes a crate and hands it in.
	protected string Run1(IEntity hauler, string uid, IEntity depot, IEntity drop, out int paid)
	{
		paid = 0;
		LF_Utils.SetUidForTests(hauler, uid);
		string took = LF_SupplyRun.Take(hauler, depot);
		if (!took.IsEmpty())
			return took;

		string siteName;
		return LF_SupplyRun.Deliver(hauler, drop, paid, siteName);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Clean();
		LF_SupplyRunConfig.UseForTest(MakeConfig());
		LF_SupplyRun.SetDayForTest(DAY);
		LF_JobLevels.SetLevelUnchecked(HAULER_A, "DELIVERY", 15);
		LF_JobLevels.SetLevelUnchecked(HAULER_B, "DELIVERY", 15);

		IEntity haulerA = LF_TestCharacterFixture.Spawn(ctx);
		IEntity haulerB = LF_TestCharacterFixture.Spawn(ctx);
		ctx.True(haulerA && haulerB, "both haulers spawn");
		IEntity depot;
		IEntity drop;
		if (haulerA && haulerB)
		{
			depot = MakeSpot(LF_SupplyRun.DEPOT_KIND, DEPOT, haulerA, -2);
			drop = MakeSpot(LF_SupplyRun.DROP_KIND, LIGHT, haulerA, 0);
			ctx.True(depot && drop, "the depot and the drop spot spawn");
		}

		if (haulerA && haulerB && depot && drop)
			RunChecks(ctx, haulerA, haulerB, depot, drop);

		DropCarried(haulerA);
		DropCarried(haulerB);
		LF_Utils.SetUidForTests(null, "");
		LF_TestCharacterFixture.Delete(haulerA);
		LF_TestCharacterFixture.Delete(haulerB);
		if (depot)
			SCR_EntityHelper.DeleteEntityAndChildren(depot);
		if (drop)
			SCR_EntityHelper.DeleteEntityAndChildren(drop);

		Clean();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunChecks(LF_TestContext ctx, IEntity haulerA, IEntity haulerB, IEntity depot, IEntity drop)
	{
		int paid;
		int cashA = LF_MoneyUtils.GetCash(haulerA);
		int cashB = LF_MoneyUtils.GetCash(haulerB);

		ctx.EqualStr("", Run1(haulerA, HAULER_A, depot, drop, paid), "hauler A's crate is accepted");
		ctx.Equal(PAY, paid, "hauler A is paid $370");
		ctx.True(LF_SupplyRun.IsServed(HAULER_A, LIGHT, DAY), "the keeper has hauler A's crate for the day");
		ctx.False(LF_SupplyRun.IsServed(HAULER_B, LIGHT, DAY), "the keeper has not had hauler B's crate");

		// The same lighthouse, the same day, another hauler: paid.
		string second;
		if (!RedProof())
			second = Run1(haulerB, HAULER_B, depot, drop, paid);

		ctx.EqualStr("", second, "hauler B's crate at the same lighthouse the same day is accepted");
		ctx.Equal(PAY, paid, "hauler B is paid $370 too");
		ctx.Equal(cashB + PAY, LF_MoneyUtils.GetCash(haulerB), "hauler B's cash lands");
		ctx.True(LF_ShoulderCarry.Carried(haulerB) == null, "hauler B's crate leaves the shoulder");

		// Hauler A's second crate there that day: refused in words, kept, unpaid.
		string refusal = Run1(haulerA, HAULER_A, depot, drop, paid);
		ctx.EqualStr(LF_SupplyRun.REFUSE_SERVED, refusal, "hauler A's second crate at the same lighthouse is refused in words");
		ctx.Equal(0, paid, "the refused crate pays nothing");
		ctx.Equal(cashA + PAY, LF_MoneyUtils.GetCash(haulerA), "hauler A's cash did not move again");
		ctx.True(LF_ShoulderCarry.Carried(haulerA) != null, "the refused crate stays with hauler A");
	}
}
