// LF_HideoutLeaseBoardRent.c - hideout rent (#5293, HO-2; plan docs/roadmap/next-release-0.4.0.md, D4).
// A base lease costs LF_OrgConfig.HideoutRentPerDay() a day from the gang fund. The first day is taken
// when the lease is signed (board or desk: LF_OrgHideoutLease.Lease); every day after that the rent
// sweep takes the next one. A day the fund cannot pay is carried as a debt (#5408): each sweep takes
// today's rent plus the days owed, as many whole days as the fund holds, oldest first, so emptying the
// fund before every other sweep no longer halves the rent. LF_OrgConfig.HideoutRentUnpaidDays() days
// owed release the hideout (LF_Hideout.Release, reason "rent"). Captured sites (#2816) pay no rent: only a desk or board
// lease starts a rent row. Saved in the "hideout_rent" section.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
//! One rented hideout: who pays, until when the rent is paid, and how many days of rent are owed.
class LF_HideoutRentState : Managed
{
	string m_sHideoutId;
	string m_sOrgId;
	//! Unix second the paid time runs out; the sweep takes the next day's rent at or after it.
	int m_iPaidUntil;
	int m_iUnpaidDays;
}

//------------------------------------------------------------------------------------------------
//! Saved form of LF_HideoutRentState (section "hideout_rent").
class LF_HideoutRentRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	string m_sOrgId;
	int m_iPaidUntil;
	int m_iUnpaidDays;

	//------------------------------------------------------------------------------------------------
	static LF_HideoutRentRow Create(string hideoutId, string orgId, int paidUntil, int unpaidDays)
	{
		LF_HideoutRentRow row = new LF_HideoutRentRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sHideoutId = hideoutId;
		row.m_sOrgId = orgId;
		row.m_iPaidUntil = paidUntil;
		row.m_iUnpaidDays = unpaidDays;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
class LF_HideoutRent
{
	static const string FEATURE = "HideoutRent";
	//! The LF_Hideout.Release reason (and LF_OnHideoutReleased.m_sReason) of a lease lost to unpaid rent.
	static const string REASON_RENT = "rent";
	static const int DAY_SECONDS = 86400;	// lf-fixed: seconds in a day
	static const int SWEEP_MS = 300000;	// lf-fixed: sweep period of the rent check, not a balance knob
	//! Key prefix of a row that holds the days an eviction left owed by a gang (DebtKey).
	static const string DEBT_PREFIX = "debt|";

	protected static ref map<string, ref LF_HideoutRentState> s_mRent;
	protected static bool s_bScheduled;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		CancelSweep();
		s_mRent = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_HideoutRentState> Rent()
	{
		if (!s_mRent)
			s_mRent = new map<string, ref LF_HideoutRentState>();

		return s_mRent;
	}

	//------------------------------------------------------------------------------------------------
	//! The rent row of a hideout, or null when nobody pays rent on it.
	static LF_HideoutRentState Find(string hideoutId)
	{
		if (!s_mRent || hideoutId.IsEmpty())
			return null;

		return s_mRent.Get(hideoutId);
	}

	//------------------------------------------------------------------------------------------------
	//! The rent-table key of the days an eviction left owed by `orgId` (#5408). Such a row names no
	//! hideout; the sweep keeps it and the gang's next lease collects it.
	static string DebtKey(string orgId)
	{
		return DEBT_PREFIX + orgId;
	}

	//------------------------------------------------------------------------------------------------
	//! Days of rent an eviction left owed by `orgId`, 0 when none.
	static int CarriedDays(string orgId)
	{
		LF_HideoutRentState debt = Find(DebtKey(orgId));
		if (!debt)
			return 0;

		return LF_Utils.MaxInt(0, debt.m_iUnpaidDays);
	}

	//------------------------------------------------------------------------------------------------
	//! What a new lease costs `orgId` now: the first day plus any days an eviction left owed.
	static int LeaseCost(string orgId)
	{
		int rent = LF_OrgConfig.HideoutRentPerDay();
		if (rent <= 0)
			return 0;

		return rent * (1 + CarriedDays(orgId));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: takes the first day's rent, and any days an eviction left owed, from the fund before a
	//! lease is signed. The owed days stay on the books until Start settles them, so a lease refused
	//! after the charge (which credits the amount back) keeps the debt.
	//! \return The amount taken (0 when rent is off), or -1 when the fund is short (nothing is taken).
	static int TakeFirstDay(notnull LF_Organization org, string hideoutId)
	{
		int cost = LeaseCost(org.GetId());
		if (cost <= 0)
			return 0;

		if (!org.Debit(cost))
		{
			LF_Debug.Info(FEATURE, string.Format("lease refused: fund %1 of %2 is short of the first day's rent and owed days, %3, for %4", org.GetFund(), org.GetId(), cost, hideoutId));
			return -1;
		}

		return cost;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the lease is signed and the first day is paid; the next rent is due a day after `now`.
	//! \param settlesDebt The lease paid the days an eviction left owed (TakeFirstDay): clear them.
	static void Start(string hideoutId, string orgId, int now, bool settlesDebt = false)
	{
		if (hideoutId.IsEmpty() || orgId.IsEmpty())
			return;

		if (settlesDebt && s_mRent && s_mRent.Contains(DebtKey(orgId)))
		{
			LF_Debug.Info(FEATURE, string.Format("owed rent of %1 settled by the new lease of %2", orgId, hideoutId));
			s_mRent.Remove(DebtKey(orgId));
		}

		LF_HideoutRentState state = new LF_HideoutRentState();
		state.m_sHideoutId = hideoutId;
		state.m_sOrgId = orgId;
		state.m_iPaidUntil = now + DAY_SECONDS;
		state.m_iUnpaidDays = 0;
		Rent().Set(hideoutId, state);
		ScheduleSweep();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass over the rented hideouts. A row whose lease is gone (given up, lapsed, captured,
	//! organization emptied) is dropped. A row whose paid time ran out owes one more day; the fund pays
	//! as many owed days as it holds and the rest stays owed; the owed limit releases the hideout. Each
	//! pass adds at most one day, and a day missed while the server was down is not charged afterwards.
	//! Members online hear of every charge, and their ledger repaints (LF_HideoutRentNotices).
	//! \param nowUnix Unix seconds to judge by; 0 reads the clock.
	//! \return How many hideouts the pass released.
	static int Sweep(int nowUnix = 0)
	{
		if (!Replication.IsServer() || !s_mRent)
			return 0;

		// A server that switched hideouts off keeps its leases as saved (#1075).
		if (!LF_Systems.IsEnabled(LF_Hideout.SYSTEM))
			return 0;

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		int rent = LF_OrgConfig.HideoutRentPerDay();
		int limit = LF_OrgConfig.HideoutRentUnpaidDays();
		array<string> gone = {};
		array<string> evicted = {};
		array<string> carriedOrgs = {};
		array<int> carriedDays = {};
		foreach (string hideoutId, LF_HideoutRentState state : s_mRent)
		{
			// Owed days an eviction left: kept for the gang's next lease, dropped with the gang.
			if (hideoutId.StartsWith(DEBT_PREFIX))
			{
				if (!state || !LF_OrganizationManager.Get(state.m_sOrgId))
					gone.Insert(hideoutId);

				continue;
			}

			// A lease that ended, or a site now held as captured ground (which pays no rent), drops its row.
			if (!state || LF_Hideout.GetOwner(hideoutId) != state.m_sOrgId || LF_Hideout.IsCaptured(hideoutId))
			{
				gone.Insert(hideoutId);
				// A lease given up or lost with days owed keeps the debt for the gang's next lease.
				if (state && state.m_iUnpaidDays > 0 && LF_OrganizationManager.Get(state.m_sOrgId))
				{
					carriedOrgs.Insert(state.m_sOrgId);
					carriedDays.Insert(state.m_iUnpaidDays);
				}

				continue;
			}

			if (now < state.m_iPaidUntil)
				continue;

			LF_Organization org = LF_OrganizationManager.Get(state.m_sOrgId);
			if (!org)
			{
				gone.Insert(hideoutId);
				continue;
			}

			state.m_iPaidUntil = state.m_iPaidUntil + DAY_SECONDS;
			if (state.m_iPaidUntil <= now)
				state.m_iPaidUntil = now + DAY_SECONDS;

			// Today's day plus every day still owed; the fund pays as many whole days as it holds (#5408).
			int owedDays = state.m_iUnpaidDays + 1;
			int paidDays = owedDays;
			if (rent > 0)
				paidDays = LF_Utils.MinInt(owedDays, org.GetFund() / rent);

			int taken = paidDays * rent;
			if (taken > 0 && !org.Debit(taken))
			{
				paidDays = 0;
				taken = 0;
			}

			state.m_iUnpaidDays = owedDays - paidDays;
			if (state.m_iUnpaidDays == 0)
			{
				LF_Debug.Info(FEATURE, string.Format("rent paid hideout=%1 org=%2 amount=%3 days=%4 fund=%5", hideoutId, org.GetId(), taken, paidDays, org.GetFund()));
				// Rent switched off (0) takes nothing: no daily "$0 paid" notice.
				if (taken > 0)
					LF_HideoutRentNotices.Paid(org, taken);
				continue;
			}

			LF_Debug.Warn(FEATURE, string.Format("rent unpaid hideout=%1 org=%2 taken=%3 fund=%4 rent=%5 owed=%6 of %7 days", hideoutId, org.GetId(), taken, org.GetFund(), rent, state.m_iUnpaidDays, limit));
			if (limit > 0 && state.m_iUnpaidDays >= limit)
			{
				evicted.Insert(hideoutId);
				continue;
			}

			LF_HideoutRentNotices.Unpaid(org, taken, state.m_iUnpaidDays * rent, state.m_iUnpaidDays, limit);
		}

		foreach (string goneId : gone)
		{
			s_mRent.Remove(goneId);
		}

		for (int i = 0; i < carriedOrgs.Count(); i++)
		{
			LF_Debug.Info(FEATURE, string.Format("lease of %1 ended with %2 days owed; the gang's next lease collects them", carriedOrgs[i], carriedDays[i]));
			CarryDebt(carriedOrgs[i], carriedDays[i]);
		}

		int released;
		foreach (string evictedId : evicted)
		{
			LF_HideoutRentState lost = s_mRent.Get(evictedId);
			s_mRent.Remove(evictedId);
			if (!LF_Hideout.Release(evictedId, REASON_RENT))
				continue;

			released++;
			if (!lost)
				continue;

			LF_Debug.Warn(FEATURE, string.Format("rent eviction hideout=%1 org=%2 with %3 days owed; the gang's next lease collects them", evictedId, lost.m_sOrgId, lost.m_iUnpaidDays));
			CarryDebt(lost.m_sOrgId, lost.m_iUnpaidDays);
			LF_HideoutRentNotices.Evicted(LF_OrganizationManager.Get(lost.m_sOrgId));
		}

		return released;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: adds `days` owed to the gang's carried debt, so a lease lost to rent cannot be taken again
	//! for one day's rent (#5408 review). Saved with the rent rows.
	protected static void CarryDebt(string orgId, int days)
	{
		if (orgId.IsEmpty() || days <= 0)
			return;

		string key = DebtKey(orgId);
		LF_HideoutRentState debt = Rent().Get(key);
		if (!debt)
		{
			debt = new LF_HideoutRentState();
			debt.m_sHideoutId = key;
			debt.m_sOrgId = orgId;
			debt.m_iPaidUntil = 0;
			Rent().Set(key, debt);
		}

		debt.m_iUnpaidDays = debt.m_iUnpaidDays + days;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScheduleSweep()
	{
		if (s_bScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(SweepTick, SWEEP_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CancelSweep()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(SweepTick);

		s_bScheduled = false;
	}

	//------------------------------------------------------------------------------------------------
	//! The timed sweep: one pass, then it queues itself again while any hideout pays rent.
	protected static void SweepTick()
	{
		s_bScheduled = false;
		Sweep();
		if (s_mRent && !s_mRent.IsEmpty())
			ScheduleSweep();
	}

	//------------------------------------------------------------------------------------------------
	//! The "hideout_rent" rows, one per rented hideout.
	static array<ref LF_HideoutRentRow> ExportAll()
	{
		array<ref LF_HideoutRentRow> rows = new array<ref LF_HideoutRentRow>();
		if (!s_mRent)
			return rows;

		foreach (string hideoutId, LF_HideoutRentState state : s_mRent)
		{
			if (state)
				rows.Insert(LF_HideoutRentRow.Create(hideoutId, state.m_sOrgId, state.m_iPaidUntil, state.m_iUnpaidDays));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the rent table with saved rows (a second load ends in the same state). A row with no
	//! hideout or organization is skipped. Null clears the table.
	//! \return Rows applied.
	static int ApplyAll(array<ref LF_HideoutRentRow> rows)
	{
		CancelSweep();
		s_mRent = new map<string, ref LF_HideoutRentState>();
		if (!rows)
			return 0;

		int applied;
		foreach (LF_HideoutRentRow row : rows)
		{
			if (!row || row.m_sHideoutId.IsEmpty() || row.m_sOrgId.IsEmpty())
			{
				LF_Debug.Warn(FEATURE, "a saved rent row has no hideout or organization; skipped");
				continue;
			}

			LF_HideoutRentState state = new LF_HideoutRentState();
			state.m_sHideoutId = row.m_sHideoutId;
			state.m_sOrgId = row.m_sOrgId;
			state.m_iPaidUntil = row.m_iPaidUntil;
			state.m_iUnpaidDays = LF_Utils.MaxInt(0, row.m_iUnpaidDays);
			s_mRent.Set(row.m_sHideoutId, state);
			applied++;
		}

		if (applied > 0)
			ScheduleSweep();

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Gives every base lease the hideout table holds with no rent row one, its next rent due a day after
	//! `now` (a save from before rent). A row already there is kept, so a second call adds nothing; a row
	//! whose lease is gone goes with the next sweep. Captured sites pay none.
	//! \return Rows seeded.
	static int SeedBaseLeases(int now)
	{
		int seeded;
		array<ref LF_HideoutRecord> records = LF_Hideout.ExportAll();
		foreach (LF_HideoutRecord record : records)
		{
			if (!record || record.m_sOrganizationId.IsEmpty() || LF_Hideout.IsCaptured(record.m_sHideoutId))
				continue;

			LF_HideoutRentState held = Find(record.m_sHideoutId);
			if (held && held.m_sOrgId == record.m_sOrganizationId)
				continue;

			Start(record.m_sHideoutId, record.m_sOrganizationId, now);
			seeded++;
		}

		return seeded;
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "hideout_rent" (#5293): paid-until time and unpaid days of every rented hideout.
class LF_HideoutRentSavePayload : LF_SavePayload
{
	static const string NAME = "hideout_rent";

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
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_HideoutRentRow> rows = LF_HideoutRent.ExportAll();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved %1 hideout rent row(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_HideoutRentRow> rows = new array<ref LF_HideoutRentRow>();
		if (!context.ReadValue("rows", rows))
		{
			// Never leave the leases free for good: every base lease starts paying a day from now.
			LF_HideoutRent.ApplyAll(null);
			int seeded = LF_HideoutRent.SeedBaseLeases(System.GetUnixTime());
			LF_Debug.Warn(LF_HideoutRent.FEATURE, string.Format("hideout rent failed to read; %1 base lease(s) start paying a day from now", seeded));
			return false;
		}

		int applied = LF_HideoutRent.ApplyAll(rows);
		LF_Debug.Info("Persistence", string.Format("loaded %1 of %2 hideout rent row(s)", applied, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before rent: every base lease it holds starts paying, its first day free from the load.
	override void OnAbsent()
	{
		int seeded = LF_HideoutRent.SeedBaseLeases(System.GetUnixTime());
		LF_Debug.Info(LF_HideoutRent.FEATURE, string.Format("save has no hideout rent; %1 saved base lease(s) start paying a day from now", seeded));
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutRent's statics (LF_StaticReset finds it by reflection).
class LF_HideoutRent_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutRent";
	}

	override void Apply()
	{
		LF_HideoutRent.ResetStatics();
	}
}
