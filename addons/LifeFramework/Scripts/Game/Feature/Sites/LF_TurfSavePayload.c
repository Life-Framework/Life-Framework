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
//! One raise in progress in the save (section version 2): the pole, the raising organisation and the
//! whole seconds it has built towards LF_TurfPoles.RAISE_SECONDS.
class LF_TurfRaiseRow : Managed
{
	string m_sPoleId;
	string m_sRaiserOrgId;
	int m_iProgressSeconds;

	//------------------------------------------------------------------------------------------------
	static LF_TurfRaiseRow Create(string poleId, string raiserOrgId, int progressSeconds)
	{
		LF_TurfRaiseRow row = new LF_TurfRaiseRow();
		row.m_sPoleId = poleId;
		row.m_sRaiserOrgId = raiserOrgId;
		row.m_iProgressSeconds = progressSeconds;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! One pole's street-tax tally in the save (section version 2): the pole, the real (UTC) day number
//! (LF_StreetTax.RealDay) and the tax it took that day.
class LF_StreetTaxDayRow : Managed
{
	string m_sPoleId;
	int m_iDay;
	int m_iPaid;

	//------------------------------------------------------------------------------------------------
	static LF_StreetTaxDayRow Create(string poleId, int day, int paid)
	{
		LF_StreetTaxDayRow row = new LF_StreetTaxDayRow();
		row.m_sPoleId = poleId;
		row.m_iDay = day;
		row.m_iPaid = paid;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "turf_poles" (#5678): the holder of every held turf pole, keyed by pole id. Version 2
//! adds every raise in progress (raiser and seconds) and every pole's street-tax tally for its real day,
//! so a restart neither resets a half-done raise nor reopens the day's $1,500 cap. A contest is not
//! saved: the next sweep finds the gangs on the square again. The load replaces the held poles, the
//! raises and the tallies (a second load ends in the same state). A version 1 save carries holders
//! only: raises start at zero and the live tallies are left alone. A row with an empty id, an empty
//! holder or raiser, a pole two rows claim or (checked) an organisation that no longer exists is
//! dropped with an Error. A pole the world no longer places keeps its row; nothing scores it until it
//! is placed again.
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
		return 2;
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
	//! The raises in progress as save rows.
	static array<ref LF_TurfRaiseRow> ExportRaises()
	{
		array<ref LF_TurfRaiseRow> rows = new array<ref LF_TurfRaiseRow>();
		array<string> poleIds = {};
		array<string> orgIds = {};
		array<int> seconds = {};
		LF_TurfPoles.RaisesInProgress(poleIds, orgIds, seconds);
		for (int i = 0; i < poleIds.Count(); i++)
			rows.Insert(LF_TurfRaiseRow.Create(poleIds[i], orgIds[i], seconds[i]));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Every pole's street-tax day tally as save rows.
	static array<ref LF_StreetTaxDayRow> ExportTaxDays()
	{
		array<ref LF_StreetTaxDayRow> rows = new array<ref LF_StreetTaxDayRow>();
		array<string> poleIds = {};
		array<int> days = {};
		array<int> paid = {};
		LF_StreetTax.Tallies(poleIds, days, paid);
		for (int i = 0; i < poleIds.Count(); i++)
			rows.Insert(LF_StreetTaxDayRow.Create(poleIds[i], days[i], paid[i]));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the held poles with the saved rows. With checkOrganizations, a row whose holder is
	//! not on the organisation register is dropped. Every raise in progress is cleared; ApplyRaises
	//! puts the saved ones back. \return The poles restored.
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
	//! Puts the saved raises back on their poles; call after ApplyAll, which clears every raise. A row
	//! with an empty pole or raiser, no progress, a pole raised twice, a raiser that holds the pole or
	//! (checked) a raiser no longer on the register is dropped. \return The raises restored.
	static int ApplyRaises(notnull array<ref LF_TurfRaiseRow> rows, bool checkOrganizations)
	{
		array<string> seen = {};
		foreach (LF_TurfRaiseRow row : rows)
		{
			if (!row || row.m_sPoleId.IsEmpty() || row.m_sRaiserOrgId.IsEmpty() || row.m_iProgressSeconds <= 0)
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, "saved turf raise dropped: empty pole id or raiser, or no progress");
				continue;
			}

			if (seen.Contains(row.m_sPoleId))
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, string.Format("saved turf raise dropped: pole=%1 raised twice", row.m_sPoleId));
				continue;
			}

			if (checkOrganizations && !LF_OrganizationManager.Get(row.m_sRaiserOrgId))
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, string.Format("saved turf raise dropped: pole=%1 raiser=%2 no longer exists", row.m_sPoleId, row.m_sRaiserOrgId));
				continue;
			}

			if (!LF_TurfPoles.RestoreRaise(row.m_sPoleId, row.m_sRaiserOrgId, row.m_iProgressSeconds))
			{
				LF_Debug.Error(LF_TurfPoles.FEATURE, string.Format("saved turf raise dropped: pole=%1 raiser=%2 holds it", row.m_sPoleId, row.m_sRaiserOrgId));
				continue;
			}

			seen.Insert(row.m_sPoleId);
		}

		LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("restored %1 of %2 saved turf raise(s) in progress", seen.Count(), rows.Count()));
		return seen.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces every pole's street-tax tally with the saved rows. A row with an empty pole, no real
	//! day, nothing paid or a pole tallied twice is dropped; a tally over the cap loads as the cap.
	//! \return The tallies restored.
	static int ApplyTaxDays(notnull array<ref LF_StreetTaxDayRow> rows)
	{
		array<string> poleIds = {};
		array<int> days = {};
		array<int> paid = {};
		foreach (LF_StreetTaxDayRow row : rows)
		{
			if (!row || row.m_sPoleId.IsEmpty() || row.m_iDay <= 0 || row.m_iPaid <= 0)
			{
				LF_Debug.Error(LF_StreetTax.FEATURE, "saved street tax tally dropped: empty pole id, no day or nothing paid");
				continue;
			}

			if (poleIds.Contains(row.m_sPoleId))
			{
				LF_Debug.Error(LF_StreetTax.FEATURE, string.Format("saved street tax tally dropped: pole=%1 tallied twice", row.m_sPoleId));
				continue;
			}

			poleIds.Insert(row.m_sPoleId);
			days.Insert(row.m_iDay);
			paid.Insert(LF_Utils.MinInt(row.m_iPaid, LF_StreetTax.DAILY_CAP));
		}

		LF_StreetTax.RestoreTallies(poleIds, days, paid);
		LF_Debug.Info(LF_StreetTax.FEATURE, string.Format("restored %1 of %2 saved street tax tally(ies)", poleIds.Count(), rows.Count()));
		return poleIds.Count();
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_TurfPoleRow> rows = ExportRows();
		array<ref LF_TurfRaiseRow> raises = ExportRaises();
		array<ref LF_StreetTaxDayRow> taxDays = ExportTaxDays();
		context.WriteValue("rows", rows);
		context.WriteValue("raises", raises);
		context.WriteValue("taxDays", taxDays);
		LF_Debug.Log("Persistence", string.Format("saved %1 turf pole holder(s), %2 raise(s) in progress, %3 street tax tally(ies)", rows.Count(), raises.Count(), taxDays.Count()));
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

		// Version 1 saved holders only: raises start at zero and the live tallies stay as they are.
		if (savedVersion < 2)
		{
			ApplyAll(rows, true);
			LF_Debug.Info(LF_TurfPoles.FEATURE, "turf poles version 1 save: no raise progress or street tax tally in it");
			return true;
		}

		array<ref LF_TurfRaiseRow> raises = new array<ref LF_TurfRaiseRow>();
		array<ref LF_StreetTaxDayRow> taxDays = new array<ref LF_StreetTaxDayRow>();
		bool raisesRead = context.ReadValue("raises", raises);
		bool taxRead = context.ReadValue("taxDays", taxDays);
		ApplyAll(rows, true);
		if (raisesRead)
			ApplyRaises(raises, true);
		else
			LF_Debug.Error(LF_TurfPoles.FEATURE, "turf raises failed to read; every raise starts at zero");

		if (taxRead)
			ApplyTaxDays(taxDays);
		else
			LF_Debug.Error(LF_StreetTax.FEATURE, "street tax tallies failed to read; the live tallies are kept");

		return raisesRead && taxRead;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section implies no held pole, which is what a fresh boot already has.
	//! The live holders are left alone: a pre-section save re-applied to a running session must not
	//! unhold its poles (it wiped the `wt e2e` crew's restored pole before the restart check). The
	//! live raises and street tax tallies are kept for the same reason; a fresh boot has none.
	override void OnAbsent()
	{
		array<string> poleIds = {};
		array<string> orgIds = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, orgIds, holdSeconds);
		LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("save has no turf poles; %1 live holder(s) kept, a fresh boot holds none", poleIds.Count()));
	}
}
