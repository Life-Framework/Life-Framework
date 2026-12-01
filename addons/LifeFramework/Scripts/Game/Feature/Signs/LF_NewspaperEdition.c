// LF_NewspaperEdition.c: the weekly front page builder (WO-W2.2, decision N31). Server only.
//
// The server keeps a log of this week's public facts, fed by the event bus: arrests (LF_OnArrested),
// rewards and new businesses (LF_OnMoneyMoved with a reason a section lists), market prices
// (LF_OnMarketPriceMoved) and crimes reported (LF_OnCrimeCommitted, printed with no name). After each
// fact it rebuilds the front page from LF_NewspaperSections.conf and publishes it with
// LF_Newspaper.SetCurrent, then sends the words to every client (the game mode's RpcDo_NewspaperEdition).
//
// PUBLIC FACTS ONLY. The log never subscribes to a wanted report, a suspect, a witness, a fence sale,
// a hideout or the crime record: an open case and a hidden record never enter it. Build refuses any
// fact whose kind is not printable even if one does, and prints a name only for arrests, rewards and
// openings. A crime fact never stores who did it. The week is unix time / 7 days; a restart forgets
// the log until the save section (WO-W2.3) keeps it.

//------------------------------------------------------------------------------------------------
//! One public fact of the week. Plain values only.
class LF_NewspaperFact
{
	LF_ENewspaperFact m_eKind;
	//! The character name printed, already resolved on the server. Empty: printed with no name.
	string m_sName;
	//! The detail printed (an offence key, a good's name, a money reason).
	string m_sDetail;
	//! What the fact groups by: the character uid, the good, the offence. Never printed.
	string m_sKey;
	int m_iAmount;
	int m_iAmount2;
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		return LF_NewspaperEdition.Capture(busEvent);
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEdition
{
	static const int WEEK_SECONDS = 604800; // lf-fixed: the Courier is a weekly
	//! The log keeps at most this many facts; the oldest go first.
	static const int MAX_FACTS = 400; // lf-fixed: a week of a busy server, a few KB
	static const string KEY_DATELINE = "#LF-NewspaperEdition_Dateline";
	static const string KEY_SOMEONE = "#LF-NewspaperEdition_Someone";

	protected static ref array<ref LF_NewspaperFact> s_aFacts;
	protected static ref LF_NewspaperEditionSubscriber s_Subscriber;
	protected static int s_iWeek = -1;
	protected static bool s_bPublishQueued;
	protected static bool s_bSeeded;
	static const string KEY_LEASE_GROUP = "lease";	// lf-fixed: the one group every lease line sums into
	static const string KEY_ROB_PLACE_FUEL = "#LF-NewspaperEdition_RobPlace_Fuel";
	static const string KEY_ROB_PLACE_SHOP = "#LF-NewspaperEdition_RobPlace_Shop";
	static const string KEY_ROB_PLACE_BANK = "#LF-NewspaperEdition_RobPlace_Bank";
	static const string KEY_ROB_PLACE_TILL = "#LF-NewspaperEdition_RobPlace_Till";
	static const string KEY_HIRING_HEADLINE ="#LF-NewspaperEdition_HiringHeadline";
	static const string KEY_HIRING_LINE = "#LF-NewspaperEdition_HiringLine";
	static const string KEY_MARKET_FLAT = "#LF-NewspaperEdition_MarketLineFlat";
	static const string KEY_MARKET_HEADLINE = "#LF-NewspaperEdition_MarketHeadline";
	static const int SEED_MAX_LINES = 4; // lf-fixed: a first page of a few lines per story
	static const int PUBLISH_DELAY_MS = 30000; // lf-fixed: a fresh page every half minute at most
	//! Tests freeze the clock; 0 reads System.GetUnixTime.
	protected static int s_iClockOverride;

	//------------------------------------------------------------------------------------------------
	static int Now()
	{
		if (s_iClockOverride > 0)
			return s_iClockOverride;

		return System.GetUnixTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: pin the clock (0 lets it run).
	static void SetClock(int unixTime)
	{
		s_iClockOverride = unixTime;
	}

	//------------------------------------------------------------------------------------------------
	//! The week a unix time falls in.
	static int WeekOf(int unixTime)
	{
		return unixTime / WEEK_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_NewspaperFact> Facts()
	{
		if (!s_aFacts)
			s_aFacts = new array<ref LF_NewspaperFact>();

		return s_aFacts;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: subscribes the log to its public sources once. Called when the game starts.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Subscriber)
			s_Subscriber = new LF_NewspaperEditionSubscriber();

		// Each source on its own: a bus reset drops our subscriptions while another feature may already
		// listen to the same event, so a count of subscribers proves nothing about ours.
		bool ok = SubscribeTo(LF_OnArrested);
		ok = SubscribeTo(LF_OnMoneyMoved) && ok;
		ok = SubscribeTo(LF_OnMarketPriceMoved) && ok;
		ok = SubscribeTo(LF_OnCrimeCommitted) && ok;
		ok = SubscribeTo(LF_OnPrisonBreakSettled) && ok;
		ok = SubscribeTo(LF_OnCrewRobStarted) && ok;
		ok = SubscribeTo(LF_OnHideoutLeased) && ok;
		ok = SubscribeTo(LF_OnContrabandFound) && ok;
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool SubscribeTo(typename eventType)
	{
		if (LF_EventBus.IsSubscribed(eventType, s_Subscriber))
			return true;

		return LF_EventBus.Subscribe(eventType, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	//! Only these kinds are ever printed.
	static bool IsPrintable(LF_ENewspaperFact kind)
	{
		return kind == LF_ENewspaperFact.ARREST || kind == LF_ENewspaperFact.REWARD || kind == LF_ENewspaperFact.OPENING
			|| kind == LF_ENewspaperFact.MARKET || kind == LF_ENewspaperFact.CRIME
			|| kind == LF_ENewspaperFact.PRISON_BREAK || kind == LF_ENewspaperFact.CREW_ROBBERY
			|| kind == LF_ENewspaperFact.LEASE || kind == LF_ENewspaperFact.CONTRABAND;
	}

	//------------------------------------------------------------------------------------------------
	//! Only these kinds may print a character's name (N31: arrests, rewards, openings).
	static bool NameAllowed(LF_ENewspaperFact kind)
	{
		return kind == LF_ENewspaperFact.ARREST || kind == LF_ENewspaperFact.REWARD || kind == LF_ENewspaperFact.OPENING;
	}

	//------------------------------------------------------------------------------------------------
	//! Turns one bus event into a fact, when it is a public one. \return False on a broken event.
	static bool Capture(LF_Event busEvent)
	{
		LF_NewspaperFact fact = FactFor(busEvent, LF_NewspaperSectionsConfig.Get());
		if (!fact)
			return true;

		Note(fact);
		SchedulePublish();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One rebuild and one broadcast per PUBLISH_DELAY_MS however many facts came in (a run of market
	//! sales would otherwise send the page to every client per sale).
	static void SchedulePublish()
	{
		if (s_bPublishQueued)
			return;

		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (!queue)
		{
			Publish();
			return;
		}

		s_bPublishQueued = true;
		queue.CallLater(PublishQueued, PUBLISH_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected static void PublishQueued()
	{
		s_bPublishQueued = false;
		Publish();
	}

	//------------------------------------------------------------------------------------------------
	//! The fact a bus event stands for, or null when it is not one the edition prints.
	static LF_NewspaperFact FactFor(LF_Event busEvent, LF_NewspaperSectionsConfig config)
	{
		LF_OnArrested arrested = LF_OnArrested.Cast(busEvent);
		if (arrested)
		{
			if (arrested.m_sPlayerUid.IsEmpty())
				return null;

			return Make(LF_ENewspaperFact.ARREST, arrested.m_sPlayerUid, LF_PlayerInteraction.DisplayName(arrested.m_sPlayerUid), "", LF_Utils.MaxInt(arrested.m_iSentenceSeconds / 60, 1), 0);
		}

		LF_OnCrimeCommitted crime = LF_OnCrimeCommitted.Cast(busEvent);
		if (crime)
		{
			// The offence only: who did it is an open case, so it is never kept.
			if (crime.m_sOffence.IsEmpty())
				return null;

			return Make(LF_ENewspaperFact.CRIME, crime.m_sOffence, "", crime.m_sOffence, 1, 0);
		}

		// Count-only columns (#5245): never a character, a hideout id or a hidden place.
		LF_OnPrisonBreakSettled prisonBreak = LF_OnPrisonBreakSettled.Cast(busEvent);
		if (prisonBreak)
		{
			if (prisonBreak.m_iAway + prisonBreak.m_iBack <= 0)
				return null;

			// Each break is its own line: the key is the time, never a prisoner.
			return Make(LF_ENewspaperFact.PRISON_BREAK, Now().ToString(), "", "", prisonBreak.m_iAway, prisonBreak.m_iBack);
		}

		LF_OnCrewRobStarted crewRob = LF_OnCrewRobStarted.Cast(busEvent);
		if (crewRob)
		{
			if (crewRob.m_iCrewSize <= 0)
				return null;

			return Make(LF_ENewspaperFact.CREW_ROBBERY, Now().ToString(), "", RobPlaceKey(crewRob.m_sAlarmKind), crewRob.m_iCrewSize, 0);
		}

		LF_OnHideoutLeased leased = LF_OnHideoutLeased.Cast(busEvent);
		if (leased)
		{
			// One counted line: the site and the organisation are never kept.
			return Make(LF_ENewspaperFact.LEASE, KEY_LEASE_GROUP, "", "", 1, 0);
		}

		LF_OnContrabandFound contraband = LF_OnContrabandFound.Cast(busEvent);
		if (contraband)
		{
			if (contraband.m_iUnits <= 0 || contraband.m_sListing.IsEmpty())
				return null;

			return Make(LF_ENewspaperFact.CONTRABAND, contraband.m_sListing, "", contraband.m_sListing, contraband.m_iUnits, 0);
		}

		LF_OnMarketPriceMoved market = LF_OnMarketPriceMoved.Cast(busEvent);
		if (market)
		{
			if (market.m_sGood.IsEmpty() || market.m_iOldPrice == market.m_iNewPrice)
				return null;

			return Make(LF_ENewspaperFact.MARKET, market.m_sGood, "", LF_GatherAction.ItemName(market.m_sGood), market.m_iOldPrice, market.m_iNewPrice);
		}

		LF_OnMoneyMoved money = LF_OnMoneyMoved.Cast(busEvent);
		if (money && config)
		{
			if (money.m_sPlayerUid.IsEmpty() || money.m_iAmount <= 0)
				return null;

			foreach (LF_NewspaperSectionDef section : config.m_aSections)
			{
				if (!section || !section.m_aSources || section.m_aSources.Find(money.m_sSource) < 0)
					continue;

				if (section.m_eKind != LF_ENewspaperFact.REWARD && section.m_eKind != LF_ENewspaperFact.OPENING)
					continue;

				// A reward is money in; an opening is the buyer paying. One side of each move counts.
				if (section.m_eKind == LF_ENewspaperFact.REWARD && !money.m_sAccount.IsEmpty() && !money.m_bCredit)
					continue;

				if (section.m_eKind == LF_ENewspaperFact.OPENING && !money.m_sAccount.IsEmpty() && money.m_bCredit)
					continue;

				return Make(section.m_eKind, money.m_sPlayerUid, LF_PlayerInteraction.DisplayName(money.m_sPlayerUid), money.m_sSource, money.m_iAmount, 0);
			}
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The string key of the kind of place a crew robbery hit, from the till's alarm kind. An unknown kind
	//! reads as a till, so a pack alarm never prints its own id.
	static string RobPlaceKey(string alarmKind)
	{
		if (alarmKind == "fuel")
			return KEY_ROB_PLACE_FUEL;

		// `store` is the default kind of a plain till (LF_RobAction) and of a store safe.
		if (alarmKind == "shopbell" || alarmKind == "store")
			return KEY_ROB_PLACE_SHOP;

		if (alarmKind == "bank")
			return KEY_ROB_PLACE_BANK;

		return KEY_ROB_PLACE_TILL;
	}

	//------------------------------------------------------------------------------------------------
	static LF_NewspaperFact Make(LF_ENewspaperFact kind, string key, string name, string detail, int amount, int amount2)
	{
		LF_NewspaperFact fact = new LF_NewspaperFact();
		fact.m_eKind = kind;
		fact.m_sKey = key;
		if (NameAllowed(kind))
			fact.m_sName = name;

		fact.m_sDetail = detail;
		fact.m_iAmount = amount;
		fact.m_iAmount2 = amount2;
		fact.m_iUnixTime = Now();
		return fact;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds a fact to the log, dropping last week's facts and the oldest past MAX_FACTS.
	static void Note(LF_NewspaperFact fact)
	{
		if (!fact)
			return;

		array<ref LF_NewspaperFact> facts = Facts();
		int week = WeekOf(Now());
		if (week != s_iWeek)
		{
			for (int i = facts.Count() - 1; i >= 0; i--)
			{
				if (!facts[i] || WeekOf(facts[i].m_iUnixTime) != week)
					facts.Remove(i);
			}

			s_iWeek = week;
		}

		facts.Insert(fact);
		while (facts.Count() > MAX_FACTS)
			facts.RemoveOrdered(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the front page for one week from a list of facts. A section prints one story with a line
	//! per fact (or per person, good or offence, summed), newest groups first, at most m_iMaxLines.
	//! A section with no facts this week is left off; with none at all the page keeps the placeholder.
	static LF_NewspaperIssue Build(array<ref LF_NewspaperFact> facts, int week, LF_NewspaperSectionsConfig config)
	{
		LF_NewspaperIssue issue = new LF_NewspaperIssue();
		issue.m_sMasthead = LF_Newspaper.KEY_MASTHEAD;
		issue.m_sDateline = LF_Terms.Text(KEY_DATELINE, WeekNumber(week).ToString());
		if (!facts || !config || !config.m_aSections)
			return issue;

		foreach (LF_NewspaperSectionDef section : config.m_aSections)
		{
			if (!section || !IsPrintable(section.m_eKind))
				continue;

			string body = SectionBody(facts, week, section);
			if (body.IsEmpty())
				continue;

			issue.AddStory(section.m_sHeadline, body);
		}

		// #5741: the turf and prison columns take the slots the section stories leave.
		LF_NewspaperEditionTurf.AddStory(issue, week);
		LF_NewspaperEditionPrison.AddStory(issue, week);
		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! Week of the year printed in the dateline, 1 to 53.
	static int WeekNumber(int week)
	{
		// Unix week 0 began on a Thursday, 1 Jan 1970; 52.18 weeks a year is close enough for a dateline.
		int days = week * 7;
		int dayOfYear = days - (days / 1461) * 1461; // lf-fixed: days in four years
		if (dayOfYear >= 365)
			dayOfYear = (dayOfYear - 365) - ((dayOfYear - 365) / 365) * 365;

		return dayOfYear / 7 + 1;
	}

	//------------------------------------------------------------------------------------------------
	protected static string SectionBody(array<ref LF_NewspaperFact> facts, int week, LF_NewspaperSectionDef section)
	{
		// Group by key, newest last seen first.
		array<string> keys = {};
		array<ref LF_NewspaperFact> rows = {};
		for (int i = facts.Count() - 1; i >= 0; i--)
		{
			LF_NewspaperFact fact = facts[i];
			if (!fact || fact.m_eKind != section.m_eKind || !IsPrintable(fact.m_eKind) || WeekOf(fact.m_iUnixTime) != week)
				continue;

			int at = keys.Find(fact.m_sKey);
			if (at < 0)
			{
				keys.Insert(fact.m_sKey);
				LF_NewspaperFact row = new LF_NewspaperFact();
				row.m_eKind = fact.m_eKind;
				row.m_sName = fact.m_sName;
				row.m_sDetail = fact.m_sDetail;
				row.m_iAmount = fact.m_iAmount;
				row.m_iAmount2 = fact.m_iAmount2;
				rows.Insert(row);
				continue;
			}

			// Walking back in time: a market row keeps its newest price and takes the oldest start price.
			if (fact.m_eKind == LF_ENewspaperFact.MARKET)
				rows[at].m_iAmount = fact.m_iAmount;
			else if (fact.m_eKind != LF_ENewspaperFact.PRISON_BREAK && fact.m_eKind != LF_ENewspaperFact.CREW_ROBBERY)
				rows[at].m_iAmount = rows[at].m_iAmount + fact.m_iAmount;
		}

		string body;
		int printed;
		foreach (LF_NewspaperFact row : rows)
		{
			if (printed >= LF_Utils.MaxInt(section.m_iMaxLines, 1))
				break;

			if (row.m_eKind == LF_ENewspaperFact.MARKET && row.m_iAmount == row.m_iAmount2)
				continue;

			string line = Line(section, row);
			if (line.IsEmpty())
				continue;

			if (!body.IsEmpty())
				body += "|";

			body += line;
			printed++;
		}

		return body;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Line(LF_NewspaperSectionDef section, LF_NewspaperFact row)
	{
		string detail = row.m_sDetail;
		if (LF_SignCatalog.IsKey(detail))
			detail = LF_Terms.Text(detail);

		string amount = row.m_iAmount.ToString();
		string amount2 = row.m_iAmount2.ToString();
		if (row.m_eKind == LF_ENewspaperFact.REWARD || row.m_eKind == LF_ENewspaperFact.OPENING || row.m_eKind == LF_ENewspaperFact.MARKET)
		{
			amount = Money(row.m_iAmount);
			amount2 = Money(row.m_iAmount2);
		}

		string name = row.m_sName;
		if (!section.m_bNames || !NameAllowed(row.m_eKind))
			name = string.Empty;

		string template = section.m_sLine;
		if (name.IsEmpty())
		{
			template = section.m_sLineNoName;
			if (template.IsEmpty())
			{
				template = section.m_sLine;
				name = LF_Terms.Text(KEY_SOMEONE);
			}
		}

		if (template.IsEmpty())
			return string.Empty;

		// %1 name, %2 detail, %3 amount, %4 second amount.
		return LF_Terms.Text(template, Clean(name), Clean(detail), Clean(amount), Clean(amount2));
	}

	//------------------------------------------------------------------------------------------------
	//! "$1,250".
	static string Money(int amount)
	{
		return LF_MoneyFormat.FormatMoney(LF_Utils.MaxInt(amount, 0));
	}

	//------------------------------------------------------------------------------------------------
	//! A printed value never carries markup or the edition wire's separators.
	static string Clean(string value)
	{
		string text = value;
		text.Replace("<", "");
		text.Replace(">", "");
		text.Replace("\n", " ");
		text.Replace("|", "/");
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! True once the world start printed a first edition and no fact has replaced it.
	static bool IsSeeded()
	{
		return s_bSeeded;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the first edition of a fresh world, with no fact in the log: this week's openings (the job
	//! tracks a newcomer can start at once) and the market's standing prices. Names nobody, keeps no fact.
	static LF_NewspaperIssue BuildFirstEdition(int week)
	{
		LF_NewspaperIssue issue = new LF_NewspaperIssue();
		issue.m_sMasthead = LF_Newspaper.KEY_MASTHEAD;
		issue.m_sDateline = LF_Terms.Text(KEY_DATELINE, WeekNumber(week).ToString());

		string openings = HiringBody();
		if (!openings.IsEmpty())
			issue.AddStory(KEY_HIRING_HEADLINE, openings);

		string shops = ShopsBody();
		if (!shops.IsEmpty())
			issue.AddStory(LF_NewspaperEditionShops.KEY_HEADLINE, shops);

		string prices = PricesBody();
		if (!prices.IsEmpty())
			issue.AddStory(KEY_MARKET_HEADLINE, prices);

		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! The job tracks a newcomer can start at once, one line each. Empty when the config names none.
	static string HiringBody()
	{
		string openings;
		int printed;
		LF_JobsConfig jobs = LF_JobsConfig.Get();
		if (!jobs || !jobs.m_aTracks)
			return openings;

		foreach (LF_JobTrackDef track : jobs.m_aTracks)
		{
			if (!track || printed >= SEED_MAX_LINES)
				break;

			string nameKey = LF_ItemCatalogue.JobNameKey(track.m_sJob);
			if (nameKey == "#LF-Job_Name_Unknown")
				continue;

			if (!openings.IsEmpty())
				openings += "|";

			openings += LF_Terms.Text(KEY_HIRING_LINE, "", Clean(LF_Terms.Text(nameKey)));
			printed++;
		}

		return openings;
	}

	//------------------------------------------------------------------------------------------------
	//! Shops a newcomer can use, found through LF_Places (#5368). Empty when the map has none.
	static string ShopsBody()
	{
		array<ref LF_NewspaperShopRow> shopRows = {};
		LF_NewspaperEditionShops.Gather(shopRows);
		return LF_NewspaperEditionShops.Body(shopRows, LF_NewspaperEditionShops.MAX_LINES);
	}

	//------------------------------------------------------------------------------------------------
	//! The market's standing prices at the current clock, one line per good. Empty when there is no market.
	static string PricesBody()
	{
		string prices;
		int printed;
		LF_MarketConfig market = LF_MarketConfig.Get();
		if (!market || !market.m_aGoods)
			return prices;

		foreach (LF_MarketGoodDef good : market.m_aGoods)
		{
			if (!good || printed >= SEED_MAX_LINES)
				break;

			int price = LF_MarketBook.CurrentPriceAt(good.m_sGood, Now());
			if (price <= 0)
				price = good.m_iBase; // a market that does not follow the curve pays its fixed base

			if (price <= 0)
				continue;

			if (!prices.IsEmpty())
				prices += "|";

			prices += LF_Terms.Text(KEY_MARKET_FLAT, "", Clean(LF_GatherAction.ItemName(good.m_sGood)), Money(price));
			printed++;
		}

		return prices;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the standing columns (market prices, hiring, shops open to newcomers) fill the page after the
	//! week's event stories, up to LF_Newspaper.MAX_STORIES. Events keep their slots; a standing column whose
	//! headline an event story already prints (a market move) is not printed twice.
	static void AddStandingColumns(LF_NewspaperIssue issue)
	{
		if (!issue)
			return;

		AddStanding(issue, KEY_MARKET_HEADLINE, PricesBody());
		AddStanding(issue, KEY_HIRING_HEADLINE, HiringBody());
		AddStanding(issue, LF_NewspaperEditionShops.KEY_HEADLINE, ShopsBody());
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddStanding(LF_NewspaperIssue issue, string headline, string body)
	{
		if (body.IsEmpty() || issue.m_aStories.Count() >= LF_Newspaper.MAX_STORIES)
			return;

		foreach (LF_NewspaperStory story : issue.m_aStories)
		{
			if (story && story.m_sHeadline == headline)
				return;
		}

		issue.AddStory(headline, body);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the page on sale: this week's event stories (Build), then the standing columns in the slots left.
	//! A week with no event story stays empty (the world keeps its first edition or the placeholder).
	static LF_NewspaperIssue BuildPage(array<ref LF_NewspaperFact> facts, int week, LF_NewspaperSectionsConfig config)
	{
		LF_NewspaperIssue issue = Build(facts, week, config);
		LF_NewspaperEditionReserve.AddStory(issue, week); // RV-13: the reserve story leads the page
		if (issue.m_aStories.IsEmpty())
			return issue;

		AddStandingColumns(issue);
		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, at world start: a world with no fact and no saved edition prints its first edition, so the
	//! first Courier read is a front page, not the placeholder. A saved edition is never overwritten: a
	//! load that comes later replaces this page, and one that came first leaves facts or back issues here.
	static LF_NewspaperIssue PublishFirstEdition()
	{
		if (!Facts().IsEmpty() || !LF_NewspaperBackIssues.Rows().IsEmpty())
			return null;

		LF_NewspaperIssue issue = BuildFirstEdition(WeekOf(Now()));
		if (issue.m_aStories.IsEmpty())
		{
			LF_Debug.Warn(LF_Newspaper.FEATURE, "no first edition: no openings or market prices to print");
			return issue;
		}

		s_bSeeded = true;
		LF_Newspaper.SetCurrent(issue);
		LF_GameModeRoleplay mode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (mode)
			mode.SendNewspaperEdition(issue);

		LF_Debug.Info(LF_Newspaper.FEATURE, string.Format("first edition printed: %1 stories", issue.m_aStories.Count()));
		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: rebuilds this week's page, publishes it here and sends it to every client.
	static LF_NewspaperIssue Publish()
	{
		LF_NewspaperIssue issue = BuildPage(Facts(), WeekOf(Now()), LF_NewspaperSectionsConfig.Get());
		if (issue.m_aStories.IsEmpty())
			return issue;

		s_bSeeded = false;
		LF_Newspaper.SetCurrent(issue);
		LF_GameModeRoleplay mode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (mode)
			mode.SendNewspaperEdition(issue);

		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! The wire form: masthead, dateline, then headline and body per story, "\n" between fields.
	static string Encode(LF_NewspaperIssue issue)
	{
		if (!issue)
			return string.Empty;

		string wire = issue.m_sMasthead + "\n" + issue.m_sDateline;
		int count;
		foreach (LF_NewspaperStory story : issue.m_aStories)
		{
			if (count >= LF_Newspaper.MAX_STORIES)
				break;

			// A newline in a translated line would shift every field after it on the client.
			string body = story.m_sBody;
			body.Replace("\n", " ");
			wire += "\n" + Clean(story.m_sHeadline) + "\n" + body;
			count++;
		}

		return wire;
	}

	//------------------------------------------------------------------------------------------------
	static LF_NewspaperIssue Decode(string wire)
	{
		array<string> fields = {};
		wire.Split("\n", fields, false);
		if (fields.Count() < 2)
			return null;

		LF_NewspaperIssue issue = new LF_NewspaperIssue();
		issue.m_sMasthead = fields[0];
		issue.m_sDateline = fields[1];
		for (int i = 2; i + 1 < fields.Count(); i += 2)
			issue.AddStory(fields[i], fields[i + 1]);

		return issue;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: empty the log and free the clock; the bus subscription stays.
	static void ForgetFacts()
	{
		s_aFacts = null;
		s_iWeek = -1;
		s_iClockOverride = 0;
		s_bSeeded = false;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_bSeeded = false;
		s_aFacts = null;
		s_Subscriber = null;
		s_bPublishQueued = false;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(PublishQueued);
		s_iWeek = -1;
		s_iClockOverride = 0;
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEdition_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_NewspaperEdition";
	}

	override void Apply()
	{
		LF_NewspaperEdition.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The edition reaches clients through the game mode, which every client has. Words only, server to all.
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		if (Replication.IsServer())
		{
			LF_NewspaperEdition.EnsureSubscribed();
			LF_NewspaperEdition.PublishFirstEdition();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A late joiner gets the current edition once its body is in.
	override void OnPlayerSpawned(int playerId, IEntity controlledEntity)
	{
		super.OnPlayerSpawned(playerId, controlledEntity);
		if (Replication.IsServer() && (!LF_NewspaperEdition.Facts().IsEmpty() || LF_NewspaperEdition.IsSeeded()))
			SendNewspaperEdition(LF_Newspaper.Current());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every client's page shows this edition from the next Read.
	void SendNewspaperEdition(LF_NewspaperIssue issue)
	{
		string wire = LF_NewspaperEdition.Encode(issue);
		if (wire.IsEmpty())
			return;

		Rpc(RpcDo_NewspaperEdition, wire);
		// A Broadcast never runs on the server: a listen host's own page takes it here.
		RpcDo_NewspaperEdition(wire);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_NewspaperEdition(string wire)
	{
		LF_NewspaperIssue issue = LF_NewspaperEdition.Decode(wire);
		if (!issue)
		{
			LF_Debug.Error(LF_Newspaper.FEATURE, "edition from the server refused: unreadable");
			return;
		}

		LF_Newspaper.SetCurrent(issue);
	}
}
