//------------------------------------------------------------------------------------------------
//! One prisoner's custody tier (#5656). Plain values, keyed by the character record key the jail uses.
class LF_CustodyRow
{
	string m_sPlayerUid;
	//! LF_ECustodyTier as an int.
	int m_iTier;
	//! Seconds waited for a transfer while TRANSFER_PENDING.
	float m_fWaited;
	//! The Correctional Center term set at the transfer; 0 before it.
	int m_iPrisonSeconds;
	//! Work credit already taken off the prison term.
	int m_iWorkedSeconds;

	//------------------------------------------------------------------------------------------------
	static LF_CustodyRow Create(string playerUid, int tier, float waited, int prisonSeconds, int workedSeconds)
	{
		LF_CustodyRow row = new LF_CustodyRow();
		row.m_sPlayerUid = playerUid;
		row.m_iTier = tier;
		row.m_fWaited = waited;
		row.m_iPrisonSeconds = prisonSeconds;
		row.m_iWorkedSeconds = workedSeconds;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	LF_CustodyRow Copy()
	{
		return Create(m_sPlayerUid, m_iTier, m_fWaited, m_iPrisonSeconds, m_iWorkedSeconds);
	}
}

//------------------------------------------------------------------------------------------------
//! Books every new sentence into a custody tier. LF_Jail publishes LF_OnArrested; it never calls
//! the custody store itself.
class LF_CustodySubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnArrested arrest = LF_OnArrested.Cast(busEvent);
		if (!arrest)
			return false;

		return LF_Custody.OnBooked(arrest.m_sPlayerUid, arrest.m_iSentenceSeconds);
	}
}

//------------------------------------------------------------------------------------------------
//! The custody tier (#5656, D10): station cell up to 10 minutes, the Correctional Center above.
//! Server only, never replicated. The sentence itself stays in LF_Jail; this store says where it
//! is served, runs the 5-minute transfer window, and caps the prison term and its work-off.
//! The rules are LF_CustodyRules. Saved as the "custody" section (LF_CustodySavePayload).
class LF_Custody
{
	static const string FEATURE = "Custody";

