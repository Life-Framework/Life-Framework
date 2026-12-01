// LF_NewspaperEditionTurf.c: the Courier's turf column (#5741, 0.5.0 IS-5). Server only.
//
// A gang that raises a village's turf pole (LF_TurfPoles publishes LF_OnTurfPoleRaised) becomes one public
// fact: which gang now holds which village. The next edition prints the week's holders, newest raise per
// village first:
//   "Who holds the villages: The Harbor Boys hold Meaux."
//
// PUBLIC FACTS ONLY (decision N31). A turf pole is a flag on a square, so the holder is public; the gang
// is named, never a member, and the event carries no player. The village name is the pole's id (the
// place slug) written as a name, so core holds no place name. The log is this week's raises, at most
// MAX_FACTS; a restart forgets it (the edition's save section does not keep it yet).

//------------------------------------------------------------------------------------------------
//! One raise of a turf pole. Plain values only.
class LF_NewspaperTurfFact
{
	//! The pole's id, which groups the facts of one village. Never printed.
	string m_sPoleId;
	//! The village, as printed.
	string m_sVillage;
	//! The gang that now holds it, as printed.
	string m_sGang;
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionTurfSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnTurfPoleRaised raised = LF_OnTurfPoleRaised.Cast(busEvent);
		if (!raised)
			return false;

		return LF_NewspaperEditionTurf.Capture(raised);
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionTurf
{
	static const string KEY_HEADLINE = "#LF-NewspaperTurf_Headline";
	static const string KEY_LINE = "#LF-NewspaperTurf_Line";
	static const string KEY_UNKNOWN_GANG = "#LF-NewspaperTurf_UnknownGang";
	static const int MAX_FACTS = 48; // lf-fixed: a week of raises across a handful of villages
	static const int MAX_LINES = 4; // lf-fixed: a few holders fit one column

	protected static ref array<ref LF_NewspaperTurfFact> s_aFacts;
	protected static ref LF_NewspaperEditionTurfSubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	static array<ref LF_NewspaperTurfFact> Facts()
	{
		if (!s_aFacts)
			s_aFacts = new array<ref LF_NewspaperTurfFact>();

		return s_aFacts;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listens for a pole raise. Called when the game starts.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Subscriber)
			s_Subscriber = new LF_NewspaperEditionTurfSubscriber();

		if (LF_EventBus.IsSubscribed(LF_OnTurfPoleRaised, s_Subscriber))
			return true;

		return LF_EventBus.Subscribe(LF_OnTurfPoleRaised, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the raise and queues a fresh page. A raise with no holder is no news. \return False on a broken event.
	static bool Capture(notnull LF_OnTurfPoleRaised raised)
	{
		if (raised.m_sPoleId.IsEmpty())
			return false;

		if (raised.m_sToOrgId.IsEmpty())
			return true;

		Note(raised.m_sPoleId, VillageName(raised.m_sPoleId), GangName(raised.m_sToOrgId), LF_NewspaperEdition.Now());
		LF_NewspaperEdition.SchedulePublish();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds one raise to the log, the oldest dropped past MAX_FACTS.
	static void Note(string poleId, string village, string gang, int unixTime)
	{
		LF_NewspaperTurfFact fact = new LF_NewspaperTurfFact();
		fact.m_sPoleId = poleId;
		fact.m_sVillage = village;
		fact.m_sGang = gang;
		fact.m_iUnixTime = unixTime;

		array<ref LF_NewspaperTurfFact> facts = Facts();
		facts.Insert(fact);
		while (facts.Count() > MAX_FACTS)
			facts.RemoveOrdered(0);

		LF_Debug.Info(LF_Newspaper.FEATURE, string.Format("turf column noted: %1 raised by %2", poleId, gang));
	}

	//------------------------------------------------------------------------------------------------
	//! The gang's name as the register has it; a neutral word for a gang that no longer exists.
	static string GangName(string orgId)
	{
		LF_Organization org = LF_OrganizationManager.Get(orgId);
		if (org && !org.GetName().IsEmpty())
			return org.GetName();

		return LF_Terms.Text(KEY_UNKNOWN_GANG);
	}

	//------------------------------------------------------------------------------------------------
	//! The village a pole stands in: the pole id (a place slug) written as a name ("entre-deux" reads
	//! "Entre-Deux"). Core holds no place names; the pack's slugs are the names.
	static string VillageName(string poleId)
	{
		return Capitalised(poleId);
	}

	//------------------------------------------------------------------------------------------------
	//! "entre-deux" to "Entre-Deux": each word of the slug starts with a capital.
	static string Capitalised(string slug)
	{
		string name;
		bool startOfWord = true;
		for (int i = 0; i < slug.Length(); i++)
		{
			string letter = slug.Get(i);
			if (startOfWord)
				letter.ToUpper();

			name += letter;
			startOfWord = letter == "-" || letter == " ";
		}

		return name;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the newest raise of each village in \p week, newest first, at most \p maxLines.
	static void Holders(array<ref LF_NewspaperTurfFact> facts, int week, int maxLines, notnull array<ref LF_NewspaperTurfFact> outRows)
	{
		if (!facts)
			return;

		array<string> seen = {};
		for (int i = facts.Count() - 1; i >= 0; i--)
		{
			LF_NewspaperTurfFact fact = facts[i];
			if (!fact || LF_NewspaperEdition.WeekOf(fact.m_iUnixTime) != week || seen.Find(fact.m_sPoleId) >= 0)
				continue;

			seen.Insert(fact.m_sPoleId);
			outRows.Insert(fact);
			if (outRows.Count() >= maxLines)
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the column body, one line per held village. Empty when no pole was raised this week.
	static string Body(array<ref LF_NewspaperTurfFact> facts, int week)
	{
		array<ref LF_NewspaperTurfFact> rows = {};
		Holders(facts, week, MAX_LINES, rows);
		string body;
		foreach (LF_NewspaperTurfFact row : rows)
		{
			if (!body.IsEmpty())
				body += "|";

			body += LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_LINE, row.m_sGang, row.m_sVillage));
		}

		return body;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: adds the week's turf column to \p issue when there is room on the sheet. Nothing happens when
	//! no pole was raised this week.
	static bool AddStory(LF_NewspaperIssue issue, int week)
	{
		return AddStoryFrom(issue, Facts(), week);
	}

	//------------------------------------------------------------------------------------------------
	static bool AddStoryFrom(LF_NewspaperIssue issue, array<ref LF_NewspaperTurfFact> facts, int week)
	{
		if (!issue || issue.m_aStories.Count() >= LF_Newspaper.MAX_STORIES)
			return false;

		string body = Body(facts, week);
		if (body.IsEmpty())
			return false;

		issue.AddStory(LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_HEADLINE)), body);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: empty the log; the bus subscription stays.
	static void ForgetFacts()
	{
		s_aFacts = null;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aFacts = null;
		s_Subscriber = null;
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionTurf_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_NewspaperEditionTurf";
	}

	override void Apply()
	{
		LF_NewspaperEditionTurf.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		if (Replication.IsServer())
			LF_NewspaperEditionTurf.EnsureSubscribed();
	}
}
