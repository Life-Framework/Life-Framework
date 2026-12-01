//------------------------------------------------------------------------------------------------
//! Save section "org_inactivity" (#5683): every gang's last-seen clock (unix seconds) and the lapse
//! notice still waiting for a member. The load replaces the clocks (a second load ends in the same
//! state); every clock loads with at least one grace day before the 7-day limit, since a server that
//! was down let no member connect. A save from before the section starts every clock at the first sweep.
class LF_OrgInactivitySavePayload : LF_SavePayload
{
	static const string NAME = "org_inactivity";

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
		array<ref LF_OrgInactivityRow> rows = LF_OrgInactivity.ExportRows();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 gang inactivity clock(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_OrgInactivityRow> rows = new array<ref LF_OrgInactivityRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_OrgInactivity.FEATURE, "gang inactivity clocks failed to read; every clock starts at the next sweep");
			return false;
		}

		LF_OrgInactivity.ApplyAll(rows, System.GetUnixTime(), true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section: no clock yet, so every gang starts counting at the first sweep.
	override void OnAbsent()
	{
		array<ref LF_OrgInactivityRow> none = {};
		LF_OrgInactivity.ApplyAll(none, 0, false);
		LF_Debug.Info(LF_OrgInactivity.FEATURE, "save has no gang inactivity clocks; every gang starts counting now");
	}
}
