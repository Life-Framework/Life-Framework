//------------------------------------------------------------------------------------------------
//! One aging batch in the save ("chain_aging" section, #5715): the station key and the server unix
//! second the save was written. The batch itself (work done, work needed) rides the "chainstations"
//! payload; this row only says when, so the load can count the downtime. Field order is the binary
//! save order; append only.
class LF_ChainAgingRow : Managed
{
	string m_sStationKey;
	int m_iSavedUnix;

	//------------------------------------------------------------------------------------------------
	static LF_ChainAgingRow Create(string stationKey, int savedUnix)
	{
		LF_ChainAgingRow row = new LF_ChainAgingRow();
		row.m_sStationKey = stationKey;
		row.m_iSavedUnix = savedUnix;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "chain_aging" (#5715, D18): an aging step (LF_ChainStepDef.m_bAging: a moonshine barrel,
//! a juice cask, a timber stack) counts real time, server downtime included, so a barrel set at night is
//! ready in the morning. A tobacco rack (not aging) keeps the #5519 rule: the time left at the save is
//! the time left after the restart.
//! Sections read after every legacy payload, so "chainstations" has already restored each batch with
//! the seconds it had at the save; this section then moves each aging station's clock back by the
//! downtime (LF_ChainStationComponent.ServerApplyAging). A row whose station has not registered yet
//! waits and applies when the station's own Import runs. A save from before the section counts no
//! downtime (`OnAbsent`): the batch resumes with the time left it had, as before #5715.
class LF_ChainAgingSavePayload : LF_SavePayload
{
	static const string NAME = "chain_aging";
	static const string FEATURE = "Chains";
	//! Most rows one load takes; a save is trusted but never unbounded.
	static const int MAX_ROWS = 512; // lf-fixed: a bound on a read, not a gameplay knob

	//! Saved unix seconds of rows whose station had not registered at the load, by station key.
	protected static ref map<string, int> s_mPending;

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
	protected static map<string, int> Pending()
	{
		if (!s_mPending)
			s_mPending = new map<string, int>();

		return s_mPending;
	}

	//------------------------------------------------------------------------------------------------
	//! The saved unix second for `stationKey`, removed so it applies once; 0 when none waits.
	static int TakePending(string stationKey)
	{
		if (!s_mPending || !s_mPending.Contains(stationKey))
			return 0;

		int savedUnix = s_mPending.Get(stationKey);
		s_mPending.Remove(stationKey);
		return savedUnix;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mPending = null;
	}

	//------------------------------------------------------------------------------------------------
	//! One row per curing aging station, stamped `nowUnix`, plus the rows still waiting for their station,
	//! sorted by key so two saves of the same state are the same bytes.
	static array<ref LF_ChainAgingRow> ExportAll(int nowUnix)
	{
		map<string, int> stamps = new map<string, int>();
		foreach (string pendingKey, int pendingUnix : Pending())
			stamps.Set(pendingKey, pendingUnix);

		foreach (string liveKey, LF_ChainStationComponent station : LF_ChainStationComponent.Live())
		{
			if (station && station.IsAging() && !liveKey.IsEmpty())
				stamps.Set(liveKey, nowUnix);
		}

		array<string> keys = {};
		foreach (string stampKey, int unix : stamps)
			keys.Insert(stampKey);

		keys.Sort();
		array<ref LF_ChainAgingRow> rows = new array<ref LF_ChainAgingRow>();
		foreach (string key : keys)
			rows.Insert(LF_ChainAgingRow.Create(key, stamps.Get(key)));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Applies the rows to the stations "chainstations" restored; a row for a station not registered yet
	//! waits for it. Replaces any earlier waiting rows. \return How many live stations aged.
	static int ApplyAll(notnull array<ref LF_ChainAgingRow> rows)
	{
		s_mPending = new map<string, int>();
		int aged;
		int seen;
		foreach (LF_ChainAgingRow row : rows)
		{
			if (!row)
				continue;

			seen++;
			if (seen > MAX_ROWS)
			{
				LF_Debug.Warn(FEATURE, string.Format("saved aging rows past %1 dropped", MAX_ROWS));
				break;
			}

			if (row.m_sStationKey.IsEmpty() || row.m_iSavedUnix <= 0)
			{
				LF_Debug.Warn(FEATURE, string.Format("saved aging row '%1' at %2 skipped", row.m_sStationKey, row.m_iSavedUnix));
				continue;
			}

			LF_ChainStationComponent station = LF_ChainStations.Find(row.m_sStationKey);
			if (!station)
			{
				s_mPending.Set(row.m_sStationKey, row.m_iSavedUnix);
				continue;
			}

			if (station.ServerApplyAging(row.m_iSavedUnix))
				aged++;
		}

		return aged;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_ChainAgingRow> rows = ExportAll(LF_ChainStationComponent.NowUnix());
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 aging station row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_ChainAgingRow> rows = new array<ref LF_ChainAgingRow>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(FEATURE, "aging stations failed to read; their batches resume with the time left at the save");
			return false;
		}

		int aged = ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("aged %1 of %2 chain station row(s) by the downtime", aged, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section: no save time, so no downtime counts (the #5519 behaviour).
	override void OnAbsent()
	{
		s_mPending = null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ChainAgingSavePayload's statics (LF_StaticReset finds it by reflection).
class LF_ChainAgingSavePayload_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ChainAgingSavePayload";
	}

	override void Apply()
	{
		LF_ChainAgingSavePayload.ResetStatics();
	}
}
