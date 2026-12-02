// red-proof: RED-OK vehicles/garage-pad-overflow (fails with the hook on, 20 assertions), 2026-12-02 `tools\cli test --no-build --red LF_Test_GaragePadOverflow,LF_Test_JailCallCrewName`: the hook skips the retrieve of a car that finds the garage pad full, so "stands on a free lot bay" fails; the unfixed code refuses that retrieve (`spawn refused: no free pad`, the `#LF-Garage_PadBusy` toast) and fails the same way.
//! 0.4.0 rounds #5255/#5258: a garage pad holds a limited number of cars, and on a fresh server several newcomers collect their
//! starter car at the same garage at once. The ones after the pad is full used to be refused
//! `#LF-Garage_PadBusy`; now the next free bay of the car lot beside the garage takes them. Five stored cars of
//! five owners are retrieved in a row at the annex garage (3 pad slots, the annex lot 14 m away): three on the
//! garage pad, two on lot bays, no two sharing a bay.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_GaragePadOverflow : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/garage-pad-overflow";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		string pad = LF_TestAnnex.GARAGE_PAD_ID;
		LF_VehicleGarageComponent garage = LF_VehicleGarageComponent.FindByPad(pad);
		ctx.NotNull(garage, "the annex garage is placed");
		if (!garage)
			return;

		array<ref LF_VehicleRecord> before = LF_VehicleOwnership.ExportAll();
		array<ref LF_VehicleRecord> all = {};
		foreach (LF_VehicleRecord kept : before)
		{
			all.Insert(kept);
		}

		array<string> ids = {"pad-overflow-1", "pad-overflow-2", "pad-overflow-3", "pad-overflow-4", "pad-overflow-5"};
		array<string> plates = {"PO AA 5958", "PO BB 5958", "PO CC 5958", "PO DD 5958", "PO EE 5958"};
		foreach (int i, string id : ids)
		{
			all.Insert(LF_VehicleRecord.Create(id, "owner-" + id, id, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, LF_TestAnnex.LOT_ID, plates[i], "#EL-Vehicle_S105", true, true));
		}

		LF_VehicleOwnership.ApplyAll(all);

		// The garage's own pad takes the first three.
		for (int pads = 0; pads < 3; pads++)
		{
			bool onLot;
			ctx.True(LF_VehicleOwnership.RetrieveAt(ids[pads], "owner-" + ids[pads], pad, onLot), "car " + pads + " is retrieved onto the garage pad");
			ctx.False(onLot, "car " + pads + " stands on the garage's own pad");
		}

		// The pad is full: the next newcomers stand on the lot's bays.
		for (int bays = 3; bays < 5; bays++)
		{
			bool overflow;
			bool ok;
			if (!RedProof())
				ok = LF_VehicleOwnership.RetrieveAt(ids[bays], "owner-" + ids[bays], pad, overflow);

			ctx.True(ok, "car " + bays + " stands on a free lot bay");
			ctx.True(overflow, "car " + bays + " went to the car lot beside the garage");
		}

		array<IEntity> cars = {};
		foreach (string id : ids)
		{
			IEntity car = LF_VehicleOwnership.GetVehicle(id);
			if (car)
				cars.Insert(car);
		}

		ctx.Equal(5, cars.Count(), "five cars stand in the world");
		float apart = LF_GarageConfig.PadOccupiedRadius();
		for (int a = 0; a < cars.Count(); a++)
		{
			for (int b = a + 1; b < cars.Count(); b++)
			{
				ctx.True(vector.Distance(cars[a].GetOrigin(), cars[b].GetOrigin()) >= apart, "cars " + a + " and " + b + " do not share a bay");
			}
		}

		// Leave the world as found.
		foreach (string id : ids)
		{
			IEntity gone = LF_VehicleOwnership.GetVehicle(id);
			if (gone)
				SCR_EntityHelper.DeleteEntityAndChildren(gone);
		}

		LF_VehicleOwnership.ApplyAll(before);
		foreach (string plate : plates)
		{
			LF_LicensePlateRegistry.Release(plate);
		}
	}
}
