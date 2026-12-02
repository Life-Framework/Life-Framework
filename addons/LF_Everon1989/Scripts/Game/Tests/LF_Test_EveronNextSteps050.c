// red-proof: 2026-12-01 (#5738) `tools/cli.mjs test --no-build --only LF_Test_EveronNextSteps050` on the table before the four rows existed: every lookup came back null and the test failed (RED); with the rows it passes. `--red` skips the lookups (RedProof) so each row assert fails. Supply board pay (#5726 follow-up): the run on the old `m_iPayPerHour 500` failed the 705 assert (RED), with 705 it passes.
//! everon/next-steps-050 (#5738, 0.5.0 IS-2): past hour 25 the F2 "What to do next" table offers four more rows, each
//! with a person or place to ask: the reserve depot's rota papers at the north outpost (Marcel says it changes on
//! Sundays), a turf pole, the supply board and the tow truck for an officer. Each stands, reads from pack strings in
//! US English, guides to its place kind, and carries its gate: "past hour 25" is any trade at level 15 (the rota and
//! the pole also need a criminal record), the tow call is the police faction's.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronNextSteps050 : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/next-steps-050";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ActivityDef CheckRow(LF_TestContext ctx, LF_ActivityConfig config, string id, string kind, string placeId)
	{
		LF_ActivityDef def;
		if (!RedProof())
			def = config.Find(id);

		ctx.NotNull(def, "the pack lists the row: " + id);
		if (!def)
			return null;

		ctx.EqualStr(string.Empty, LF_ActivityConfig.Problem(def), "the row stands: " + id);
		ctx.EqualStr(kind, def.m_sPlaceKind, "the row's distance is to its place: " + id);
		ctx.EqualStr(placeId, def.m_sPlaceId, "on the place id: " + id);
		ctx.True(def.StepCount() > 0, "the row has a step: " + id);
		if (def.StepCount() > 0)
		{
			LF_ActivityStep first = def.m_aSteps[0];
			ctx.EqualStr(kind, first.m_sTargetKind, "Guide me points at the same place kind: " + id);
			ctx.EqualStr(placeId, first.m_sTargetId, "and the same place id: " + id);
			string note = WidgetManager.Translate(first.m_sNoteKey);
			ctx.True(!note.IsEmpty() && note != first.m_sNoteKey, "the step note is in the string table: " + id);
			string title = WidgetManager.Translate(first.m_sTitleKey);
			ctx.True(!title.IsEmpty() && title != first.m_sTitleKey, "the step title is in the string table: " + id);
			ctx.False(note.Contains("colour") || note.Contains("licence"), "the step note is US English: " + id);
		}

		string name = WidgetManager.Translate(def.m_sNameKey);
		ctx.True(!name.IsEmpty() && name != def.m_sNameKey, "the name is in the string table: " + id);
		string pitch = WidgetManager.Translate(def.m_sPitchKey);
		ctx.True(!pitch.IsEmpty() && pitch != def.m_sPitchKey, "the pitch is in the string table: " + id);
		ctx.False(pitch.Contains("colour") || pitch.Contains("licence"), "the pitch is US English: " + id);
		return def;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ActivityTable.ResetStatics();
		LF_ActivityConfig config = LF_ActivityTable.Get();
		ctx.NotNull(config, "the activity table loads");
		if (!config)
			return;

		LF_ActivityDef rota = CheckRow(ctx, config, "reserverota", LF_Outpost.PLACE_KIND, "north");
		LF_ActivityDef turf = CheckRow(ctx, config, "turfpole", LF_TurfPoles.PLACE_KIND, string.Empty);
		LF_ActivityDef board = CheckRow(ctx, config, "supplyboard", LF_SignComponent.PLACE_KIND, "supply_board");
		LF_ActivityDef tow = CheckRow(ctx, config, "towcall", "PoliceDesk", string.Empty);

		LF_TestGateFacts fresh = new LF_TestGateFacts();
		LF_TestGateFacts miner14 = new LF_TestGateFacts();
		miner14.m_mLevels.Set("MINER", 14);
		LF_TestGateFacts miner15 = new LF_TestGateFacts();
		miner15.m_mLevels.Set("MINER", 15);
		LF_TestGateFacts crook15 = new LF_TestGateFacts();
		crook15.m_mLevels.Set("MINER", 15);
		crook15.m_bRecord = true;

		// The rota and the pole are crime rows: past hour 25 and a record.
		ctx.NotNull(rota, "rota row for the gate check");
		if (rota)
		{
			ctx.EqualStr("trade", LF_ActivityRules.Gate(rota, fresh), "a new civilian does not see the rota row");
			ctx.EqualStr("trade", LF_ActivityRules.Gate(rota, miner14), "a level-14 trade is not past hour 25 for the rota");
			ctx.EqualStr("record", LF_ActivityRules.Gate(rota, miner15), "level 15 with a clean sheet does not see the rota row");
			ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(rota, crook15), "level 15 and a record sees the rota row");
			ctx.Equal(0, rota.m_iPayPerHour, "the rota is a cost ($1,500), not a wage");
			ctx.Equal(LF_EActivityCheck.ARRIVE, rota.m_aSteps[0].m_eCheck, "the rota step finishes on arrival at the outpost");
		}

		ctx.NotNull(turf, "turf row for the gate check");
		if (turf)
		{
			ctx.EqualStr("trade", LF_ActivityRules.Gate(turf, miner14), "a level-14 trade is not past hour 25 for the pole");
			ctx.EqualStr("record", LF_ActivityRules.Gate(turf, miner15), "level 15 with a clean sheet does not see the pole row");
			ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(turf, crook15), "level 15 and a record sees the pole row");
			ctx.Equal(0, turf.m_iPayPerHour, "the street tax is no wage");
		}

		// The supply board is a worker's row on the civilian rung: past hour 25, no record needed.
		ctx.NotNull(board, "supply board row for the gate check");
		if (board)
		{
			ctx.EqualStr("trade", LF_ActivityRules.Gate(board, fresh), "a new civilian does not see the supply board row");
			ctx.EqualStr("trade", LF_ActivityRules.Gate(board, miner14), "a level-14 trade is not past hour 25 for the board");
			ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(board, miner15), "a level-15 trade sees the supply board row");
			// The row promises what the board pays: its lowest day is 705 an hour (`tools/cli economy`, the supply board section; it said 500 while the days paid 705 to 740, #5726).
			ctx.Equal(705, board.m_iPayPerHour, "the board row promises the lowest day of the board, 705 an hour");
		}

		// The tow call is the officer's: police faction, on the police pay row (the lowest rung, above no civilian trade).
		ctx.NotNull(tow, "tow row for the gate check");
		if (tow)
		{
			ctx.EqualStr("POLICE", tow.m_sFaction, "the tow row is for the police faction");
			ctx.EqualStr("faction", LF_ActivityRules.Gate(tow, miner15), "a civilian does not see the tow row");
			ctx.True(tow.m_iPayPerHour >= 350 && tow.m_iPayPerHour <= 450, "the tow row shows the police pay ladder: " + tow.m_iPayPerHour);
			ctx.Equal(LF_EActivityCheck.DUTY, tow.m_aSteps[0].m_eCheck, "the tow step finishes when the officer is on duty");
			ctx.EqualStr("POLICE", tow.m_aSteps[0].m_sCheckParam, "on the police duty");
		}
	}
}
