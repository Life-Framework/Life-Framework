// red-proof: 2026-11-30 (#5241 follow-up) `tools/cli.mjs test --no-build --red LF_Test_EveronActivityStarters` printed RED PROOF OK with the south outpost lookup skipped; the old conf (Townsfolk id marcel) fails the kind and id asserts and `tools/validation/validate-activity-places.mjs` fails it on the island layers; with outpost/south it passes (2 assertions in 2 tests, pack leg). Earlier: 2026-11-30 (#5241) `tools/cli.mjs test --no-build --only LF_Test_EveronActivityStarters` with the new assertions and no crewjob, barnlease, southoutpost or pilotlicense rows failed (RED, 2 failures: the id list and the late-row lookups); with the rows it passes. Earlier: 2026-11-24 `tools/cli.mjs test --no-build --only LF_Test_EveronActivityStarters` ran on the table before the four rows existed: every row lookup came back null and the test failed (RED); with the rows in it passes.
//! everon/activity-starters (#4709): under the Everon 1989 header (the pack leg) the F2 "What to do next" table also
//! offers the four island starters after the seven earning ones: found a crew at the gang registry (`OrgDesk`), the
//! truck check at the north-east truck yard (`TruckCheckStart`), the perk pick at the labor office (`LabourOffice`)
//! and the first rumor of crime at the fence's yard (`FenceYard`). Each stands (LF_ActivityConfig.Problem), reads
//! from pack strings, and its first step guides to a place kind the island places.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronActivityStarters : LF_Test
{
	//! Place kinds the Saint-Philippe layers place (Place_saint-philippe_org, _labour, _fence and
	//! Place_ne-compound_truckyard under Worlds/MainWorld/MainWorld_Layers).
	protected static const string ISLAND_KINDS = "OrgDesk,TruckCheckStart,LabourOffice,FenceYard";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/activity-starters";
	}

	//------------------------------------------------------------------------------------------------
	//! \param wage False for a row that is a first step, not a job: it pays nothing and F2 says "no wage" (#5119).
	protected void CheckRow(LF_TestContext ctx, LF_ActivityConfig config, string id, string kind, bool wage = true)
	{
		LF_ActivityDef def;
		if (!RedProof())
			def = config.Find(id);

		ctx.NotNull(def, "the pack lists the starter: " + id);
		if (!def)
			return;

		ctx.EqualStr(string.Empty, LF_ActivityConfig.Problem(def), "the starter stands: " + id);
		if (wage)
		{
			ctx.True(def.m_iPayPerHour > 0, "the starter says what it pays: " + id);
		}
		else
		{
			// Founding a crew pays nothing: no made-up hourly figure on the row (#5119).
			ctx.Equal(0, def.m_iPayPerHour, "a starter that is not a wage carries no pay figure: " + id);
			string badge = LF_ActivityPage.PayText(def.m_iPayPerHour);
			ctx.EqualStr(LF_Terms.Text("#LF-Activity_PayNone"), badge, "its F2 badge says it pays no wage: " + id);
			ctx.False(badge.Contains("$"), "its F2 badge shows no money: " + id);
		}

		ctx.EqualStr(kind, def.m_sPlaceKind, "the starter's distance is to the place: " + id);
		ctx.True(def.StepCount() > 0, "the starter has a step: " + id);
		if (def.StepCount() == 0)
			return;

		LF_ActivityStep first = def.m_aSteps[0];
		ctx.EqualStr(kind, first.m_sTargetKind, "Guide me points at the place kind: " + id);
		array<string> islandKinds = {};
		ISLAND_KINDS.Split(",", islandKinds, false);
		ctx.True(islandKinds.Find(first.m_sTargetKind) != -1, "the island places that kind: " + first.m_sTargetKind);

		string name = WidgetManager.Translate(def.m_sNameKey);
		ctx.True(!name.IsEmpty() && name != def.m_sNameKey, "the name is in the string table: " + id);
		string pitch = WidgetManager.Translate(def.m_sPitchKey);
		ctx.True(!pitch.IsEmpty() && pitch != def.m_sPitchKey, "the pitch is in the string table: " + id);
		foreach (LF_ActivityStep step : def.m_aSteps)
		{
			string note = WidgetManager.Translate(step.m_sNoteKey);
			ctx.True(!note.IsEmpty() && note != step.m_sNoteKey, "the step note is in the string table: " + id + "/" + step.m_sStepId);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ActivityTable.ResetStatics();
		LF_ActivityConfig config = LF_ActivityTable.Get();
		ctx.NotNull(config, "the activity table loads");
		if (!config)
			return;

		CheckRow(ctx, config, "crew", "OrgDesk", false);
		CheckRow(ctx, config, "truckcheck", "TruckCheckStart");
		CheckRow(ctx, config, "perkpick", "LabourOffice");
		CheckRow(ctx, config, "rumor", "FenceYard");

		string ids = string.Empty;
		foreach (LF_ActivityDef def : config.m_aActivities)
		{
			if (!ids.IsEmpty())
				ids += ",";

			ids += def.m_sId;
		}

		ctx.EqualStr("mining,postal,lumber,fishing,apples,police,medic,crew,truckcheck,perkpick,rumor,crewjob,barnlease,southoutpost,pilotlicense,reserverota,turfpole,supplyboard,towcall", ids, "the four starters follow the seven earning activities, then the four rows past hour 10 (#5241) and the four past hour 25 (#5738)");

		CheckGates(ctx, config);
		CheckLateRows(ctx, config);
	}

	//------------------------------------------------------------------------------------------------
	//! #5241: past hour 10 F2 offers four more rows, each with a person to ask: the crew job at the fuel station
	//! (no police needed, crew of 2, D5), the barn lease ($300 a real day from the fund, D4), the south outpost
	//! (smuggled goods, nothing above a pistol, D11) and the pilot license ($750, written sheet plus check flight, D7).
	//! Same "past hour 10" gate as the perk pick: a trade at level 10. A new civilian sees none of them.
	protected void CheckLateRows(LF_TestContext ctx, LF_ActivityConfig config)
	{
		array<string> ids = {"crewjob", "barnlease", "southoutpost", "pilotlicense"};
		array<string> kinds = {"FuelTill", "StillBarn", LF_Outpost.PLACE_KIND, "Townsfolk"};
		LF_TestGateFacts fresh = new LF_TestGateFacts();
		LF_TestGateFacts miner = new LF_TestGateFacts();
		miner.m_mLevels.Set("MINER", 10);
		LF_TestGateFacts nine = new LF_TestGateFacts();
		nine.m_mLevels.Set("MINER", 9);

		foreach (int i, string id : ids)
		{
			LF_ActivityDef def;
			if (!RedProof())
				def = config.Find(id);

			ctx.NotNull(def, "the pack lists the late row: " + id);
			if (!def)
				continue;

			ctx.EqualStr(string.Empty, LF_ActivityConfig.Problem(def), "the late row stands: " + id);
			ctx.EqualStr(kinds[i], def.m_sPlaceKind, "the late row's distance is to its place: " + id);
			ctx.True(def.StepCount() > 0, "the late row has a step: " + id);
			if (def.StepCount() > 0)
			{
				ctx.EqualStr(kinds[i], def.m_aSteps[0].m_sTargetKind, "Guide me points at the person or place: " + id);
				string note = WidgetManager.Translate(def.m_aSteps[0].m_sNoteKey);
				ctx.True(!note.IsEmpty() && note != def.m_aSteps[0].m_sNoteKey, "the step note is in the string table: " + id);
				string title = WidgetManager.Translate(def.m_aSteps[0].m_sTitleKey);
				ctx.True(!title.IsEmpty() && title != def.m_aSteps[0].m_sTitleKey, "the step title is in the string table: " + id);
			}

			string name = WidgetManager.Translate(def.m_sNameKey);
			ctx.True(!name.IsEmpty() && name != def.m_sNameKey, "the name is in the string table: " + id);
			string pitch = WidgetManager.Translate(def.m_sPitchKey);
			ctx.True(!pitch.IsEmpty() && pitch != def.m_sPitchKey, "the pitch is in the string table: " + id);
			ctx.False(pitch.Contains("colour") || pitch.Contains("licence"), "the pitch is US English: " + id);

			ctx.EqualStr("trade", LF_ActivityRules.Gate(def, fresh), "a new civilian does not see the late row: " + id);
			ctx.EqualStr("trade", LF_ActivityRules.Gate(def, nine), "a level-9 trade is not past hour 10: " + id);
			ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(def, miner), "a level-10 trade is past hour 10: " + id);
		}

		LF_ActivityDef crewjob;
		LF_ActivityDef barn;
		LF_ActivityDef pilot;
		LF_ActivityDef south;
		if (!RedProof())
		{
			crewjob = config.Find("crewjob");
			barn = config.Find("barnlease");
			pilot = config.Find("pilotlicense");
			south = config.Find("southoutpost");
		}

		// The south outpost row points at the outpost's own place: the LF_OutpostComponent on the camp registers
		// kind "outpost" id "south" (Place_outpost-south_camp.layer). A trader id nobody registers ("marcel") left the F2
		// distance blank on the island; validate-activity-places reads the layers for the same thing.
		ctx.NotNull(south, "south outpost row for the place check");
		if (south)
		{
			ctx.EqualStr(LF_Outpost.PLACE_KIND, south.m_sPlaceKind, "the south outpost row's distance is to the outpost place");
			ctx.EqualStr("south", south.m_sPlaceId, "on the outpost id the south camp registers");
			ctx.EqualStr("south", south.m_aSteps[0].m_sTargetId, "Guide me points at the same outpost id");

			// Resolve it as F2 does: a stand-in registered under the row's own kind and id (what LF_Outpost.Register does for
			// the camp's component), found through the row. A row naming a place nobody registers shows no distance.
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = vector.Zero;
			IEntity camp = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
			ctx.NotNull(camp, "the stand-in outpost spawns");
			if (camp)
			{
				float before = LF_ActivityTargets.DistanceTo(south.m_sPlaceKind, south.m_sPlaceId, "0 0 30");
				LF_Places.Register(south.m_sPlaceKind, south.m_sPlaceId, camp);
				float after = LF_ActivityTargets.DistanceTo(south.m_sPlaceKind, south.m_sPlaceId, "0 0 30");
				LF_Places.Unregister(south.m_sPlaceKind, south.m_sPlaceId);
				SCR_EntityHelper.DeleteEntityAndChildren(camp);
				ctx.True(before < 0, "no outpost placed: the row shows no distance");
				ctx.True(after > 29 && after < 31, "the placed outpost answers the row: its distance shows (30 m)");
			}
		}

		// The crew job sits on its crime rung (tools\cli economy "Fuel crew till (rung 1b)", band $800 to $1100): above
		// the $600 top of the mid civilian rung, above a cop's $450.
		ctx.NotNull(crewjob, "crew job row for the pay check");
		if (crewjob)
			ctx.True(crewjob.m_iPayPerHour >= 800 && crewjob.m_iPayPerHour <= 1100, "the crew job shows its pay on the crime rung: " + crewjob.m_iPayPerHour);

		// The lease and the license are costs, not wages: no hourly figure on the row.
		ctx.NotNull(barn, "barn row for the pay check");
		if (barn)
			ctx.Equal(0, barn.m_iPayPerHour, "the barn lease is a cost, not a wage");

		ctx.NotNull(pilot, "pilot row for the pay check");
		if (pilot)
		{
			ctx.Equal(0, pilot.m_iPayPerHour, "the pilot license is a cost, not a wage");
			ctx.Equal(LF_EActivityCheck.LICENCE, pilot.m_aSteps[0].m_eCheck, "the pilot row finishes when the license is held");
			ctx.EqualStr("PILOT", pilot.m_aSteps[0].m_sCheckParam, "on the pilot license");
			ctx.EqualStr("flight_instructor", pilot.m_sPlaceId, "the person to ask is the flight instructor");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! #4771: the pack rows carry their gates and finish on the real event. A new civilian sees only the crew
	//! row; Hauling 5 or a van opens the truck check; any trade at level 10 opens the perk pick; a criminal
	//! record opens the rumor.
	protected void CheckGates(LF_TestContext ctx, LF_ActivityConfig config)
	{
		LF_ActivityDef crew = config.Find("crew");
		LF_ActivityDef truck = config.Find("truckcheck");
		LF_ActivityDef perk = config.Find("perkpick");
		LF_ActivityDef rumor = config.Find("rumor");
		if (!crew || !truck || !perk || !rumor)
			return;

		LF_TestGateFacts fresh = new LF_TestGateFacts();
		ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(crew, fresh), "a new civilian sees the crew row");
		ctx.EqualStr("trade", LF_ActivityRules.Gate(truck, fresh), "a new civilian does not see the truck check");
		ctx.EqualStr("trade", LF_ActivityRules.Gate(perk, fresh), "a new civilian does not see the perk pick");
		ctx.EqualStr("record", LF_ActivityRules.Gate(rumor, fresh), "a new civilian does not see the rumor");

		LF_TestGateFacts miner = new LF_TestGateFacts();
		miner.m_mLevels.Set("MINER", 10);
		ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(perk, miner), "a level-10 miner sees the perk pick");
		ctx.EqualStr("trade", LF_ActivityRules.Gate(truck, miner), "a level-10 miner has no Hauling 5 or van for the truck check");

		LF_TestGateFacts hauler = new LF_TestGateFacts();
		hauler.m_mLevels.Set("DELIVERY", 5);
		ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(truck, hauler), "Hauling 5 sees the truck check");
		LF_TestGateFacts owner = new LF_TestGateFacts();
		owner.m_sOwnedClass = "van";
		ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(truck, owner), "a van owner sees the truck check");

		LF_TestGateFacts crook = new LF_TestGateFacts();
		crook.m_bRecord = true;
		ctx.EqualStr(string.Empty, LF_ActivityRules.Gate(rumor, crook), "a criminal record sees the rumor");

		ctx.Equal(LF_EActivityCheck.CREW, crew.m_aSteps[0].m_eCheck, "the crew row finishes when a crew is founded");
		ctx.Equal(LF_EActivityCheck.FLAG, truck.m_aSteps[0].m_eCheck, "the truck check row finishes when the check is passed");
		ctx.EqualStr(LF_DrivingCheck.LICENCE_FLAG, truck.m_aSteps[0].m_sCheckParam, "on the truck licence flag");
		ctx.Equal(LF_EActivityCheck.PERK, perk.m_aSteps[0].m_eCheck, "the perk row finishes when a perk is picked");
		ctx.Equal(LF_EActivityCheck.ARRIVE, rumor.m_aSteps[0].m_eCheck, "the rumor row still finishes on arrival (no fence event yet)");
	}
}
