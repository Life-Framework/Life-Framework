//------------------------------------------------------------------------------------------------
//! Save section "prisonphone" (#5665): one LF_PrisonPhoneRow per prisoner who has spent this stay's
//! call, so a restart does not hand a second one. Release clears the row before the next save, so a
//! saved row always belongs to a sentence that was still running.
//------------------------------------------------------------------------------------------------
class LF_PrisonPhoneSavePayload : LF_SavePayload
{
	static const string NAME = "prisonphone";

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
		array<ref LF_PrisonPhoneRow> rows = LF_PrisonPhone.ExportAll();
		context.WriteValue("prisonPhoneRows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 prison phone row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_PrisonPhoneRow> rows = new array<ref LF_PrisonPhoneRow>();
		if (!context.ReadValue("prisonPhoneRows", rows))
		{
			LF_Debug.Warn(LF_PrisonPhone.FEATURE, "prison phone rows failed to read, the calls stay as they were");
			return false;
		}

		int kept = LF_PrisonPhone.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("applied %1 of %2 prison phone row(s)", kept, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section (0.4.0) had no calls spent: nobody has made one.
	override void OnAbsent()
	{
		// Load is idempotent: an older save re-applied to a live session replaces its rows too.
		LF_PrisonPhone.ApplyAll(null);
		LF_Debug.Info(LF_PrisonPhone.FEATURE, "save has no prison phone section; nobody has called");
	}
}
