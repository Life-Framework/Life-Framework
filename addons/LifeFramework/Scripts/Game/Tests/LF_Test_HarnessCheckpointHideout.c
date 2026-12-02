// red-proof: observed 2026-11-30 `tools/cli test --no-build --only LF_Test_HarnessCheckpointHideout` before the verb read `hideout`: FAIL "hour 15: the gang holds one hideout (expected 1, got 0)". Green with ApplyHideout.
//! The hour-15 and hour-20 checkpoints hold the still barn (#5239): applying agent-box/checkpoints/hour-15.json
//! leaves the character's gang the holder of exactly one hideout, the file's `hideout` place id, with its rent
//! paid for today (no unpaid days) and the fund at the file's figure. Hour 20 keeps the one lease. DebugWorld
//! has no still barn, so the annex hideout door is marked as that base site for the run and unmarked after.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessCheckpointHideout : LF_Test
{
	static const string UID = "test-checkpoint-hideout";
	static const string STILL_BARN = "still_barn";

	override string GetName()
	{
		return "harness/checkpoint-hideout";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		array<ref LF_HideoutRentRow> rentBefore = LF_HideoutRent.ExportAll();
		array<ref LF_VehicleRecord> vehiclesBefore = LF_VehicleOwnership.ExportAll();

		IEntity door = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.HIDEOUT_DOOR);
		ctx.NotNull(door, LF_TestAnnex.HIDEOUT_DOOR + " is placed");
		bool marked = false;
		if (door && !LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, STILL_BARN))
			marked = LF_Hideout.MarkBaseDoor(STILL_BARN, door, LF_EHideoutPerk.PRESS);

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (door && character)
			RunHours(ctx, character);

		LF_TestCharacterFixture.Delete(character);
		foreach (LF_VehicleRecord record : LF_VehicleOwnership.StoredFor(UID))
		{
			if (record)
				LF_LicensePlateRegistry.Release(record.m_sPlate);
		}

		LF_VehicleOwnership.ApplyAll(vehiclesBefore);
		LF_Hideout.Reset();
		kept.Restore();
		LF_HideoutRent.ApplyAll(rentBefore);
		if (marked)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, STILL_BARN);

		LF_DebugMoneyTopUp.ReleaseCash(UID);
		LF_Progression.Forget(UID);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunHours(LF_TestContext ctx, IEntity character)
	{
		string json = LF_Checkpoint.ReadHour(15);
		ctx.True(!json.IsEmpty(), "agent-box/checkpoints/hour-15.json is mirrored into the test profile");
		if (json.IsEmpty())
			return;

		LF_OrganizationManager.Reset();
		LF_Hideout.Reset();
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(UID);
		LF_PlayerCharacter persona = LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", "Barn", "Lease", 30);
		account.AddCharacter(persona, true);
		string characterId = persona.GetId();

		int before = System.GetUnixTime();
		LF_Checkpoint.ApplyUnchecked(UID, character, json);

		LF_Organization gang = LF_OrganizationManager.GetByCharacter(characterId);
		ctx.NotNull(gang, "the hour-15 character leads a gang");
		if (gang)
		{
			CheckLease(ctx, gang, before, "hour 15");
			ctx.Equal(2400, gang.GetFund(), "the lease leaves the fund at the hour-15 figure");
		}

		// Hour 20 and a second apply keep the one lease, paid for today; nothing is leased twice.
		string json20 = LF_Checkpoint.ReadHour(20);
		ctx.True(!json20.IsEmpty(), "agent-box/checkpoints/hour-20.json is mirrored into the test profile");
		if (gang && !json20.IsEmpty())
		{
			ctx.Equal(0, LF_Checkpoint.ApplyUnchecked(UID, character, json20), "the hour-20 file applies with no part failed");
			CheckLease(ctx, gang, before, "hour 20");
			ctx.Equal(4800, gang.GetFund(), "the hour-20 fund is exact after the lease");
		}

		LF_OrganizationManager.Reset();
		account.RemoveCharacter(persona);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckLease(LF_TestContext ctx, notnull LF_Organization gang, int before, string hour)
	{
		array<string> sites = LF_HideoutRegistry.SitesOf(gang.GetId());
		ctx.Equal(1, sites.Count(), hour + ": the gang holds one hideout");
		ctx.EqualStr(gang.GetId(), LF_HideoutRegistry.HolderOf(STILL_BARN), hour + ": the gang holds the still barn");
		ctx.True(LF_HideoutRegistry.HasPerk(gang.GetId(), LF_EHideoutPerk.PRESS), hour + ": the gang has the press");

		LF_HideoutRentState rent = LF_HideoutRent.Find(STILL_BARN);
		ctx.NotNull(rent, hour + ": the still barn has a rent row");
		if (!rent)
			return;

		ctx.EqualStr(gang.GetId(), rent.m_sOrgId, hour + ": the gang pays the rent");
		ctx.Equal(0, rent.m_iUnpaidDays, hour + ": no unpaid days");
		ctx.True(rent.m_iPaidUntil >= before + LF_HideoutRent.DAY_SECONDS, hour + ": the rent is paid for today");
	}
}
