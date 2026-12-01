//------------------------------------------------------------------------------------------------
//! The supply board (#5719, SC-5, D19, epic #5647): the worker's board at the supply depot offers three runs
//! a day drawn from the sites of the supply run config (the lighthouses, the quarry office, the fishing camp,
//! the north outpost). The day's three are the same for everyone, on the real day the per-hauler day book of
//! LF_SupplyRun keys on (#5211, #5606). A run the reader already did that day is greyed with its reason.
//!
//! A board in the world, no pop-up: the face is a styled sign whose rows come from live state
//! (LF_SignRowSource). It is a board kind (LF_BoardProviders): the server builds the answer per read for that
//! reader and replies once to them; nothing is replicated. Wire shape: per run one text (the site's name or
//! #key) in m_aTexts and NUMBERS_PER_RUN numbers in m_aNumbers (pay, done flag). The site id never crosses.
//!
//! A site is on the board only when its drop spot stands in the world (LF_Places): a configured site whose
//! pallet is not placed yet is never offered, so the board never posts a run nobody can hand in.
//------------------------------------------------------------------------------------------------
class LF_SupplyBoardEntry
{
	string m_sId;
	string m_sName;
	int m_iPay;
	bool m_bDone;
	//! The words a greyed run gives; empty for an open one.
	string m_sReason;
}

//------------------------------------------------------------------------------------------------
class LF_SupplyBoard
{
	static const string FEATURE = "SupplyRun";
	static const string KIND = "supplyboard";
	static const string SOURCE_KIND = "supplyboard";
	//! The action class a reader must stand at (LF_ActionSite): the Read row on the board prop.
	static const string READ_ACTION = "LF_SupplyBoardReadAction";
	static const int RUNS_PER_DAY = 3;	// lf-fixed: D19, three runs a day
	static const int NUMBERS_PER_RUN = 2;	// lf-fixed: wire stride, not a tunable
	static const string REASON_DONE = "#LF-SupplyBoard_DoneToday";
	static const string NONE_KEY = "#LF-SupplyBoard_None";

	//------------------------------------------------------------------------------------------------
	//! Pure: the runs of real day `day` out of the pool, in config order. Three consecutive sites of the
	//! pool ring starting at day * 3, so the board is the same for everyone, moves every day, and the next
	//! day never repeats a whole board while the pool holds more than three. A pool of three or fewer posts
	//! every site in it.
	static array<string> PickIds(notnull array<string> pool, int day)
	{
		array<string> picked = {};
		int count = pool.Count();
		if (count <= RUNS_PER_DAY)
		{
			foreach (string id : pool)
			{
				picked.Insert(id);
			}
			return picked;
		}

		int start = (day * RUNS_PER_DAY) % count;
		if (start < 0)
			start = start + count;

		for (int i = 0; i < RUNS_PER_DAY; i++)
		{
			picked.Insert(pool[(start + i) % count]);
		}
		return picked;
	}

