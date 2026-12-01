// LF_NewspaperEditionPrison.c: the Courier's prison column (#5741, 0.5.0 IS-5). Server only.
//
// Every prisoner moved to the Correctional Center (LF_Custody.StartTransfer publishes LF_OnPrisonTransferred)
// is one public fact: that it happened. The next edition prints how many were sent this week:
//   "Sent to the Correctional Center: 3 prisoners were moved to the Correctional Center this week."
//
// PUBLIC FACTS ONLY (decision N31). The event carries no prisoner, no officer and no sentence, so this
// file cannot print a name: the line holds a head count and nothing else. The log is this week's
// transfers, at most MAX_FACTS; a restart forgets it (the edition's save section does not keep it yet).

//------------------------------------------------------------------------------------------------
//! One transfer. Plain values only.
class LF_NewspaperPrisonFact
{
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionPrisonSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnPrisonTransferred transferred = LF_OnPrisonTransferred.Cast(busEvent);
		if (!transferred)
			return false;

		return LF_NewspaperEditionPrison.Capture();
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionPrison
{
	static const string KEY_HEADLINE = "#LF-NewspaperPrison_Headline";
	static const string KEY_LINE_ONE = "#LF-NewspaperPrison_LineOne";
	static const string KEY_LINE_MANY = "#LF-NewspaperPrison_LineMany";
	static const int MAX_FACTS = 200; // lf-fixed: a week of transfers on a busy server, a few hundred bytes

	protected static ref array<ref LF_NewspaperPrisonFact> s_aFacts;
	protected static ref LF_NewspaperEditionPrisonSubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	static array<ref LF_NewspaperPrisonFact> Facts()
	{
		if (!s_aFacts)
			s_aFacts = new array<ref LF_NewspaperPrisonFact>();

		return s_aFacts;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listens for a transfer to the Correctional Center. Called when the game starts.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Subscriber)
			s_Subscriber = new LF_NewspaperEditionPrisonSubscriber();

		if (LF_EventBus.IsSubscribed(LF_OnPrisonTransferred, s_Subscriber))
			return true;

		return LF_EventBus.Subscribe(LF_OnPrisonTransferred, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the transfer and queues a fresh page.
	static bool Capture()
	{
		Note(LF_NewspaperEdition.Now());
		LF_NewspaperEdition.SchedulePublish();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds one transfer to the log, the oldest dropped past MAX_FACTS.
	static void Note(int unixTime)
	{
		LF_NewspaperPrisonFact fact = new LF_NewspaperPrisonFact();
		fact.m_iUnixTime = unixTime;
		array<ref LF_NewspaperPrisonFact> facts = Facts();
		facts.Insert(fact);
		while (facts.Count() > MAX_FACTS)
			facts.RemoveOrdered(0);

		LF_Debug.Info(LF_Newspaper.FEATURE, string.Format("prison column noted: %1 transfer(s) logged", facts.Count()));
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: how many of \p facts fall in \p week.
	static int CountIn(array<ref LF_NewspaperPrisonFact> facts, int week)
	{
		if (!facts)
			return 0;

		int count;
		foreach (LF_NewspaperPrisonFact fact : facts)
		{
			if (fact && LF_NewspaperEdition.WeekOf(fact.m_iUnixTime) == week)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the one line under the headline. Empty when nobody was sent.
	static string Body(int count)
	{
		if (count <= 0)
			return string.Empty;

		if (count == 1)
			return LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_LINE_ONE));

		return LF_NewspaperEdition.Clean(LF_Terms.Text(KEY_LINE_MANY, count.ToString()));
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: adds the week's prison column to \p issue when there is room on the sheet. Nothing happens
	//! when the week sent nobody.
	static bool AddStory(LF_NewspaperIssue issue, int week)
	{
		return AddStoryFrom(issue, Facts(), week);
	}

	//------------------------------------------------------------------------------------------------
	static bool AddStoryFrom(LF_NewspaperIssue issue, array<ref LF_NewspaperPrisonFact> facts, int week)
	{
		if (!issue || issue.m_aStories.Count() >= LF_Newspaper.MAX_STORIES)
			return false;

		string body = Body(CountIn(facts, week));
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
class LF_NewspaperEditionPrison_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_NewspaperEditionPrison";
	}

	override void Apply()
	{
		LF_NewspaperEditionPrison.ResetStatics();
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
			LF_NewspaperEditionPrison.EnsureSubscribed();
	}
}
