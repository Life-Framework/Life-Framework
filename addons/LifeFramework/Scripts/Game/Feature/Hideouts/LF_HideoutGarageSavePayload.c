//------------------------------------------------------------------------------------------------
//! Save section "hideout_garage" (HO-5, #5300): which vehicle each hideout's hidden garage holds, by
//! stable vehicle id. The car itself is an ordinary stored record of the `vehicles` payload (its cargo
//! rides the "carried" snapshots), so a restart brings back the slot and the car comes out with its
//! contents, fuel and plate. A save from before the section has no parked cars.
class LF_HideoutGarageSavePayload : LF_SavePayload
{
	static const string NAME = "hideout_garage";

	//------------------------------------------------------------------------------------------------
	override string Name()
	{
		return NAME;
	}

	//------------------------------------------------------------------------------------------------
	override int Version()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_HideoutGarageRow> rows = LF_HideoutGarage.ExportAll();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 hidden garage slot(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_HideoutGarageRow> rows = new array<ref LF_HideoutGarageRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_HideoutGarage.FEATURE, "hidden garage slots failed to read; the live slots are kept");
			return false;
		}

		int kept = LF_HideoutGarage.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("loaded %1 of %2 hidden garage slot(s)", kept, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the hidden garage: no car is parked in one. A boot starts empty, so nothing is cleared.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_HideoutGarage.FEATURE, "save has no hidden garage slots");
	}
}