	//------------------------------------------------------------------------------------------------
	//! The ids of the configured sites whose drop spot stands in the world, in config order.
	static array<string> PoolIds(notnull LF_SupplyRunConfig config)
	{
		array<string> pool = {};
		foreach (LF_SupplyRunSite site : config.m_aSites)
		{
			if (site && LF_Places.Find(LF_SupplyRun.DROP_KIND, site.m_sId))
				pool.Insert(site.m_sId);
		}
		return pool;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when site `siteId` is one of the day's runs.
	static bool IsOffered(notnull LF_SupplyRunConfig config, string siteId, int day)
	{
		return PickIds(PoolIds(config), day).Find(siteId) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: one entry per posted run, greyed with its reason when its id is in `doneIds`.
	static array<ref LF_SupplyBoardEntry> EntriesFrom(notnull LF_SupplyRunConfig config, notnull array<string> posted, notnull array<string> doneIds)
	{
		array<ref LF_SupplyBoardEntry> entries = {};
		foreach (string id : posted)
		{
			LF_SupplyRunSite site = config.FindSite(id);
			if (!site)
				continue;

			LF_SupplyBoardEntry entry = new LF_SupplyBoardEntry();
			entry.m_sId = id;
			entry.m_sName = site.m_sName;
			entry.m_iPay = site.m_iPay;
			if (doneIds.Find(id) >= 0)
			{
				entry.m_bDone = true;
				entry.m_sReason = REASON_DONE;
			}
			entries.Insert(entry);
		}
		return entries;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the wire answer for a list of entries.
	static LF_BoardAnswer BuildAnswerFrom(notnull array<ref LF_SupplyBoardEntry> entries)
	{
		LF_BoardAnswer answer = new LF_BoardAnswer();
		foreach (LF_SupplyBoardEntry entry : entries)
		{
			answer.m_aTexts.Insert(entry.m_sName);
			answer.m_aNumbers.Insert(entry.m_iPay);
			if (entry.m_bDone)
				answer.m_aNumbers.Insert(1);
			else
				answer.m_aNumbers.Insert(0);
		}
		return answer;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: today's board for the reader `playerId`: the day's runs, those the reader did greyed.
	static LF_BoardAnswer BuildAnswer(int playerId)
	{
		LF_SupplyRunConfig config = LF_SupplyRunConfig.Get();
		array<ref LF_SupplyBoardEntry> entries = {};
		if (config)
		{
			int day = LF_SupplyRun.Today();
			array<string> posted = PickIds(PoolIds(config), day);
			array<string> doneIds = {};
			string uid;
			IEntity reader;
			if (GetGame() && GetGame().GetPlayerManager())
				reader = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);

			if (reader)
				uid = LF_Utils.GetPlayerUid(reader);

			if (!uid.IsEmpty())
			{
				foreach (string id : posted)
				{
					if (LF_SupplyRun.IsServed(uid, id, day))
						doneIds.Insert(id);
				}
			}

			entries = EntriesFrom(config, posted, doneIds);
		}

		LF_Debug.Info(FEATURE, string.Format("supply board read by player %1: %2 run(s)", playerId, entries.Count()));
		return BuildAnswerFrom(entries);
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many whole runs an answer carries (a ragged reply counts only the full ones).
	static int RunCount(notnull LF_BoardAnswer answer)
	{
		return Math.Min(answer.m_aNumbers.Count() / NUMBERS_PER_RUN, answer.m_aTexts.Count());
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the rows an answer prints, one per run: the site and its pay, or the site and the reason it is
	//! greyed. An empty board prints one "nothing posted" row.
	static array<ref LF_SignRow> RowsFromAnswer(notnull LF_BoardAnswer answer)
	{
		array<ref LF_SignRow> rows = {};
		int count = RunCount(answer);
		if (count == 0)
		{
			if (answer.m_aNumbers.Count() > 0 || answer.m_aTexts.Count() > 0)
				LF_Debug.Error(FEATURE, string.Format("supply board reply dropped: %1 texts and %2 numbers do not make one run", answer.m_aTexts.Count(), answer.m_aNumbers.Count()));

			rows.Insert(LF_SignRow.Create(WidgetManager.Translate(NONE_KEY), string.Empty));
			return rows;
		}

		for (int i = 0; i < count; i++)
		{
			string value;
			if (answer.m_aNumbers[i * NUMBERS_PER_RUN + 1] != 0)
				value = WidgetManager.Translate(REASON_DONE);
			else
				value = LF_MoneyFormat.FormatMoney(answer.m_aNumbers[i * NUMBERS_PER_RUN]);

			rows.Insert(LF_SignRow.Create(WidgetManager.Translate(answer.m_aTexts[i]), value));
		}
		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: ask the server for the board face's rows again.
	static void Refresh(SCR_PlayerController controller)
	{
		if (controller)
			controller.LF_AskBoard(KIND, true);
	}
}

//------------------------------------------------------------------------------------------------
class LF_SupplyBoardProvider : LF_BoardProvider
{
	override string GetKind()
	{
		return LF_SupplyBoard.KIND;
	}

	override string GetReadAction()
	{
		return LF_SupplyBoard.READ_ACTION;
	}

	override LF_BoardAnswer Answer(int playerId)
	{
		return LF_SupplyBoard.BuildAnswer(playerId);
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_BoardProviderSet
{
	override void Collect(notnull array<ref LF_BoardProvider> providers)
	{
		super.Collect(providers);
		providers.Insert(new LF_SupplyBoardProvider());
	}
}

//------------------------------------------------------------------------------------------------
class LF_SupplyBoardRowSource : LF_SignRowSource
{
	override string GetKind()
	{
		return LF_SupplyBoard.SOURCE_KIND;
	}

	override string GetBoardKind()
	{
		return LF_SupplyBoard.KIND;
	}

	override array<ref LF_SignRow> Rows(notnull LF_BoardAnswer answer)
	{
		return LF_SupplyBoard.RowsFromAnswer(answer);
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_SignRowSourceSet
{
	override void Collect(notnull array<ref LF_SignRowSource> sources)
	{
		super.Collect(sources);
		sources.Insert(new LF_SupplyBoardRowSource());
	}
}

//------------------------------------------------------------------------------------------------
//! "Read the supply board" on the board prop. It runs on the reader's machine and only asks the board's
//! face to refresh; the lines are painted on the board in the world, never in a window.
class LF_SupplyBoardReadAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = WidgetManager.Translate("#LF-SupplyBoard_Read");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || pUserEntity != LF_Utils.GetLocalCharacter())
			return;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_Debug.Error(LF_SupplyBoard.FEATURE, "supply board read not sent: no SCR_PlayerController");
			return;
		}

		LF_SupplyBoard.Refresh(controller);
	}
}
