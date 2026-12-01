//------------------------------------------------------------------------------------------------
//! Save section "custody" (#5656): one LF_CustodyRow per serving prisoner, with their tier, the
//! transfer wait, the prison term and the work-off taken. The sentence's time left stays in the jail
//! payload; this section only says where it is served.
//------------------------------------------------------------------------------------------------
class LF_CustodySavePayload : LF_SavePayload
{
	static const string NAME = "custody";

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
		array<ref LF_CustodyRow> rows = LF_Custody.ExportAll();
		context.WriteValue("custodyRows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 custody row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_CustodyRow> rows = new array<ref LF_CustodyRow>();
		if (!context.ReadValue("custodyRows", rows))
		{
			LF_Debug.Warn(LF_Custody.FEATURE, "custody rows failed to read, the tiers stay as they were");
			return false;
		}

		int kept = LF_Custody.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("applied %1 of %2 custody row(s)", kept, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section (0.4.0): every serving prisoner is in the cell with the 0.4.0
	//! cap already applied, so no row means CELL, which is what GetTier returns.
	override void OnAbsent()
	{
		// Load is idempotent: an older save re-applied to a live session replaces its rows too.
		LF_Custody.ApplyAll(null);
		LF_Debug.Info(LF_Custody.FEATURE, "save has no custody section; serving prisoners stay in the cell");
	}
}
