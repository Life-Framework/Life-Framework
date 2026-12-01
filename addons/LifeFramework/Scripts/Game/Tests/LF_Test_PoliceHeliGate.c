// red-proof: RedProof() skips granting the pilot license, so `a lieutenant with the license draws the helicopter` and every line after it fails (`tools\cli test --no-build --red LF_Test_PoliceHeliGate`).
//! #5734 (RF-6): at the hangar pad an officer draws the police helicopter only with the rank the table names
//! AND the pilot license. Off duty, below the rank (the refusal names the rank) and without the license
//! (the refusal names the license) are each refused with their own reason; the force has one helicopter, so a
//! second officer is refused while it is out; and it goes back to the hangar when its officer's duty ends,
//! after which the next officer draws it. The core names no helicopter, so the test installs its own table
//! (the vanilla UH-1H at the second rung of the ladder); the pack's table is tested in `everon/police-heli`.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PoliceHeliGate : LF_Test
{
	protected static const ResourceName HELI = "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";
	protected static const string OFFICER = "police-heli-gate-officer";
	protected static const string SECOND = "police-heli-gate-second";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/heli-gate";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PoliceRank> ranks = {};
		LF_PoliceConfig.Ranks(ranks);
		ctx.True(ranks.Count() >= 2, "the ladder has the two rungs the helicopter gate test needs");
		if (ranks.Count() < 2)
			return;

		LF_PoliceHeli.ResetStatics();
		LF_PoliceHeli.UseConfigForTest(HELI, ranks[1].m_sId);
		ctx.Equal(1, LF_PoliceHeli.NeededRank(), "the helicopter is for the second rung");

		IEntity officer = LF_TestCharacterFixture.Spawn(ctx);
		if (!officer)
		{
			LF_PoliceHeli.ResetStatics();
			return;
		}

		IEntity hangar = LF_Utils.SpawnEntityPrefab(LF_Test_HangarPad.PAD_PREFAB, officer.GetOrigin() + "2 0 0");
		ctx.NotNull(hangar, "the hangar prop spawns");
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(OFFICER);
		LF_PlayerAccount second = LF_PlayerAccountManager.GetOrCreate(SECOND);
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(officer);
		ctx.NotNull(licences, "the test character has a licence manager");
		if (hangar && account && second && licences)
			RunGate(ctx, officer, hangar, account, second, licences);

		LF_TestCharacterFixture.Delete(LF_PoliceHeli.Current());
		LF_TestCharacterFixture.Delete(hangar);
		LF_TestCharacterFixture.Delete(officer);
		OffDuty(account);
		OffDuty(second);
		LF_PoliceHeli.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunGate(LF_TestContext ctx, IEntity officer, IEntity hangar, LF_PlayerAccount account, LF_PlayerAccount second, LF_LicenseManagerComponent licences)
	{
		string refusal;
		string arg;
		account.SetFaction(LF_Faction.POLICE);
		account.SetPoliceRank(1);
		account.SetOnDuty(false);
		ctx.True(LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg) == null, "an officer off duty draws no helicopter");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_OFF_DUTY, refusal, "off duty, the refusal says to clock in");

		// Below the rank, no license (the fixture body starts with none): the rank is named first.
		account.SetOnDuty(true);
		account.SetPoliceRank(0);
		ctx.True(LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg) == null, "an officer below the rank draws no helicopter");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_NEEDS_RANK, refusal, "below the rank, the refusal says the rank");
		ctx.EqualStr("#" + LF_PoliceRanks.TitleKey(1), arg, "the refusal names the rank the helicopter needs");
		ctx.True(LF_PoliceHeli.Current() == null, "a refused draw leaves no helicopter out");

		// The rank without the license: refused naming the license.
		account.SetPoliceRank(1);
		ctx.True(LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg) == null, "the rank without the pilot license draws no helicopter");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_NEEDS_PILOT, refusal, "without the license, the refusal says the license");
		ctx.True(LF_PoliceHeli.Current() == null, "a refusal for the license leaves no helicopter out");

		// The license without the rank: still the rank.
		if (!RedProof())
			licences.UnlockLicense(LF_ELicenseType.PILOT, true);

		account.SetPoliceRank(0);
		ctx.True(LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg) == null, "a pilot below the rank draws no helicopter");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_NEEDS_RANK, refusal, "a pilot below the rank is told the rank");

		// Both: the helicopter stands on the pad as a service vehicle.
		account.SetPoliceRank(1);
		IEntity heli = LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg);
		ctx.NotNull(heli, "a lieutenant with the license draws the helicopter");
		if (!heli)
			return;

		ctx.EqualStr("", refusal, "a draw has no refusal");
		ctx.True(LF_Utils.SamePrefab(heli.GetPrefabData().GetPrefabName(), HELI), "the helicopter on the pad is the table's");
		ctx.True(LF_PoliceHeli.Current() == heli, "the force remembers the helicopter that is out");
		ctx.EqualStr(OFFICER, LF_PoliceHeli.OwnerUid(), "the officer who drew it is on record");
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(heli);
		if (vehicleLock)
			ctx.True(vehicleLock.IsServiceVehicle() && !vehicleLock.IsVehicleLocked(), "the helicopter is an open service vehicle");

		// One at a time: neither the same officer nor a second one draws another while it is out.
		ctx.True(LF_PoliceHeli.Draw(OFFICER, officer, hangar, refusal, arg) == null, "the same officer draws no second helicopter");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_OUT, refusal, "the refusal says the helicopter is out");
		second.SetFaction(LF_Faction.POLICE);
		second.SetPoliceRank(1);
		second.SetOnDuty(true);
		ctx.True(LF_PoliceHeli.Draw(SECOND, officer, hangar, refusal, arg) == null, "a second officer draws none while it is out");
		ctx.EqualStr(LF_PoliceHeli.REFUSED_OUT, refusal, "the second officer is told it is out");

		// Another officer's duty ending does not recall it.
		LF_PoliceRanks.OnDutyChangedAt(second, false, 500);
		ctx.True(LF_PoliceHeli.Current() == heli, "a second officer's clock-out leaves the helicopter out");

		// Its officer's duty ends: back to the hangar, and the next officer may draw it.
		EntityID heliId = heli.GetID();
		account.SetOnDuty(false);
		LF_PoliceRanks.OnDutyChangedAt(account, false, 1000);
		ctx.True(GetGame().GetWorld().FindEntityByID(heliId) == null, "the helicopter went back when its officer's duty ended");
		ctx.True(LF_PoliceHeli.Current() == null, "no helicopter is out after the duty ended");
		ctx.EqualStr("", LF_PoliceHeli.OwnerUid(), "nobody holds the helicopter after the duty ended");

		second.SetOnDuty(true);
		IEntity next = LF_PoliceHeli.Draw(SECOND, officer, hangar, refusal, arg);
		ctx.NotNull(next, "the next officer with the rank and license draws it once it is back");
	}

	//------------------------------------------------------------------------------------------------
	protected void OffDuty(LF_PlayerAccount account)
	{
		if (!account)
			return;

		account.SetOnDuty(false);
		account.SetPoliceRank(0);
		account.SetFaction(LF_Faction.CIVILIAN);
	}
}