	protected static ref array<ref LF_CustodyRow> s_aRows;
	protected static ref LF_CustodySubscriber s_Subscriber;

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_CustodyRow> Rows()
	{
		if (!s_aRows)
			s_aRows = new array<ref LF_CustodyRow>();

		return s_aRows;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aRows = null;
		s_Subscriber = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: subscribes to LF_OnArrested once. Called when the game mode starts.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (s_Subscriber && LF_EventBus.IsSubscribed(LF_OnArrested, s_Subscriber))
			return true;

		if (!s_Subscriber)
			s_Subscriber = new LF_CustodySubscriber();

		return LF_EventBus.Subscribe(LF_OnArrested, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_CustodyRow Find(string playerUid)
	{
		foreach (LF_CustodyRow row : Rows())
		{
			if (row.m_sPlayerUid == playerUid)
				return row;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! A sentence started: picks its tier. A zero sentence drops any old row.
	//! \return False when the booking has no account.
	static bool OnBooked(string playerUid, int sentenceSeconds)
	{
		if (playerUid.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, "not booked: arrest event has no account");
			return false;
		}

		Drop(playerUid);
		if (sentenceSeconds <= 0)
			return true;

		LF_ECustodyTier tier = LF_CustodyRules.TierFor(sentenceSeconds);
		Rows().Insert(LF_CustodyRow.Create(playerUid, tier, 0, 0, 0));
		LF_Debug.Info(FEATURE, string.Format("%1 booked seconds=%2 tier=%3", playerUid, sentenceSeconds, typename.EnumToString(LF_ECustodyTier, tier)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The prisoner's tier; CELL when they have no row.
	static LF_ECustodyTier GetTier(string playerUid)
	{
		LF_CustodyRow row = Find(playerUid);
		if (!row)
			return LF_ECustodyTier.CELL;

		return row.m_iTier;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while an officer may start this prisoner's transfer.
	static bool AwaitsTransfer(string playerUid)
	{
		LF_CustodyRow row = Find(playerUid);
		if (!row || !LF_Jail.IsInCustody(playerUid))
			return false;

		return LF_CustodyRules.CanTransfer(row.m_iTier, RemainingOf(playerUid));
	}

	//------------------------------------------------------------------------------------------------
	protected static int RemainingOf(string playerUid)
	{
		return LF_Jail.GetRemaining(playerUid);
	}

	//------------------------------------------------------------------------------------------------
	//! An officer starts the transfer: the prisoner becomes PRISON and the sentence is capped at the
	//! prison term. The van drive and the gate are other cards' work.
	//! \param signedRun A signed van run ends here (the gate, or its restart resume): the drive may have
	//! taken the clock under 10 minutes, which no longer refuses it (LF_CustodyRules.CanCompleteRun).
	//! \return False when the prisoner is not awaiting a transfer.
	static bool StartTransfer(string playerUid, bool signedRun = false)
	{
		LF_CustodyRow row = Find(playerUid);
		int remaining = RemainingOf(playerUid);
		bool allowed;
		if (row && signedRun)
			allowed = LF_CustodyRules.CanCompleteRun(row.m_iTier, remaining);
		else if (row)
			allowed = LF_CustodyRules.CanTransfer(row.m_iTier, remaining);

		if (!row || !LF_Jail.IsInCustody(playerUid) || !allowed)
		{
			LF_Debug.Warn(FEATURE, string.Format("transfer refused: %1 is not awaiting a transfer (remaining=%2)", playerUid, remaining));
			return false;
		}

		int term = LF_CustodyRules.PrisonSeconds(remaining);
		row.m_iTier = LF_ECustodyTier.PRISON;
		row.m_iPrisonSeconds = term;
		row.m_iWorkedSeconds = 0;
		row.m_fWaited = 0;
		if (remaining > term)
			LF_Jail.Credit(playerUid, remaining - term);

		LF_Debug.Info(FEATURE, string.Format("%1 transferred to the Correctional Center term=%2 (was %3)", playerUid, term, remaining));
		LF_EventBus.Publish(LF_OnPrisonTransferred.Create()); // the Courier's prison column (#5741): a count, no prisoner
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Prison work credit, capped at 40% of the prison term.
	//! \return Seconds actually taken off; 0 outside PRISON or past the cap.
	static int WorkOff(string playerUid, int seconds)
	{
		LF_CustodyRow row = Find(playerUid);
		if (!row || row.m_iTier != LF_ECustodyTier.PRISON)
		{
			LF_Debug.Log(FEATURE, string.Format("work-off refused: %1 is not at the Correctional Center", playerUid));
			return 0;
		}

		int granted = LF_CustodyRules.WorkOffAllowed(row.m_iPrisonSeconds, row.m_iWorkedSeconds, seconds);
		if (granted <= 0)
		{
			LF_Debug.Info(FEATURE, string.Format("work-off refused: %1 reached the cap of %2", playerUid, LF_CustodyRules.WorkOffLimit(row.m_iPrisonSeconds)));
			return 0;
		}

		row.m_iWorkedSeconds = row.m_iWorkedSeconds + granted;
		LF_Jail.Credit(playerUid, granted);
		return granted;
	}

	//------------------------------------------------------------------------------------------------
	//! Server tick (LF_JailCellComponent, beside LF_Jail.Tick): runs each pending transfer's window
	//! and drops the rows of sentences that ended.
	static void Tick(float elapsedSeconds)
	{
		if (!s_aRows)
			return;

		array<string> online = {};
		LF_Jail.CollectOnlineUids(online);
		TickOnline(elapsedSeconds, online);
	}

	//------------------------------------------------------------------------------------------------
	//! The transfer window with the connected uids given. The wait runs on the same clock as the
	//! sentence: held for an escapee, and for an offline prisoner unless jailClockOffline is on, so a
	//! logout never runs the window out and cuts a long sentence to the cell cap.
	static void TickOnline(float elapsedSeconds, notnull array<string> onlineUids)
	{
		if (!s_aRows)
			return;

		bool clockOffline = LF_DisconnectRules.JailClockOffline();
		for (int i = s_aRows.Count() - 1; i >= 0; i--)
		{
			LF_CustodyRow row = s_aRows[i];
			if (!LF_Jail.IsServing(row.m_sPlayerUid))
			{
				s_aRows.Remove(i);
				continue;
			}

			if (row.m_iTier != LF_ECustodyTier.TRANSFER_PENDING)
				continue;

			if (LF_PrisonBreak.IsEscaped(row.m_sPlayerUid))
				continue;

			// A signed transfer run (#5657) holds the window; an abandoned run lets it run again.
			if (LF_PrisonTransfer.IsRunning(row.m_sPlayerUid))
				continue;

			if (!clockOffline && onlineUids.Find(row.m_sPlayerUid) < 0)
				continue;

			row.m_fWaited = row.m_fWaited + elapsedSeconds;
			StepPending(row, RemainingOf(row.m_sPlayerUid));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Applies LF_CustodyRules.Next to a pending row; the wait running out caps the cell at 15 minutes.
	protected static void StepPending(notnull LF_CustodyRow row, int remaining)
	{
		LF_ECustodyTier next = LF_CustodyRules.Next(row.m_iTier, remaining, row.m_fWaited);
		if (next == row.m_iTier)
			return;

		bool ranOut = LF_CustodyRules.WaitRanOut(remaining, row.m_fWaited);
		row.m_iTier = next;
		row.m_fWaited = 0;
		if (!ranOut)
		{
			LF_Debug.Info(FEATURE, string.Format("%1 stays in the cell: %2 s left", row.m_sPlayerUid, remaining));
			return;
		}

		int capped = LF_CustodyRules.CellFallbackSeconds(remaining);
		if (remaining > capped)
			LF_Jail.Credit(row.m_sPlayerUid, remaining - capped);

		LF_Debug.Info(FEATURE, string.Format("%1 not transferred in time: the cell takes them, %2 s (was %3)", row.m_sPlayerUid, capped, remaining));
	}

	//------------------------------------------------------------------------------------------------
	//! Forgets a prisoner's tier.
	static void Drop(string playerUid)
	{
		if (!s_aRows)
			return;

		for (int i = s_aRows.Count() - 1; i >= 0; i--)
		{
			if (s_aRows[i].m_sPlayerUid == playerUid)
				s_aRows.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_CustodyRow> ExportAll()
	{
		array<ref LF_CustodyRow> records = new array<ref LF_CustodyRow>();
		foreach (LF_CustodyRow row : Rows())
		{
			records.Insert(row.Copy());
		}

		return records;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the store (idempotent). Rows with no account or an unknown tier are skipped; a
	//! duplicate account keeps the later row.
	//! \return Rows applied.
	static int ApplyAll(array<ref LF_CustodyRow> records)
	{
		s_aRows = new array<ref LF_CustodyRow>();
		if (!records)
			return 0;

		int applied = 0;
		foreach (LF_CustodyRow record : records)
		{
			if (!record || record.m_sPlayerUid.IsEmpty() || record.m_iTier < LF_ECustodyTier.CELL || record.m_iTier > LF_ECustodyTier.PRISON)
			{
				LF_Debug.Warn(FEATURE, "load skipped a custody row with no account or an unknown tier");
				continue;
			}

			Drop(record.m_sPlayerUid);
			s_aRows.Insert(record.Copy());
			applied++;
		}

		return applied;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Custody's statics (LF_StaticReset finds it by reflection).
class LF_Custody_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Custody";
	}

	override void Apply()
	{
		LF_Custody.ResetStatics();
	}
}
