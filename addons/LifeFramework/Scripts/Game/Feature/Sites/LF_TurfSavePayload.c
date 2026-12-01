//------------------------------------------------------------------------------------------------
//! One held turf pole in the save: the pole's turf id, the holding organisation and its hold time.
class LF_TurfPoleRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sPoleId;
	string m_sHolderOrgId;
	int m_iHoldSeconds;

	//------------------------------------------------------------------------------------------------
	static LF_TurfPoleRow Create(string poleId, string holderOrgId, int holdSeconds)
	{
		LF_TurfPoleRow row = new LF_TurfPoleRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sPoleId = poleId;
		row.m_sHolderOrgId = holderOrgId;
		row.m_iHoldSeconds = holdSeconds;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "turf_poles" (#5678): the holder of every held turf pole, keyed by pole id. Raise
//! progress and contests are runtime only and start at zero after a restart. The load replaces the
//! held poles (a second load ends in the same state). A row with an empty id, an empty holder, a
//! pole two rows claim or (checked) a holder organisation that no longer exists is dropped with an
//! Error. A pole the world no longer places keeps its row; nothing scores it until it is placed again.
class LF_TurfSavePayload : LF_SavePayload
{
	static const string NAME = "turf_poles";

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
	//! The held poles as save rows.
	static array<ref LF_TurfPoleRow> ExportRows()
	{
		array<ref LF_TurfPoleRow> rows = new array<ref LF_TurfPoleRow>();
		array<string> poleIds = {};
		array<string> orgIds = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, orgIds, holdSeconds);
		for (int i = 0; i < poleIds.Count(); i++)
			rows.Insert(LF_TurfPoleRow.Create(poleIds[i], orgIds[i], holdSeconds[i]));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the held poles with the saved rows. With checkOrganizations, a row whose holder is
	//! not on the organisation register is dropped. \return The poles restored.
	static int ApplyAll(notnull array<ref LF_TurfPoleRow> rows, bool checkOrganizations)
	{
		array<string> poleIds = {};
		array<string> orgIds = {};
		array<int> holdSeconds = {};
		foreach (LF_TurfPoleRow row : rows)
		{
			if (!row || row.m_sPoleId.IsEmpty() || row.m_sHolderOrgId.IsEmpty())
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, "saved turf pole dropped: empty pole id or holder");
				continue;
			}

			if (poleIds.Contains(row.m_sPoleId))
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, string.Format("saved turf pole dropped: pole=%1 claimed twice", row.m_sPoleId));
				continue;
			}

			if (checkOrganizations && !LF_OrganizationManager.Get(row.m_sHolderOrgId))
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, string.Format("saved turf pole dropped: pole=%1 holder=%2 no longer exists", row.m_sPoleId, row.m_sHolderOrgId));
				continue;
			}

			int seconds = row.m_iHoldSeconds;
			if (seconds < 0)
				seconds = 0;

			poleIds.Insert(row.m_sPoleId);
			orgIds.Insert(row.m_sHolderOrgId);
			holdSeconds.Insert(seconds);
		}

		LF_TurfPoles.RestoreHolders(poleIds, orgIds, holdSeconds);
		LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("restored %1 of %2 saved turf pole holder(s)", poleIds.Count(), rows.Count()));
		return poleIds.Count();
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_TurfPoleRow> rows = ExportRows();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 turf pole holder(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_TurfPoleRow> rows = new array<ref LF_TurfPoleRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_TurfPoles.FEATURE, "turf poles failed to read; every pole starts unheld");
			return false;
		}

		ApplyAll(rows, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section implies no held pole, which is what a fresh boot already has.
	//! The live holders are left alone: a pre-section save re-applied to a running session must not
	//! unhold its poles (it wiped the `wt e2e` crew's restored pole before the restart check).
	override void OnAbsent()
	{
		array<string> poleIds = {};
		array<string> orgIds = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, orgIds, holdSeconds);
		LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("save has no turf poles; %1 live holder(s) kept, a fresh boot holds none", poleIds.Count()));
	}
}
