// red-proof: RED-OK hideouts/garage, 2026-11-29 `tools/cli test --no-build --red LF_Test_HideoutGarage` (the hook skips the
// first park): `the refusal says the slot is taken (got #LF-HideoutGarage_NoCar)`, `after load the slot holds the car`,
// `a member takes the car out: #LF-HideoutGarage_Empty` fail. Hook off: green (--only). Restart: `tools/cli wt e2e slice-5300`.
//! hideouts/garage (HO-5, #5300): in a hideout whose perk is GARAGE a member with the stash right parks
//! a car with an apple in its cargo; the car leaves the world, the slot holds it and the town garage
//! neither lists nor retrieves it. A second park is refused (one slot), a prospect cannot take it out,
//! "Take out" puts it on the shed pad with the apple. Parked again, a lost lease brings it out at the pad.
//! The slot survives an export/apply round trip here and a real restart under `tools\cli wt e2e`: the
//! save boot leaves a car parked, the reload boot finds the slot and the car comes out on the pad.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HideoutGarage : LF_Test
{
	protected static const string SITE = "test.hideout-garage.site";
	protected static const string FOUNDER = "hideout-garage-founder";
	protected static const string MEMBER = "hideout-garage-member";
	protected static const string PROSPECT = "hideout-garage-prospect";
	protected static const string OWNER = "hideout-garage-owner-uid";
	protected static const string VEHICLE = "hideout-garage-car";
	protected static const string PLATE = "HG AR 5300";
	static const string E2E_SITE = "e2e-hideout-garage-site";
	static const string E2E_FOUNDER = "e2e-hideout-garage-founder";
	static const string E2E_ID = "e2e-hideout-garage-car";
	static const string E2E_OWNER = "e2e-hideout-garage-owner";
	static const string E2E_PLATE = "EE HG 5300";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/garage";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		VerifyE2E(ctx);
		return;
#endif

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		array<ref LF_VehicleRecord> vehiclesBefore = LF_VehicleOwnership.ExportAll();
		array<ref LF_StorageSnapshotRecord> snapshotsBefore = LF_StorageSnapshot.ExportAll();
		array<ref LF_HideoutGarageRow> slotsBefore = LF_HideoutGarage.ExportAll();
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;
		IEntity door = Anchor("3240 0 3200");
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		if (door && owner)
			RunWith(ctx, door, owner);
		else
			ctx.Fail("fixture: the door anchor or the owner did not spawn");

		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(VEHICLE));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(VEHICLE));
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE);
		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

		SCR_EntityHelper.DeleteEntityAndChildren(door);
		LF_TestCharacterFixture.Delete(owner);
		LF_HideoutGarage.ApplyAll(slotsBefore);
		LF_VehicleOwnership.ApplyAll(vehiclesBefore);
		LF_StorageSnapshot.ApplyAll(snapshotsBefore);
		LF_LicensePlateRegistry.Release(PLATE);
		kept.Restore();

		// Every non-reload run (the e2e save boot among them) leaves one car parked in a hidden garage.
		SeedE2E(ctx);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWith(LF_TestContext ctx, IEntity door, IEntity owner)
	{
		LF_HideoutGarage.Install();
		ctx.True(LF_Hideout.MarkBaseDoor(SITE, door, LF_EHideoutPerk.GARAGE), "the farm door is a base site with the garage");
		LF_Organization org = LF_OrganizationManager.Create(FOUNDER, "Hidden Garage Crew");
		ctx.NotNull(org, "the organization exists");
		if (!org)
			return;

		ctx.True(LF_OrganizationManager.Invite(org.GetId(), FOUNDER, MEMBER), "a member joins");
		ctx.True(LF_OrganizationManager.Invite(org.GetId(), FOUNDER, PROSPECT), "a prospect joins");
		LF_OrgProspect.Mark(PROSPECT, org.GetId());
		ctx.True(LF_Hideout.Assign(SITE, org.GetId()), "the organization leases the farm");

		// A car of the member's on the street with an apple in its cargo.
		LF_VehicleOwnership.Register(VEHICLE, OWNER, VEHICLE, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "grid-lot", PLATE, "#EL-Vehicle_S105", true);
		int fee = LF_GarageConfig.ImpoundFee();
		LF_MoneyUtils.AddCash(owner, fee);
		string reasonKey;
		ctx.True(LF_VehicleOwnership.CollectFromImpound(VEHICLE, OWNER, owner, fee, LF_TestAnnex.IMPOUND_PAD_ID, reasonKey), "fixture: the car is on the street");
		if (!LF_Test_VehicleStoreCargo.LoadApple(ctx, VEHICLE))
		{
			ctx.Fail("fixture: the apple did not go in the car");
			return;
		}

		// Park: gone from the world, held by the slot, hidden from the town garage.
		bool parked;
		if (!RedProof())
			parked = LF_HideoutGarage.Park(SITE, MEMBER, OWNER, VEHICLE, LF_TestAnnex.GARAGE_PAD_ID, reasonKey);

		ctx.True(parked, "a member parks the car in the hidden garage: " + reasonKey);
		ctx.True(LF_VehicleOwnership.GetVehicle(VEHICLE) == null, "the parked car is not in the world");
		ctx.EqualStr(VEHICLE, LF_HideoutGarage.ParkedAt(SITE), "the slot holds the car");
		ctx.True(LF_VehicleOwnership.IsStored(VEHICLE), "the record is stored");
		ctx.Equal(0, LF_VehicleOwnership.StoredFor(OWNER).Count(), "the town garage neither lists nor counts it");
		ctx.EqualStr("", LF_VehicleOwnership.LatestStored(OWNER), "a town garage retrieve never picks it");

		// One slot: a second park is refused.
		ctx.False(LF_HideoutGarage.Park(SITE, MEMBER, OWNER, "hideout-garage-second", LF_TestAnnex.GARAGE_PAD_ID, reasonKey), "a second park is refused");
		ctx.EqualStr(LF_HideoutGarage.KEY_FULL, reasonKey, "the refusal says the slot is taken");

		// The slot survives a save round trip.
		array<ref LF_HideoutGarageRow> rows = LF_HideoutGarage.ExportAll();
		LF_HideoutGarage.ApplyAll(null);
		ctx.EqualStr("", LF_HideoutGarage.ParkedAt(SITE), "fixture: the wipe empties the slot");
		LF_HideoutGarage.ApplyAll(rows);
		ctx.EqualStr(VEHICLE, LF_HideoutGarage.ParkedAt(SITE), "after load the slot holds the car");

		// A prospect is refused; a member takes it out on the shed pad with the apple.
		string vehicleId;
		ctx.False(LF_HideoutGarage.TakeOut(SITE, PROSPECT, OWNER, owner, vehicleId, reasonKey), "a prospect cannot take the car out");
		ctx.False(LF_HideoutGarage.TakeOut(SITE, "hideout-garage-stranger", OWNER, owner, vehicleId, reasonKey), "a stranger cannot take the car out");
		ctx.False(LF_HideoutGarage.TakeOut(SITE, FOUNDER, "hideout-garage-founder-uid", null, vehicleId, reasonKey), "another member cannot take out a car they do not own");
		ctx.EqualStr(LF_HideoutGarage.KEY_NOT_YOURS, reasonKey, "the refusal says only the owner takes it out");
		ctx.True(LF_HideoutGarage.TakeOut(SITE, MEMBER, OWNER, owner, vehicleId, reasonKey), "the owner takes the car out: " + reasonKey);
		IEntity car = LF_VehicleOwnership.GetVehicle(VEHICLE);
		ctx.NotNull(car, "the car is back in the world");
		IEntity garage = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.GARAGE);
		if (car && garage)
			ctx.True(vector.Distance(car.GetOrigin(), garage.GetOrigin()) < 80, "the car stands on the shed pad");

		ctx.Equal(1, LF_Test_VehicleStoreCargo.CountInCar(VEHICLE, LF_Test_VehicleStoreCargo.APPLE_PREFAB), "the car comes back with the apple");
		ctx.EqualStr("", LF_HideoutGarage.ParkedAt(SITE), "the slot is free again");
		ctx.False(LF_HideoutGarage.TakeOut(SITE, MEMBER, OWNER, owner, vehicleId, reasonKey), "nothing more to take out");

		// Parked again, then the lease is lost: the car goes back to the owner's town garage, still stored.
		ctx.True(LF_HideoutGarage.Park(SITE, MEMBER, OWNER, VEHICLE, LF_TestAnnex.GARAGE_PAD_ID, reasonKey), "the member parks it again");
		ctx.True(LF_Hideout.Release(SITE, "garage test"), "the organization gives the farm up");
		ctx.EqualStr("", LF_HideoutGarage.ParkedAt(SITE), "a lost lease empties the slot");
		ctx.True(LF_VehicleOwnership.GetVehicle(VEHICLE) == null, "a lost lease puts no car on the pad for whoever took the site");
		ctx.True(LF_VehicleOwnership.IsStored(VEHICLE), "the car stays stored");
		ctx.Equal(1, LF_VehicleOwnership.StoredFor(OWNER).Count(), "the owner's town garage lists it again");
		ctx.EqualStr(OWNER, LF_VehicleOwnership.GetOwner(VEHICLE), "the owner keeps the car");

		// A parker who leaves the gang gets the car back at the town garage while the gang keeps the site.
		ctx.True(LF_Hideout.Assign(SITE, org.GetId()), "the organization leases the farm again");
		ctx.True(LF_HideoutGarage.ParkedAt(SITE).IsEmpty(), "fixture: the slot is empty");
		array<ref LF_HideoutGarageRow> left = {LF_HideoutGarageRow.Create(SITE, org.GetId(), VEHICLE, OWNER, LF_TestAnnex.GARAGE_PAD_ID, "hideout-garage-gone")};
		LF_HideoutGarage.ApplyAll(left);
		ctx.Equal(1, LF_VehicleOwnership.StoredFor(OWNER).Count(), "a car parked by someone no longer in the gang is not hidden");
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Anchor(vector at)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = at;
		return GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e save boot: an organization leases a site and a stored car sits in its hidden garage slot.
	static void SeedE2E(LF_TestContext ctx)
	{
		LF_Organization org = LF_OrganizationManager.Create(E2E_FOUNDER, "E2E Garage Crew");
		if (!org)
		{
			ctx.Fail("e2e the hidden garage organization exists");
			return;
		}

		ctx.True(LF_Hideout.Assign(E2E_SITE, org.GetId()), "e2e the organization leases the farm before the save");
		LF_VehicleOwnership.Register(E2E_ID, E2E_OWNER, E2E_ID, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "grid-lot", E2E_PLATE, "#EL-Vehicle_S105", true);
		ctx.True(LF_VehicleOwnership.Store(E2E_ID, E2E_OWNER), "e2e the car is stored before the save");
		array<ref LF_HideoutGarageRow> rows = LF_HideoutGarage.ExportAll();
		rows.Insert(LF_HideoutGarageRow.Create(E2E_SITE, org.GetId(), E2E_ID, E2E_OWNER, LF_TestAnnex.GARAGE_PAD_ID, E2E_FOUNDER));
		LF_HideoutGarage.ApplyAll(rows);
		ctx.EqualStr(E2E_ID, LF_HideoutGarage.ParkedAt(E2E_SITE), "e2e the hidden garage holds the car before the save");
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e reload boot: the slot and the stored car are back, hidden from the town garage, and the
	//! car comes out on the pad.
	static void VerifyE2E(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSeed("hidden garage car (#5300)", !LF_VehicleOwnership.GetOwner(E2E_ID).IsEmpty()))
			return;

		ctx.EqualStr(E2E_ID, LF_HideoutGarage.ParkedAt(E2E_SITE), "e2e the hidden garage holds the car after the restart");
		ctx.True(LF_VehicleOwnership.IsStored(E2E_ID), "e2e the car is still stored after the restart");
		ctx.EqualStr(E2E_OWNER, LF_VehicleOwnership.GetOwner(E2E_ID), "e2e the owner keeps the car after the restart");
		ctx.True(LF_HideoutGarage.ReturnFor(E2E_SITE, "e2e"), "e2e the slot hands the car back after the restart");
		ctx.True(LF_VehicleOwnership.Retrieve(E2E_ID, E2E_OWNER, LF_TestAnnex.GARAGE_PAD_ID, null), "e2e the car comes out after the restart");
		ctx.NotNull(LF_VehicleOwnership.GetVehicle(E2E_ID), "e2e the car comes out on the pad after the restart");
		if (LF_VehicleOwnership.GetVehicle(E2E_ID))
			LF_Debug.Info(LF_HideoutGarage.FEATURE, string.Format("e2e restart: %1 came out of the hidden garage", E2E_ID));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(E2E_ID));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(E2E_ID));
		LF_VehicleOwnership.Scrap(E2E_ID);
	}
}
