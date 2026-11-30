//------------------------------------------------------------------------------------------------
//! Save section "housekeys" (#5316): one LF_HouseSpareKeyRow per house that was re-keyed or had a spare
//! cut, keyed by the house identifier. Sections apply after every legacy payload, so the "houses" payload
//! has already set the owners; applying the rows puts each house's lock generation back, so a key cut
//! before a lock change is still refused after a restart.
//------------------------------------------------------------------------------------------------
class LF_HouseSpareKeySavePayload : LF_SavePayload
{
	static const string NAME = "housekeys";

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
		array<ref LF_HouseSpareKeyRow> rows = LF_HouseSpareKeys.ExportAll();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 house key row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_HouseSpareKeyRow> rows = new array<ref LF_HouseSpareKeyRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_HouseSpareKeys.FEATURE, "house key rows failed to read; locks and spare counts stay as they were");
			return false;
		}

		int kept = LF_HouseSpareKeys.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("applied %1 of %2 house key row(s)", kept, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before spare keys: no house was re-keyed, every key keeps opening its house.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_HouseSpareKeys.FEATURE, "save has no house key rows; no house was re-keyed");
	}
}
