//------------------------------------------------------------------------------------------------
//! One coded line the pirate station reads between songs (#5288, IN-14): a localization key whose
//! text hints at the next boat. The pack writes the lines; the core holds no place and no copy.
[BaseContainerProps()]
class LF_PirateRadioRow
{
	[Attribute("", UIWidgets.EditBox, "Row id, unique in the pack (shown in logs)")]
	string m_sId;

	[Attribute("", UIWidgets.EditBox, "Localization key of the coded line")]
	string m_sLineKey;

	//------------------------------------------------------------------------------------------------
	static LF_PirateRadioRow Make(string id, string lineKey)
	{
		LF_PirateRadioRow row = new LF_PirateRadioRow();
		row.m_sId = id;
		row.m_sLineKey = lineKey;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	//! \return An empty string when the row is usable, else why not.
	string Problem()
	{
		if (m_sId.IsEmpty())
			return "no row id";
		if (m_sLineKey.IsEmpty())
			return "no line key";

		return "";
	}
}

//------------------------------------------------------------------------------------------------
//! The pack overlay file root: the station's band, the outpost that runs it, and the hint lines.
[BaseContainerProps(configRoot: true)]
class LF_PirateRadioConfig
{
	[Attribute("0", UIWidgets.Auto, "Station frequency in kHz on the R148 grid (38000 to 54000, 200 steps), outside the gang range", params: "0 54000")]
	int m_iFrequencyKHz;

	[Attribute("", UIWidgets.EditBox, "Place id of the outpost (LF_Places kind `outpost`) that runs the station")]
	string m_sOutpostId;

	[Attribute("", UIWidgets.EditBox, "Id of the voiced dialogue (the dialogue index) whose lines are the recordings of the rows: a line answers each row's line key")]
	string m_sDialogueId;

	[Attribute("0", UIWidgets.Auto, "How far from the outpost the station is heard, in metres; 0 is nowhere", params: "0 20000")]
	float m_fRangeM;

	[Attribute("7", UIWidgets.Auto, "UTC weekday a boat week starts: 1 Monday to 7 Sunday. The hint changes on that day.", params: "1 7")]
	int m_iWeekStartWeekday;

	[Attribute("", UIWidgets.Object, "One coded line per boat week, read in turn")]
	ref array<ref LF_PirateRadioRow> m_aRows;
}

//------------------------------------------------------------------------------------------------
//! The station's pure rules: which boat week a unix second falls in and which row speaks that week.
//! No world and no clock; the caller passes the time. Ints stay exact (unix seconds fit until 2038).
class LF_PirateRadioRules
{
	static const int DAY_S = 86400;

