//------------------------------------------------------------------------------------------------
//! One gang's band in the save: the organization, its frequency in kHz and its encryption key.
class LF_GangRadioBandRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sOrgId;
	int m_iFrequency;
	string m_sKey;

	//------------------------------------------------------------------------------------------------
	static LF_GangRadioBandRow Create(string orgId, int frequency, string key)
	{
		LF_GangRadioBandRow row = new LF_GangRadioBandRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sOrgId = orgId;
		row.m_iFrequency = frequency;
		row.m_sKey = key;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "gang_radio_bands" (#5322): every gang's band (frequency and key), keyed by
//! organization id. Before it the bands lived in memory and were drawn again after each restart, so a
//! radio saved on its gang's band heard nothing until the member retuned. The load replaces the held
//! bands (a second load ends in the same state); a row for an organization that no longer exists or
//! has no member, a frequency that is no gang channel in the current config, or a channel two rows
//! claim is dropped with an Error. The rekey on a member leaving (LF_GangRadioTune.OnMemberLeft) is
//! unchanged: it draws a new band, which the next save keeps.
class LF_GangRadioBandSavePayload : LF_SavePayload
{
	static const string NAME = "gang_radio_bands";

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
	//! The held bands as save rows.
	static array<ref LF_GangRadioBandRow> ExportRows()
	{
		array<ref LF_GangRadioBandRow> rows = new array<ref LF_GangRadioBandRow>();
		array<LF_GangRadioBand> bands = {};
		LF_GangRadio.Bands().Export(bands);
		foreach (LF_GangRadioBand band : bands)
			rows.Insert(LF_GangRadioBandRow.Create(band.m_sOrgId, band.m_iFrequency, band.m_sKey));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the held bands with the saved rows. With checkOrganizations, a row whose organization
	//! is unknown or empty is dropped. \return The bands restored.
	static int ApplyAll(notnull array<ref LF_GangRadioBandRow> rows, bool checkOrganizations)
	{
		LF_GangRadioBands bands = LF_GangRadio.Bands();
		bands.Clear();
		// A restored band was tuned to before the restart: a member leaving must rekey it even before
		// anyone tunes again, or the leaver's radio keeps the saved key.
		LF_GangRadioTune.Watch();
		int restored = 0;
		foreach (LF_GangRadioBandRow row : rows)
		{
			if (!row)
				continue;

			if (checkOrganizations)
			{
				LF_Organization org = LF_OrganizationManager.Get(row.m_sOrgId);
				if (!org || org.GetMemberCount() <= 0)
				{
					LF_Debug.Error(LF_GangRadio.FEATURE, string.Format("saved band dropped: org=%1 no longer exists or has no member", row.m_sOrgId));
					continue;
				}
			}

			if (bands.Restore(row.m_sOrgId, row.m_iFrequency, row.m_sKey))
				restored++;
		}

		LF_Debug.Info(LF_GangRadio.FEATURE, string.Format("restored %1 of %2 saved gang band(s)", restored, rows.Count()));
		return restored;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_GangRadioBandRow> rows = ExportRows();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 gang radio band(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_GangRadioBandRow> rows = new array<ref LF_GangRadioBandRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_GangRadio.FEATURE, "gang radio bands failed to read; every gang draws a new band on first use");
			return false;
		}

		ApplyAll(rows, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section: bands are drawn on first use, as before.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_GangRadio.FEATURE, "save has no gang radio bands; every gang draws a band on first use");
	}
}
