// red-proof: Observed 2026-11-29 with `tools\cli test --no-build --only LF_Test_EveronCrewRob` before the overlay, the pack till and the string existed: FAIL "the take grows $6 a second (expected 6, got 5)", "the take stops at $1,800 (expected 1800, got 1500)", "the response window is two minutes (expected 120, got 90)", "the crew till needs no police on duty (expected 0, got -1)", "one crew job per station every 45 minutes (expected 2700, got -1)", "the clerk prompt resolves in the pack table (... got '#LF-CrewRob_HandsUp')". Green after.
//! #5219 (CN-1 of #5213) in game: under the Everon 1989 header (the pack leg of `tools\cli test`), the
//! crew job at the fuel stations loads the pack values. The crew robbery overlay is listed and layered
//! over the core table (crew of 2, $6 a second, $1,800 cap, 120 s response window); the pack crew
//! till starts with no police on duty and rests 45 minutes; a crew of two at the cap each takes more
//! than a lone fuel till; the clerk prompt is a pack string.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronCrewRob : LF_Test
{
	static const ResourceName OVERLAY = "{5ED4A7EBC891A63D}Configs/Crime/LF_CrewRob_Everon1989.conf";
	static const ResourceName CREW_TILL = "{B57AF09646D41AB4}Prefabs/Props/Commercial/LF_CrewTill_Everon1989.et";
	static const ResourceName FUEL_TILL = "{9D3A51E060EFE982}Prefabs/Props/Commercial/LF_FuelTill_Attended.et";
	static const string HANDS_UP = "#LF-CrewRob_HandsUp";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/crew-rob";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (header && header.m_aLF_ConfigOverlays)
			ctx.True(header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the crew robbery overlay");
		else
			ctx.Fail("the header lists no config overlays");

		LF_CrewRobConfig.Reload();
		LF_CrewRobConfig config = LF_CrewRobConfig.Get();
		ctx.NotNull(config, "the crew robbery table loads");
		if (config)
		{
			ctx.Equal(2, config.m_iMinCrew, "a crew is the holder and one lookout");
			ctx.Equal(6, config.m_iTakePerSecond, "the take grows $6 a second");
			ctx.Equal(1800, config.m_iTakeCap, "the take stops at $1,800");
			ctx.Equal(120, config.m_fResponseWindowSeconds, "the response window is two minutes");
			ctx.Equal(300, LF_CrewRobRules.Take(300, config.m_iTakePerSecond, config.m_iTakeCap) / config.m_iTakePerSecond, "five minutes of holding reach the cap");
		}

		ctx.Equal(0, ReadInt(CREW_TILL, "LF_RobAction", "m_iMinPoliceOnDuty", -1), "the crew till needs no police on duty");
		ctx.Equal(2700, ReadFloat(CREW_TILL, "LF_RobAction", "m_fCooldown", -1), "one crew job per station every 45 minutes");
		ctx.Equal(1, ReadInt(CREW_TILL, "LF_RobAction", "m_bCrewJob", 0), "the pack till is a crew job");

		if (config)
		{
			array<int> shares = {};
			LF_CrewRobRules.Split(config.m_iTakeCap, config.m_iMinCrew, shares);
			int perHead = 0;
			if (!shares.IsEmpty())
				perHead = shares[shares.Count() - 1];

			int fuelPayout = ReadInt(FUEL_TILL, "LF_RobAction", "m_iMoneyAmount", 0);
			ctx.Equal(150, fuelPayout, "a lone fuel till pays $150");
			ctx.True(perHead > fuelPayout, string.Format("a crew share at the cap ($%1) beats a lone fuel till ($%2)", perHead, fuelPayout));
			ctx.Equal(900, perHead, "a crew of two splits the cap $900 each");
			// The bank leg of the acceptance (a crew share under a bank robber's share) waits on the bank
			// haul: bank_room pays one $500 bag today (LF_Test_EveronSafeTypes locks it), $166 a head
			// for a crew of three. Follow-up #5336.
		}

		string handsUp = WidgetManager.Translate(HANDS_UP);
		ctx.EqualStr("Hands where I can see them!", handsUp, "the clerk prompt resolves in the pack table");

		LF_CrewRobConfig.Reload();
	}

	//------------------------------------------------------------------------------------------------
	//! The first action of \p className on \p prefab's actions manager, or null.
	protected BaseContainer FindAction(ResourceName prefab, string className)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		IEntitySource source = res.GetResource().ToEntitySource();
		if (!source)
			return null;

		for (int i = 0, n = source.GetComponentCount(); i < n; i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (component.GetClassName() != "ActionsManagerComponent")
				continue;

			BaseContainerList actions = component.GetObjectArray("additionalActions");
			if (!actions)
				continue;

			for (int a = 0; a < actions.Count(); a++)
			{
				if (actions.Get(a).GetClassName() == className)
					return actions.Get(a);
			}
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected int ReadInt(ResourceName prefab, string className, string field, int fallback)
	{
		BaseContainer action = FindAction(prefab, className);
		int value = fallback;
		if (action)
			action.Get(field, value);
		return value;
	}

	//------------------------------------------------------------------------------------------------
	protected float ReadFloat(ResourceName prefab, string className, string field, float fallback)
	{
		BaseContainer action = FindAction(prefab, className);
		float value = fallback;
		if (action)
			action.Get(field, value);
		return value;
	}
}