	//------------------------------------------------------------------------------------------------
	//! \return The boat week a unix second falls in: whole weeks since the first one that began on
	//! `weekStartWeekday` (1 Monday to 7 Sunday, UTC). 1970-01-01 was a Thursday.
	static int WeekIndex(int unix, int weekStartWeekday)
	{
		int day = unix / DAY_S;
		int start = LF_Utils.ClampInt(weekStartWeekday, 1, 7);
		return (day + 3 - (start - 1) + 7) / 7;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when a listener is within `rangeM` metres of the station (a range of 0 or less reaches nobody).
	static bool InRange(vector listener, vector origin, float rangeM)
	{
		if (rangeM <= 0)
			return false;

		return vector.DistanceSq(listener, origin) <= rangeM * rangeM;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The row that speaks in a boat week (the rows take turns), or null for an empty list.
	static LF_PirateRadioRow RowForWeek(notnull array<ref LF_PirateRadioRow> rows, int weekIndex)
	{
		if (rows.IsEmpty())
			return null;

		return rows.Get(weekIndex % rows.Count());
	}
}

//------------------------------------------------------------------------------------------------
//! The north outpost's shortwave station. Any radio tuned to the pack's frequency hears the week's
//! coded line between songs. Server-side lookup only: `Hear` answers what a radio at a frequency
//! would get; playing it is the sound layer's job. Nothing is saved; the week comes from the clock.
class LF_PirateRadio
{
	static const string FEATURE = "Comms";

	protected static ref array<ref LF_PirateRadioRow> s_aRows;
	protected static int s_iFrequency;
	protected static string s_sOutpostId;
	protected static int s_iWeekStart = 7;
	protected static string s_sDialogueId;
	protected static float s_fRangeM;
	protected static bool s_bLoaded;
	protected static bool s_bTestOrigin;
	protected static vector s_vTestOrigin;
	protected static int s_iLoggedWeek = -1;
	protected static bool s_bWarnedSilent;
	protected static bool s_bWarnedNoOutpost;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aRows = null;
		s_iFrequency = 0;
		s_sOutpostId = "";
		s_iWeekStart = 7;
		s_sDialogueId = "";
		s_fRangeM = 0;
		s_bLoaded = false;
		s_bTestOrigin = false;
		s_vTestOrigin = vector.Zero;
		s_iLoggedWeek = -1;
		s_bWarnedSilent = false;
		s_bWarnedNoOutpost = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes these the station until ResetStatics.
	static void UseForTest(int frequencyKHz, array<ref LF_PirateRadioRow> rows, int weekStartWeekday = 7)
	{
		s_aRows = rows;
		if (!s_aRows)
			s_aRows = new array<ref LF_PirateRadioRow>();

		s_iFrequency = frequencyKHz;
		s_sOutpostId = "";
		s_iWeekStart = weekStartWeekday;
		s_sDialogueId = "";
		s_fRangeM = 0;
		s_bLoaded = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: where the station transmits from and how far, instead of the world's outpost and the pack's range.
	static void UseOriginForTest(vector origin, float rangeM)
	{
		s_bTestOrigin = true;
		s_vTestOrigin = origin;
		s_fRangeM = rangeM;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The station's frequency in kHz, 0 when the pack gives none.
	static int Frequency()
	{
		Load();
		return s_iFrequency;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the station transmits from: the pack's outpost, found by place id in LF_Places.
	//! \return False when the pack names none or the world has no such outpost.
	static bool StationOrigin(out vector origin)
	{
		Load();
		if (s_bTestOrigin)
		{
			origin = s_vTestOrigin;
			return true;
		}

		if (s_sOutpostId.IsEmpty())
			return false;

		return LF_Places.FindOrigin(LF_Outpost.PLACE_KIND, s_sOutpostId, origin);
	}

	//------------------------------------------------------------------------------------------------
	//! What a radio tuned to `frequencyKHz` hears now: the coded line key of the current boat week.
	//! \return Empty when the radio is on another frequency or the pack gave no rows (that case logs).
	static string Hear(int frequencyKHz, int unixNow)
	{
		Load();
		if (s_aRows.IsEmpty())
		{
			// A client asks twice a second: say it once.
			if (!s_bWarnedSilent)
				LF_Debug.Warn(FEATURE, "pirate radio is silent: the pack gave no hint rows");

			s_bWarnedSilent = true;
			return "";
		}

		if (s_iFrequency <= 0 || frequencyKHz != s_iFrequency)
			return "";

		int week = LF_PirateRadioRules.WeekIndex(unixNow, s_iWeekStart);
		LF_PirateRadioRow row = LF_PirateRadioRules.RowForWeek(s_aRows, week);
		if (week != s_iLoggedWeek)
			LF_Debug.Info(FEATURE, string.Format("pirate radio: week %1 plays row '%2'", week, row.m_sId));

		s_iLoggedWeek = week;
		return row.m_sLineKey;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The id of the voiced dialogue that holds the recordings of the lines, empty when the pack gives none.
	static string DialogueId()
	{
		Load();
		return s_sDialogueId;
	}

	//------------------------------------------------------------------------------------------------
	//! \return How far from the outpost the station is heard, in metres (0: nowhere).
	static float RangeM()
	{
		Load();
		return s_fRangeM;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a listener standing here is in reach of the station: inside the pack's range of the outpost
	//! that runs it. A world without that outpost (the DebugWorld) has no station to hear; that logs once.
	static bool Reaches(vector listener)
	{
		Load();
		vector origin;
		if (!StationOrigin(origin))
		{
			if (!s_bWarnedNoOutpost)
				LF_Debug.Warn(FEATURE, string.Format("pirate radio is silent here: this world has no outpost '%1' to transmit from", s_sOutpostId));

			s_bWarnedNoOutpost = true;
			return false;
		}

		return LF_PirateRadioRules.InRange(listener, origin, s_fRangeM);
	}

	//------------------------------------------------------------------------------------------------
	//! One line of evidence for the log: where the listener is, where the station is and the gap.
	//! The "plays" line carries it so a range report reads the numbers beside the verdict (#5578).
	static string ReachNote(vector listener)
	{
		vector origin;
		if (!StationOrigin(origin))
			return string.Format("listener at %1, no station origin here", listener);

		return string.Format("listener at %1, station at %2, %3 m apart (range %4 m)", listener, origin, vector.Distance(listener, origin), s_fRangeM);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Load()
	{
		if (s_bLoaded)
			return;

		s_bLoaded = true;
		s_aRows = new array<ref LF_PirateRadioRow>();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_PirateRadioConfig, FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_PirateRadioConfig overlay = LF_PirateRadioConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay)
				continue;

			if (overlay.m_iFrequencyKHz > 0)
				s_iFrequency = overlay.m_iFrequencyKHz;

			if (!overlay.m_sOutpostId.IsEmpty())
				s_sOutpostId = overlay.m_sOutpostId;

			if (!overlay.m_sDialogueId.IsEmpty())
				s_sDialogueId = overlay.m_sDialogueId;

			if (overlay.m_fRangeM > 0)
				s_fRangeM = overlay.m_fRangeM;

			s_iWeekStart = overlay.m_iWeekStartWeekday;
			if (!overlay.m_aRows)
				continue;

			foreach (LF_PirateRadioRow row : overlay.m_aRows)
			{
				if (!row)
					continue;

				string problem = row.Problem();
				if (!problem.IsEmpty())
				{
					LF_Debug.Error(FEATURE, string.Format("pirate radio row '%1' in %2 is unusable: %3", row.m_sId, names[i], problem));
					continue;
				}

				s_aRows.Insert(row);
			}

			LF_Debug.Info(FEATURE, string.Format("pirate radio: overlay %1 gave %2 rows", names[i], overlay.m_aRows.Count()));
		}
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PirateRadio's statics (LF_StaticReset finds it by reflection).
class LF_PirateRadio_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PirateRadio";
	}

	override void Apply()
	{
		LF_PirateRadio.ResetStatics();
	}
}
