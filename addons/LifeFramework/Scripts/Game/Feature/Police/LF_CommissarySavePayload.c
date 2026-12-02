//------------------------------------------------------------------------------------------------
//! Save section "commissary" (#5664): one LF_CommissaryRow per prisoner holding tokens, so a restart
//! keeps them mid-term. Release clears a balance before the next save, so a saved row always belongs
//! to a sentence that was still running.
//------------------------------------------------------------------------------------------------
class LF_CommissarySavePayload : LF_SavePayload
{
	static const string NAME = "commissary";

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
		array<ref LF_CommissaryRow> rows = LF_Commissary.ExportAll();
		context.WriteValue("commissaryRows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 commissary row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_CommissaryRow> rows = new array<ref LF_CommissaryRow>();
		if (!context.ReadValue("commissaryRows", rows))
		{
			LF_Debug.Warn(LF_Commissary.FEATURE, "commissary rows failed to read, the balances stay as they were");
			return false;
		}

		int kept = LF_Commissary.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("applied %1 of %2 commissary row(s)", kept, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section (0.4.0) had no tokens: nobody holds any.
	override void OnAbsent()
	{
		// Load is idempotent: an older save re-applied to a live session replaces its balances too.
		LF_Commissary.ApplyAll(null);
		LF_Debug.Info(LF_Commissary.FEATURE, "save has no commissary section; nobody holds tokens");
	}
}
