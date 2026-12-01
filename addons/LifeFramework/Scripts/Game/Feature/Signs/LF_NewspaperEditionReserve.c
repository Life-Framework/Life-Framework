// LF_NewspaperEditionReserve.c: the Courier's reserve depot story (RV-13, #5709). Server only.
//
// A reserve run that ends (LF_ReserveJob.End publishes LF_OnReserveRunEnded) becomes one public fact: how
// it ended and how many robbers it started with. The next edition leads with it:
//   escaped  "Reserve depot hit; police seek four"
//   failed   "Robbers taken at the reserve depot"
// A run that was called off or expired prints nothing: no robbery happened.
//
// PUBLIC FACTS ONLY (decision N31). The event carries no gang id and no player, so this file cannot print
// a robber: the headline and line hold the crew count and nothing else. The log is this week's runs, at
// most MAX_FACTS; a restart forgets it (the edition's save section does not keep it yet).

//------------------------------------------------------------------------------------------------
//! One finished reserve run. Plain values only.
class LF_NewspaperReserveFact
{
	LF_EReserveOutcome m_eOutcome;
	int m_iCrewSize;
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionReserveSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnReserveRunEnded ended = LF_OnReserveRunEnded.Cast(busEvent);
		if (!ended)
			return false;

		return LF_NewspaperEditionReserve.Capture(ended);
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionReserve
{
	static const string KEY_HIT_HEADLINE = "#LF-NewspaperReserve_HitHeadline";
	static const string KEY_HIT_LINE = "#LF-NewspaperReserve_HitLine";
	static const string KEY_TAKEN_HEADLINE = "#LF-NewspaperReserve_TakenHeadline";
	static const string KEY_TAKEN_LINE = "#LF-NewspaperReserve_TakenLine";
	//! The id, without the '#': the key is this plus the count (one to nine).
	static const string COUNT_ID_PREFIX = "LF-NewspaperReserve_Count_";
	static const int MAX_FACTS = 8; // lf-fixed: one run a day, so a week holds seven

	protected static ref array<ref LF_NewspaperReserveFact> s_aFacts;
	protected static ref LF_NewspaperEditionReserveSubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	static array<ref LF_NewspaperReserveFact> Facts()
	{
		if (!s_aFacts)
			s_aFacts = new array<ref LF_NewspaperReserveFact>();

		return s_aFacts;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listens for the end of a reserve run. Called when the game starts.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Subscriber)
			s_Subscriber = new LF_NewspaperEditionReserveSubscriber();

		if (LF_EventBus.IsSubscribed(LF_OnReserveRunEnded, s_Subscriber))
			return true;

		return LF_EventBus.Subscribe(LF_OnReserveRunEnded, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	//! Only a run that ended in a robbery attempt is news.
	static bool IsPrintable(LF_EReserveOutcome outcome)
	{
		return outcome == LF_EReserveOutcome.ESCAPED || outcome == LF_EReserveOutcome.FAILED;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the run and queues a fresh page. \return False on a broken event.
	static bool Capture(notnull LF_OnReserveRunEnded ended)
	{
		LF_EReserveOutcome outcome = ended.m_iOutcome;
		if (!IsPrintable(outcome))
		{
			LF_Debug.Info(LF_Newspaper.FEATURE, string.Format("reserve run ended %1: not news", typename.EnumToString(LF_EReserveOutcome, outcome)));
			return true;
		}

		Note(outcome, ended.m_iCrewSize, LF_NewspaperEdition.Now());
		LF_NewspaperEdition.SchedulePublish();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds one run to the log, oldest dropped past MAX_FACTS.
	static void Note(LF_EReserveOutcome outcome, int crewSize, int unixTime)
	{
		LF_NewspaperReserveFact fact = new LF_NewspaperReserveFact();
		fact.m_eOutcome = outcome;
		fact.m_iCrewSize = LF_Utils.MaxInt(crewSize, 0);
		fact.m_iUnixTime = unixTime;

		array<ref LF_NewspaperReserveFact> facts = Facts();
		facts.Insert(fact);
		while (facts.Count() > MAX_FACTS)
			facts.RemoveOrdered(0);

		LF_Debug.Info(LF_Newspaper.FEATURE, string.Format("reserve story noted: %1, crew %2", typename.EnumToString(LF_EReserveOutcome, outcome), fact.m_iCrewSize));
	}

	//------------------------------------------------------------------------------------------------
	//! The crew size as a word for one to nine, else the digits.
	static string CountWord(int count)
	{
		if (count >= 1 && count <= 9)
			return LF_Terms.Text("#" + COUNT_ID_PREFIX + count.ToString());

		return count.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the headline of a run, already read as text. Empty for a run that is not news.
	static string Headline(LF_EReserveOutcome outcome, int crewSize)
	{
		if (outcome == LF_EReserveOutcome.ESCAPED)
			return LF_Terms.Text(KEY_HIT_HEADLINE, CountWord(crewSize));

		if (outcome == LF_EReserveOutcome.FAILED)
			return LF_Terms.Text(KEY_TAKEN_HEADLINE);

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the one line under the headline. Empty for a run that is not news.
	static string Body(LF_EReserveOutcome outcome, int crewSize)
	{
		if (outcome == LF_EReserveOutcome.ESCAPED)
			return LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_HIT_LINE, CountWord(crewSize)));

		if (outcome == LF_EReserveOutcome.FAILED)
			return LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_TAKEN_LINE, CountWord(crewSize)));

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the newest run of \p week from \p facts, or null.
	static LF_NewspaperReserveFact Latest(array<ref LF_NewspaperReserveFact> facts, int week)
	{
		if (!facts)
			return null;

		for (int i = facts.Count() - 1; i >= 0; i--)
		{
			LF_NewspaperReserveFact fact = facts[i];
			if (fact && IsPrintable(fact.m_eOutcome) && LF_NewspaperEdition.WeekOf(fact.m_iUnixTime) == week)
				return fact;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: puts the week's newest reserve story first on \p issue, pushing the last story off when the
	//! page is full. Nothing happens when the week had no reserve run.
	static bool AddStory(LF_NewspaperIssue issue, int week)
	{
		return AddStoryFrom(issue, Facts(), week);
	}

	//------------------------------------------------------------------------------------------------
	static bool AddStoryFrom(LF_NewspaperIssue issue, array<ref LF_NewspaperReserveFact> facts, int week)
	{
		if (!issue)
			return false;

		LF_NewspaperReserveFact fact = Latest(facts, week);
		if (!fact)
			return false;

		string headline = Headline(fact.m_eOutcome, fact.m_iCrewSize);
		if (headline.IsEmpty())
			return false;

		issue.AddStory(LF_NewspaperEdition.Clean(headline), Body(fact.m_eOutcome, fact.m_iCrewSize));
		int last = issue.m_aStories.Count() - 1;
		LF_NewspaperStory lead = issue.m_aStories[last];
		issue.m_aStories.RemoveOrdered(last);
		issue.m_aStories.InsertAt(lead, 0);
		while (issue.m_aStories.Count() > LF_Newspaper.MAX_STORIES)
			issue.m_aStories.RemoveOrdered(issue.m_aStories.Count() - 1);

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
class LF_NewspaperEditionReserve_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_NewspaperEditionReserve";
	}

	override void Apply()
	{
		LF_NewspaperEditionReserve.ResetStatics();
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
			LF_NewspaperEditionReserve.EnsureSubscribed();
	}
}
