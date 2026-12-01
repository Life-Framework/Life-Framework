// red-proof: observed 2026-11-29 `test --no-build --red LF_Test_EveronPrisonBreakPoints` -> RED PROOF OK: with the hook on the header lists no overlays and the test fails `the pack turns the break on` and `the pack names six extraction points (expected 6, got 0)`; the plain `--only` run is green. Re-observed 2026-12-01 (#5677 gate id): the same hook also fails `the pack names the compound gate's breach target (expected 'prison_compound_gate', got '')` and `the pack names the compound's own getaway points (expected 2, got 0)`.
//! everon/prison-break-points (#5326, BB-11 of #5215): under the Everon 1989 header the pack overlay of
//! LF_PrisonBreakConfig turns the prison break on with the D3 numbers and names six extraction points,
//! each with a pack name string. No coordinates and no distances (a town layout is never tested); the
//! points are placed by the town pass (BB-13).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPrisonBreakPoints : LF_Test
{
	static const ResourceName OVERLAY = "{CA47AF00151D43FF}Configs/Police/LF_PrisonBreak_Everon1989.conf";
	static const string NAME_KEY_PREFIX = "#LF-";	// the point's key is this plus PrisonBreakPoint_<id>
	static const int POINT_COUNT = 6;
	static const int COMPOUND_POINT_COUNT = 2;	// compound-west, compound-south: the getaway rows of the prison gate kit
	static const string GATE_TARGET = "prison_compound_gate";	// the breach target id of the gate row in the prison gate kit (tools/town/kits/prison-gate.json)

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/prison-break-points";
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasText(string key)
	{
		string text = WidgetManager.Translate(key);
		return !key.IsEmpty() && !text.IsEmpty() && text != key;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_MissionHeader header = LF_MissionHeader.GetCurrent();
		ctx.NotNull(header, "the pack leg runs under an LF mission header");
		if (!header)
			return;

		ctx.True(header.m_aLF_ConfigOverlays && header.m_aLF_ConfigOverlays.Find(OVERLAY) != -1, "the header lists the Everon prison break overlay");
		array<ResourceName> saved = {};
		if (header.m_aLF_ConfigOverlays)
			saved.Copy(header.m_aLF_ConfigOverlays);
		if (RedProof())
			header.m_aLF_ConfigOverlays = new array<ResourceName>();

		LF_PrisonBreakConfig.Reload();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		ctx.NotNull(config, "the prison break config loads");
		if (config)
		{
			ctx.True(config.m_bEnabled, "the pack turns the break on");
			ctx.Equal(2, config.MinOfficers(), "D3: two police weight on duty");
			ctx.EqualStr("sergeant", config.m_sDoubleRankId, "D3: a Sergeant counts double");
			ctx.Equal(300, config.MinSecondsLeft(), "D3: 300 s minimum left to serve");
			ctx.Equal(5400, config.CooldownSeconds(), "D3: 5400 s island cooldown");
			ctx.Equal(600, config.EscapeTermSeconds(), "D3: 600 s escape term");
			ctx.Equal(86400, config.BarSeconds(), "D3: 86400 s bar");
			ctx.EqualStr(GATE_TARGET, config.m_sCompoundGateTargetId, "the pack names the compound gate's breach target (#5677)");
			int compoundCount = 0;
			if (config.m_aCompoundExtractPointIds)
				compoundCount = config.m_aCompoundExtractPointIds.Count();

			ctx.Equal(COMPOUND_POINT_COUNT, compoundCount, "the pack names the compound's own getaway points (#5677)");
			if (config.m_aCompoundExtractPointIds)
			{
				foreach (string compoundId : config.m_aCompoundExtractPointIds)
				{
					ctx.True(HasText(NAME_KEY_PREFIX + "PrisonBreakPoint_" + compoundId), "compound point " + compoundId + " has a pack name string");
				}
			}

			array<string> ids = {};
			config.ExtractPointIds(ids);
			ctx.Equal(POINT_COUNT, ids.Count(), "the pack names six extraction points");
			array<string> seen = {};
			foreach (string id : ids)
			{
				ctx.True(seen.Find(id) == -1, "point id " + id + " is distinct");
				seen.Insert(id);
				ctx.True(HasText(NAME_KEY_PREFIX + "PrisonBreakPoint_" + id), "point " + id + " has a pack name string");
			}
		}

		// The run leaves the cached config as the next test expects it: loaded again under the real header.
		header.m_aLF_ConfigOverlays = saved;
		LF_PrisonBreakConfig.Reload();
	}
}
