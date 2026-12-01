// red-proof (#5737): observed 2026-12-01 `tools/cli test --no-build --only LF_Test_HarnessCheckpoint` on the unfixed verb (no UH1H name, MAX_HOUR 25): the hour-25 apply failed one part and no helicopter read back. RedProof() skips the apply, so every read-back fails (`--red`).
//! #5737, pack leg: the 0.5.0 checkpoint files hour-25, hour-30 and hour-35 each apply to a fresh character with no part
//! failed (against the pack's real jobs table, ranks and hangar row) and read back the crew fund, underworld tier 3, the
//! pilot licence, lieutenant on the account and one civil UH-1H, which a later hour does not duplicate.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronCheckpointLate : LF_Test
{
	static const string UID = "test-checkpoint-late";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/checkpoint-late-hours";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		LF_OrganizationManager.Reset();
		array<ref LF_VehicleRecord> vehiclesBefore = LF_VehicleOwnership.ExportAll();
		LF_Progression.Forget(UID);
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(UID);
		LF_PlayerCharacter persona = LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", "Late", "Point", 30);
		account.AddCharacter(persona, true);

		array<int> hours = {25, 30, 35};
		array<int> funds = {8000, 14000, 22000};
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(character);
		for (int i = 0; i < hours.Count(); i++)
		{
			int hour = hours[i];
			string json = LF_Checkpoint.ReadHour(hour);
			ctx.True(!json.IsEmpty(), "agent-box/checkpoints/hour-" + hour + ".json is mirrored into the test profile");
			if (json.IsEmpty())
				continue;

			// RedProof(): the checkpoint is not applied, so every read-back below fails.
			int failed = -2;
			if (!RedProof())
				failed = LF_Checkpoint.ApplyUnchecked(UID, character, json);

			ctx.Equal(0, failed, "the hour-" + hour + " file applies with no part failed");
			LF_Organization gang = LF_OrganizationManager.GetByCharacter(persona.GetId());
			ctx.NotNull(gang, "the character leads a gang at hour " + hour);
			if (gang)
				ctx.Equal(funds[i], gang.GetFund(), "the hour-" + hour + " fund is exact");

			ctx.Equal(3, LF_Reputation.Tier(UID, "UNDERWORLD"), "underworld standing is tier 3 at hour " + hour);
			ctx.EqualStr("LF-Rank_Lieutenant", LF_PoliceRanks.TitleKey(account.GetPoliceRank()), "the police rank is lieutenant at hour " + hour);
			if (licences)
				ctx.True(licences.HasLicense(LF_ELicenseType.PILOT), "the pilot licence is held at hour " + hour);

			int helis;
			foreach (LF_VehicleRecord parked : LF_VehicleOwnership.StoredFor(UID, true))
			{
				if (parked.m_sPrefab.Contains("UH1H"))
					helis++;
			}

			ctx.Equal(1, helis, "one helicopter is parked at hour " + hour + " (a later hour adds no second)");
		}

		foreach (LF_VehicleRecord record : LF_VehicleOwnership.StoredFor(UID, true))
			LF_LicensePlateRegistry.Release(record.m_sPlate);

		LF_VehicleOwnership.ApplyAll(vehiclesBefore);
		LF_OrganizationManager.Reset();
		account.RemoveCharacter(persona);
		LF_DebugMoneyTopUp.ReleaseCash(UID);
		LF_Progression.Forget(UID);
		LF_TestCharacterFixture.Delete(character);
	}
}
