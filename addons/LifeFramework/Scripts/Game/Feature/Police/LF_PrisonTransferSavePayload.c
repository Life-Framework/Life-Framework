//------------------------------------------------------------------------------------------------
//! One transfer run that was on the road at the save (#5658): the prisoner sat in the van.
class LF_PrisonTransferRow
{
	string m_sPrisonerUid;
	string m_sOfficerUid;

	//------------------------------------------------------------------------------------------------
	static LF_PrisonTransferRow Create(string prisonerUid, string officerUid)
	{
		LF_PrisonTransferRow row = new LF_PrisonTransferRow();
		row.m_sPrisonerUid = prisonerUid;
		row.m_sOfficerUid = officerUid;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! The restart rule of a transfer run (#5658, DT-6 of #5644). A run never survives a restart as a
//! run: the van, the officer and the road are gone. A prisoner who sat in the van at the save is
//! taken to be at the compound gate, so the load completes their transfer (LF_Custody.StartTransfer)
//! and they spawn inside the prison place (LF_Jail.SpawnTarget). A run only signed at the save had
//! not left the station: it ends, and the cell rule takes the prisoner back with the 5-minute window
//! running again. Either way the prisoner is never free and never lost.
modded class LF_PrisonTransfer
{
	//------------------------------------------------------------------------------------------------
	//! \return One row per run with the prisoner in a vehicle (never null).
	static array<ref LF_PrisonTransferRow> ExportDriving()
	{
		array<ref LF_PrisonTransferRow> rows = new array<ref LF_PrisonTransferRow>();
		if (!s_aRuns)
			return rows;

		foreach (LF_PrisonTransferRun run : s_aRuns)
		{
			if (run.m_iState == LF_EPrisonTransferState.IN_VEHICLE)
				rows.Insert(LF_PrisonTransferRow.Create(run.m_sPrisonerUid, run.m_sOfficerUid));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Load: ends every live run and completes the transfer of each saved row. Idempotent: a prisoner
	//! already at the Correctional Center counts as done and is not credited twice. Runs after the
	//! jail payload and the "custody" section, so the sentence and the tier are the saved ones.
	//! \return Rows whose prisoner is at the Correctional Center after the load.
	static int ApplyRestart(array<ref LF_PrisonTransferRow> rows)
	{
		s_aRuns = null;
		if (!rows)
			return 0;

		int completed = 0;
		foreach (LF_PrisonTransferRow row : rows)
		{
			if (!row || row.m_sPrisonerUid.IsEmpty())
			{
				LF_Debug.Warn(FEATURE, "load skipped a transfer row with no prisoner");
				continue;
			}

			string uid = row.m_sPrisonerUid;
			if (!LF_Jail.IsInCustody(uid))
			{
				LF_Debug.Info(FEATURE, string.Format("restart: %1 was in the van but is no longer in custody; nothing to complete", uid));
				continue;
			}

			if (LF_Custody.GetTier(uid) == LF_ECustodyTier.PRISON)
			{
				completed++;
				continue;
			}

			if (!LF_Custody.StartTransfer(uid, true))
			{
				LF_Debug.Warn(FEATURE, string.Format("restart: transfer of %1 (officer %2) refused at load; back to the cell rule", uid, row.m_sOfficerUid));
				continue;
			}

			LF_Debug.Info(FEATURE, string.Format("restart: %1 was in the van (officer %2): transfer complete at the compound gate, remaining=%3", uid, row.m_sOfficerUid, LF_Jail.GetRemaining(uid)));
			completed++;
		}

		return completed;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "prisontransfer" (#5658): one LF_PrisonTransferRow per run with the prisoner in the
//! van at the save. Applies after the "custody" section (Order), which it needs.
//------------------------------------------------------------------------------------------------
class LF_PrisonTransferSavePayload : LF_SavePayload
{
	static const string NAME = "prisontransfer";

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
	//! After "custody" (Order 0): the transfer moves a custody row.
	override int Order()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_PrisonTransferRow> rows = LF_PrisonTransfer.ExportDriving();
		context.WriteValue("transferRows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 transfer run(s) on the road", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_PrisonTransferRow> rows = new array<ref LF_PrisonTransferRow>();
		if (!context.ReadValue("transferRows", rows))
		{
			LF_Debug.Warn(LF_PrisonTransfer.FEATURE, "transfer runs failed to read; the runs stay as they were");
			return false;
		}

		int completed = LF_PrisonTransfer.ApplyRestart(rows);
		LF_Debug.Info("Persistence", string.Format("completed %1 of %2 transfer run(s) cut by the restart", completed, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section (0.4.0, or the first 0.5 builds): no run was saved, so every
	//! prisoner stays where the custody section put them.
	override void OnAbsent()
	{
		LF_PrisonTransfer.ApplyRestart(null);
		LF_Debug.Info(LF_PrisonTransfer.FEATURE, "save has no transfer section; no run is resumed");
	}
}
