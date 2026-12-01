// red-proof: #5663. Written before the code: the first run failed to compile (no LF_PrisonWork, no LF_PrisonWorkRules). RedProof() skips the transfer, so the prisoner stays at the station cell and every shift is refused (NOT_PRISONER), failing the minute-off and cap checks. RED-OK 2026-12-01 `test --no-build --red LF_Test_PrisonWorkStations`: RED PROOF OK (e.g. "twelve shifts take 720 seconds off" expected 1080, got 1800); green with --only.

//! #5663 (DT-10): the laundry, kitchen and workshop each take one minute off a Correctional Center term per
//! shift, up to 40% of it (the custody tier's cap), and a station-cell prisoner cannot use them. Needs the
//! placed cell origin for the arrest, like jail/work.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonWorkStations : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jail/prison-work-stations";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string officerUid = "prison-work-officer";
		string prisonerUid = "prison-work-prisoner";
		string cellUid = "prison-work-cell";

		LF_Jail.Configure(600, 1800, 1, 5);
		LF_Jail.SetCellOrigin("48 0 64");
		LF_Custody.ResetStatics();
		LF_PrisonWork.ResetStatics();
		LF_JailWork.ResetStatics();
		ctx.True(LF_Custody.EnsureSubscribed(), "the custody store listens for bookings");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(prisonerUid);
		prisoner.SetWantedLevel(3);
		LF_PlayerAccount cellPrisoner = LF_PlayerAccountManager.GetOrCreate(cellUid);
		cellPrisoner.SetWantedLevel(1);

		// A 30 minute sentence waits for a transfer; a 10 minute one is the station cell.
		ctx.True(LF_Jail.Arrest(officerUid, prisonerUid, null), "the arrest starts the long sentence");
		ctx.True(LF_Jail.Arrest(officerUid, cellUid, null), "the arrest starts the short sentence");
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(cellUid), "the short sentence is the station cell");

		// Not at the Correctional Center yet: a prisoner waiting for the van cannot work a station.
		ctx.Equal(LF_EPrisonWorkCheck.NOT_PRISONER, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_LAUNDRY, 30, 100), "a prisoner still waiting for the transfer is refused");

		// RedProof(): the transfer is skipped, so the prisoner never reaches the prison tier (`--red`).
		if (!RedProof())
			ctx.True(LF_Custody.StartTransfer(prisonerUid), "the officer starts the transfer");

		ctx.EqualFloat(1800, LF_Jail.GetRemaining(prisonerUid), 0.01, "the prison term is 30 minutes");

		// A cell prisoner cannot use the stations and loses nothing, gains nothing.
		float cellBefore = LF_Jail.GetRemaining(cellUid);
		ctx.Equal(LF_EPrisonWorkCheck.NOT_PRISONER, LF_PrisonWork.Complete(cellUid, LF_PrisonWorkRules.STATION_KITCHEN, 30, 100), "a station-cell prisoner cannot work the kitchen");
		ctx.EqualFloat(cellBefore, LF_Jail.GetRemaining(cellUid), 0.01, "a refused cell prisoner's sentence is unchanged");

		// One shift at each station takes exactly one minute off.
		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_LAUNDRY, 30, 100), "a laundry shift is accepted");
		ctx.EqualFloat(1740, LF_Jail.GetRemaining(prisonerUid), 0.01, "the laundry takes one minute off");
		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_KITCHEN, 30, 100), "a kitchen shift is accepted");
		ctx.EqualFloat(1680, LF_Jail.GetRemaining(prisonerUid), 0.01, "the kitchen takes one minute off");
		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_WORKSHOP, 30, 100), "a workshop shift is accepted");
		ctx.EqualFloat(1620, LF_Jail.GetRemaining(prisonerUid), 0.01, "the workshop takes one minute off");

		// The same station inside its cooldown, an unknown station and a working prisoner are refused.
		ctx.Equal(LF_EPrisonWorkCheck.COOLDOWN, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_LAUNDRY, 30, 110), "a second laundry shift inside the cooldown is refused");
		ctx.Equal(LF_EPrisonWorkCheck.BAD_STATION, LF_PrisonWork.Complete(prisonerUid, "yard", 30, 500), "an unknown station is refused");
		ctx.Equal(LF_EPrisonWorkCheck.BUSY, LF_PrisonWorkRules.Check(true, true, true, true, true, -1, 10, 30), "a prisoner already on a shift is refused");
		ctx.EqualFloat(1620, LF_Jail.GetRemaining(prisonerUid), 0.01, "refusals take nothing off");

		// Nine more shifts bring the total to 720 s, 40% of the 1800 s term.
		array<string> stations = {LF_PrisonWorkRules.STATION_LAUNDRY, LF_PrisonWorkRules.STATION_KITCHEN, LF_PrisonWorkRules.STATION_WORKSHOP};
		int accepted = 0;
		for (int i = 0; i < 9; i++)
		{
			if (LF_PrisonWork.Complete(prisonerUid, stations[i % 3], 30, 200 + i * 100) == LF_EPrisonWorkCheck.OK)
				accepted++;
		}

		ctx.Equal(9, accepted, "nine more shifts fit under the cap");
		ctx.EqualFloat(1080, LF_Jail.GetRemaining(prisonerUid), 0.01, "twelve shifts take 720 seconds off, 40% of the term");

		// The cap holds.
		ctx.Equal(LF_EPrisonWorkCheck.CAP_REACHED, LF_PrisonWork.Complete(prisonerUid, LF_PrisonWorkRules.STATION_LAUNDRY, 30, 5000), "a shift past the 40% cap is refused");
		ctx.EqualFloat(1080, LF_Jail.GetRemaining(prisonerUid), 0.01, "the cap leaves the rest of the term alone");

		// The pure rules.
		ctx.True(LF_PrisonWorkRules.IsStation("workshop"), "the workshop is a station");
		ctx.False(LF_PrisonWorkRules.IsStation("scrub"), "the cell's scrub job is not a prison station");
		ctx.Equal(LF_EPrisonWorkCheck.NOT_PRISONER, LF_PrisonWorkRules.Check(false, true, false, true, true, -1, 10, 30), "off the prison tier is refused");
		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWorkRules.Check(true, true, false, true, true, 100, 130, 30), "a station whose cooldown just ended is ready");

		LF_Custody.ResetStatics();
		LF_PrisonWork.ResetStatics();
		LF_Jail.SyncPlacedCell();
	}
}
