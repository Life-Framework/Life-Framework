// red-proof: observed 2026-11-24 `tools/cli test --no-build --red LF_Test_HarnessCheckpoint`: RED PROOF OK (the apply skipped, so cash, bank, levels, licence and underworld tier read back unchanged). Green with `--only`.
// red-proof (#5237): observed 2026-11-29 `tools/cli test --no-build --red LF_Test_HarnessCheckpoint`: RED PROOF OK (hour 15 not applied, so no gang, fund, vehicle or tier 2 reads back). Green with `--only`.
//! The harness checkpoint (#4825): `checkpoint 7` puts a fresh character at hour 7 of the 10-hour arc. This test
//! applies agent-box/checkpoints/hour-7.json (the runner mirrors it to $profile:LifeFramework/checkpoints/) to a
//! fixture character and reads back cash, bank, the MINER, DELIVERY (hauling) and SMELTING levels, the driving licence and the
//! underworld tier through the public accessors; the gated entry refuses outside a harness build.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessCheckpoint : LF_Test
{
	static const string UID = "test-checkpoint-hour7";

	override string GetName()
	{
		return "harness/checkpoint-hour-7";
	}

	//------------------------------------------------------------------------------------------------
	//! A jobs table with the trades the hour-7 file names: levels 2 to 10 at 100 xp steps of growing size.
	protected static LF_JobsConfig MakeConfig()
	{
		LF_JobsConfig config = new LF_JobsConfig();
		array<int> steps = {100, 300, 600, 1000, 1500, 2100, 2800, 3600, 4500};
		config.m_aTracks = {};
		config.m_aTracks.Insert(LF_JobTrackDef.Make("MINER", steps));
		config.m_aTracks.Insert(LF_JobTrackDef.Make("DELIVERY", steps));
		config.m_aTracks.Insert(LF_JobTrackDef.Make("FARMER", steps));
		config.m_aTracks.Insert(LF_JobTrackDef.Make("SMELTING", steps));
		config.m_aXpAwards = {};
		config.m_aLicenceGates = {};
		return config;
	}

	//------------------------------------------------------------------------------------------------
	//! Hour 15 (#5237): the character leads a gang whose fund is the file's, the garage holds the file's
	//! vehicle, and standing and licences match. A second apply adds no second vehicle. Read back through
	//! public accessors only; the gang, the vehicle and the account are removed afterwards.
	protected void RunGangHour(LF_TestContext ctx, IEntity character)
	{
		string json = LF_Checkpoint.ReadHour(15);
		ctx.True(!json.IsEmpty(), "agent-box/checkpoints/hour-15.json is mirrored into the test profile");
		if (json.IsEmpty())
			return;

		LF_OrganizationManager.Reset();
		array<ref LF_VehicleRecord> vehiclesBefore = LF_VehicleOwnership.ExportAll();
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(UID);
		LF_PlayerCharacter persona = LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", "Check", "Point", 30);
		account.AddCharacter(persona, true);
		string characterId = persona.GetId();
		ctx.True(!characterId.IsEmpty(), "the test persona has a character id");

		// RedProof(): the checkpoint is not applied, so the gang, fund and vehicle read back empty.
		int failed = -2;
		if (!RedProof())
			failed = LF_Checkpoint.ApplyUnchecked(UID, character, json);

		ctx.Equal(0, failed, "the hour-15 file applies with no part failed");
		LF_Organization gang = LF_OrganizationManager.GetByCharacter(characterId);
		ctx.NotNull(gang, "the character belongs to a gang");
		if (gang)
		{
			ctx.EqualStr(LF_OrganizationManager.RANK_FOUNDER, gang.GetRankId(characterId), "the character leads the gang");
			ctx.EqualStr("Everon Crew", gang.GetName(), "the gang has the file's name");
			ctx.Equal(2400, gang.GetFund(), "the gang fund is the hour-15 figure");
		}

		array<ref LF_VehicleRecord> stored = LF_VehicleOwnership.StoredFor(UID);
		ctx.Equal(1, stored.Count(), "the garage holds one vehicle");
		if (stored.Count() == 1)
			ctx.EqualStr(LF_VehicleCatalog.UAZ452, stored.Get(0).m_sPrefab, "the vehicle is the hour-15 pickup");

		ctx.Equal(450, LF_Reputation.Points(UID, "UNDERWORLD"), "underworld standing is the hour-15 figure");
		ctx.Equal(2, LF_Reputation.Tier(UID, "UNDERWORLD"), "underworld standing is tier 2");
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(character);
		if (licences)
			ctx.True(licences.HasLicense(LF_ELicenseType.DRIVING_LICENCE), "the driving licence is held at hour 15");

		// Exact, not additive: a second apply keeps one gang, one vehicle and the same fund.
		if (!RedProof())
		{
			if (gang)
				gang.SetFund(7);
			LF_Checkpoint.ApplyUnchecked(UID, character, json);
		}

		ctx.Equal(1, LF_VehicleOwnership.StoredFor(UID).Count(), "a second apply adds no second vehicle");
		if (gang)
			ctx.Equal(2400, gang.GetFund(), "a second apply sets the fund exactly");

		// Hour 20: the same gang with the bigger fund, a van beside the pickup, the truck licence.
		string json20 = LF_Checkpoint.ReadHour(20);
		ctx.True(!json20.IsEmpty(), "agent-box/checkpoints/hour-20.json is mirrored into the test profile");
		if (!json20.IsEmpty() && !RedProof())
		{
			ctx.Equal(0, LF_Checkpoint.ApplyUnchecked(UID, character, json20), "the hour-20 file applies with no part failed");
			if (gang)
				ctx.Equal(4800, gang.GetFund(), "the hour-20 fund is exact");

			ctx.Equal(2, LF_VehicleOwnership.StoredFor(UID).Count(), "the van joins the pickup in the garage");
			ctx.True(LF_DrivingCheck.HoldsTruckLicence(UID), "the truck licence is held at hour 20");
		}

		// A file naming a gang but no fund logs and skips that field; the rest still applies.
		string noFund = "{\"cash\": 123, \"gang\": \"Everon Crew\"}";
		ctx.Equal(0, LF_Checkpoint.ApplyUnchecked(UID, character, noFund), "a missing fund is skipped, not failed");
		ctx.Equal(123, LF_MoneyUtils.GetCash(character), "the rest of the file still applied");

		foreach (LF_VehicleRecord record : LF_VehicleOwnership.StoredFor(UID))
			LF_LicensePlateRegistry.Release(record.m_sPlate);

		LF_VehicleOwnership.ApplyAll(vehiclesBefore);
		LF_OrganizationManager.Reset();
		account.RemoveCharacter(persona);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string json = LF_Checkpoint.ReadHour(7);
		ctx.True(!json.IsEmpty(), "agent-box/checkpoints/hour-7.json is mirrored into the test profile");
		if (json.IsEmpty())
			return;

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		LF_JobsConfig.UseForTest(MakeConfig());
		LF_Progression.Forget(UID);

		int cashBefore = LF_MoneyUtils.GetCash(character);
		// Outside a harness build the gated entry refuses (the suite is built without LF_HARNESS) and changes nothing.
		if (!LF_DevGate.HarnessBuild())
		{
			ctx.Equal(-1, LF_Checkpoint.Apply(UID, character, json), "a build without LF_HARNESS refuses the checkpoint");
			ctx.Equal(cashBefore, LF_MoneyUtils.GetCash(character), "the refusal left the cash alone");
		}

		// RedProof(): the checkpoint is not applied, so every read-back below fails (`--red`).
		int failed = -2;
		if (!RedProof())
			failed = LF_Checkpoint.ApplyUnchecked(UID, character, json);

		ctx.Equal(0, failed, "the hour-7 file applies with no part failed");
		ctx.Equal(300, LF_MoneyUtils.GetCash(character), "cash is the hour-7 amount");
		LF_BankAccount bank = LF_ATMManager.GetOrCreate(UID);
		ctx.NotNull(bank, "the character has a bank account");
		if (bank)
			ctx.Equal(6200, bank.GetBalance(), "the bank holds the hour-7 amount");

		ctx.Equal(10, LF_JobLevels.LevelOf(UID, "MINER"), "MINER is level 10");
		ctx.Equal(10, LF_JobLevels.LevelOf(UID, "DELIVERY"), "DELIVERY is level 10");
		ctx.Equal(4, LF_JobLevels.LevelOf(UID, "SMELTING"), "SMELTING is level 4 (the iron smelter has been fed since hour 5, #4856)");
		ctx.Equal(3, LF_JobLevels.LevelOf(UID, "FARMER"), "FARMER is level 3");
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(character);
		ctx.NotNull(licences, "the character carries a licence manager");
		if (licences)
		{
			ctx.True(licences.HasLicense(LF_ELicenseType.DRIVING_LICENCE), "the driving licence is held");
			ctx.True(licences.HasLicense(LF_ELicenseType.MINER_IRON), "the iron mining licence is held");
		}

		ctx.Equal(100, LF_Reputation.Points(UID, "UNDERWORLD"), "underworld standing is 100 points");
		ctx.Equal(1, LF_Reputation.Tier(UID, "UNDERWORLD"), "underworld standing is tier 1");

		// A second apply is exact, not additive: the same state, down or up.
		if (!RedProof())
		{
			LF_MoneyUtils.AddCash(character, 55, "test");
			LF_Checkpoint.ApplyUnchecked(UID, character, json);
		}

		ctx.Equal(300, LF_MoneyUtils.GetCash(character), "a second apply leaves exactly the hour-7 cash");

		// A broken file and a missing character change nothing and never abort.
		ctx.Equal(-1, LF_Checkpoint.ApplyUnchecked(UID, character, "{not json"), "a file that is not JSON is refused");
		ctx.Equal(-1, LF_Checkpoint.ApplyUnchecked(UID, null, json), "no character is refused");
		ctx.Equal(300, LF_MoneyUtils.GetCash(character), "the refusals left the cash alone");
		ctx.True(LF_Checkpoint.ReadHour(21).IsEmpty(), "an hour past 20 reads nothing");

		RunGangHour(ctx, character);

		LF_DebugMoneyTopUp.ReleaseCash(UID);
		LF_Progression.Forget(UID);
		LF_JobsConfig.Reload();
		LF_TestCharacterFixture.Delete(character);
	}
}
