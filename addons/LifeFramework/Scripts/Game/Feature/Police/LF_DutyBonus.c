//------------------------------------------------------------------------------------------------
//! What a duty bonus was paid for (#4210, plan police D4). Each kind has one fixed amount.
enum LF_DutyBonusKind
{
	CALL_RESOLVED,		//!< Police: a dispatch call closed as resolved ($15)
	BOOKING,			//!< Police: a suspect booked at the desk ($10)
	STOLEN_CAR,			//!< Police: a stolen car recovered ($20)
	REVIVE,				//!< Medic: a player revived ($10)
	PATIENT_DELIVERED,	//!< Medic: a patient delivered to a hospital bed ($15)
	PRISON_RECAPTURE,	//!< Police: one prison-break escapee taken back to the cell, per officer on duty ($50, #5321)
	TURF_TAKEDOWN,		//!< Police: a gang's flag taken down from a held turf pole ($100, #5682, D17)
	PRISON_TRANSFER,	//!< Police: one prisoner driven to the compound gate by the signing officer ($25, #5659)
	POLICE_TOW			//!< Police: a car the tow truck dropped at the impound lot ($50, #5732, D15)
}

//------------------------------------------------------------------------------------------------
//! One duty account's bonus ledger: the bonus waiting for clock-out and the current hour's window.
class LF_DutyBonusLedger : Managed
{
	//! Bonus earned and not yet paid; paid with the shift at clock-out.
	int m_iPending;
	//! Unix second the current hour window opened; 0 before the first bonus.
	int m_iWindowStart;
	//! Bonus earned inside the current hour window, at most the rank's cap.
	int m_iWindowEarned;
}

//------------------------------------------------------------------------------------------------
//! Outcome bonuses for officers and medics (#4210). An outcome adds its fixed amount to the account's
//! pending bonus, up to the rank's hourly cap; the bonus is paid with the shift pay at clock-out
//! (LF_DutyPay.PayAtClockOut), never on the spot. The caps keep shift plus bonus under the next civilian
//! rung (plan "The economy table"): police $100/$75/$50/$40/$25 by rank (every full-cap hour is at most $450, D17), medic $40/$50/$50/$40.
//! Fines and bail are not bonuses: they go to the town treasury and never reach this ledger.
//! The ledger is saved in the "dutybonus" section (LF_DutyBonusSavePayload, #4319), so a restart mid-shift
//! keeps both the unpaid bonus and the hour's count.
class LF_DutyBonus
{
	static const string FEATURE = "DutyBonus";
	//! Ledger reason of the bonus part of the clock-out pay (LF_MoneyUtils).
	static const string REASON = "duty-bonus";
	//! Length of one cap window.
	static const int WINDOW_SECONDS = 3600;	// lf-fixed: the cap is per hour (plan police D4)

	static const int CALL_RESOLVED_AMOUNT = 15;		// lf-fixed: plan "The economy table" bonus row
	static const int BOOKING_AMOUNT = 10;			// lf-fixed: plan "The economy table" bonus row
	static const int STOLEN_CAR_AMOUNT = 20;		// lf-fixed: plan "The economy table" bonus row
	static const int REVIVE_AMOUNT = 10;			// lf-fixed: plan "The economy table" bonus row
	static const int PATIENT_DELIVERED_AMOUNT = 15;	// lf-fixed: plan "The economy table" bonus row
	static const int PRISON_RECAPTURE_AMOUNT = 50;	// lf-fixed: card BB-8 (#5321), still inside PoliceCap
	static const int TURF_TAKEDOWN_AMOUNT = 100;	// lf-fixed: D17 police take-down, still inside PoliceCap
	static const int PRISON_TRANSFER_AMOUNT = 25;	// lf-fixed: card DT-7 (#5659), still inside PoliceCap
	static const int POLICE_TOW_AMOUNT = 50;		// lf-fixed: D15 tow bonus, still inside PoliceCap

	protected static ref map<string, ref LF_DutyBonusLedger> s_mLedgers;
	protected static int s_iRefusals;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mLedgers = null;
		s_iRefusals = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Awards refused (off duty, wrong role, unknown kind, cap reached) since the last reset.
	static int GetRefusalCount()
	{
		return s_iRefusals;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_DutyBonusLedger> Ledgers()
	{
		if (!s_mLedgers)
			s_mLedgers = new map<string, ref LF_DutyBonusLedger>();

		return s_mLedgers;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the fixed amount of an outcome; 0 for anything else.
	static int AmountFor(LF_DutyBonusKind kind)
	{
		switch (kind)
		{
			case LF_DutyBonusKind.CALL_RESOLVED:
				return CALL_RESOLVED_AMOUNT;
			case LF_DutyBonusKind.BOOKING:
				return BOOKING_AMOUNT;
			case LF_DutyBonusKind.STOLEN_CAR:
				return STOLEN_CAR_AMOUNT;
			case LF_DutyBonusKind.REVIVE:
				return REVIVE_AMOUNT;
			case LF_DutyBonusKind.PATIENT_DELIVERED:
				return PATIENT_DELIVERED_AMOUNT;
			case LF_DutyBonusKind.PRISON_RECAPTURE:
				return PRISON_RECAPTURE_AMOUNT;
			case LF_DutyBonusKind.TURF_TAKEDOWN:
				return TURF_TAKEDOWN_AMOUNT;
			case LF_DutyBonusKind.PRISON_TRANSFER:
				return PRISON_TRANSFER_AMOUNT;
			case LF_DutyBonusKind.POLICE_TOW:
				return POLICE_TOW_AMOUNT;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the role an outcome belongs to.
	static LF_Faction RoleFor(LF_DutyBonusKind kind)
	{
		if (kind == LF_DutyBonusKind.REVIVE || kind == LF_DutyBonusKind.PATIENT_DELIVERED)
			return LF_Faction.MEDIC;

		return LF_Faction.POLICE;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: a police rank's hourly bonus cap. Ranks past the table keep the last row.
	static int PoliceCap(int rank)
	{
		array<int> caps = {100, 75, 50, 40, 25};	// lf-fixed: plan "The economy table", mirrored by tools/lib/economy-lumber.mjs bonusCaps
		if (rank < 0)
			return 0;

		if (rank >= caps.Count())
			return caps[caps.Count() - 1];

		return caps[rank];
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: a medic rank's hourly bonus cap. Ranks past the table keep the last row.
	static int MedicCap(int rank)
	{
		return LF_MedicDutyBonus.Cap(rank);
	}

	//------------------------------------------------------------------------------------------------
	//! The hourly cap of this account's role and rank; 0 for a civilian.
	static int CapFor(LF_PlayerAccount account)
	{
		if (!account)
			return 0;

		LF_Faction role = account.GetFaction();
		if (role == LF_Faction.POLICE)
			return PoliceCap(account.GetPoliceRank());

		if (role == LF_Faction.MEDIC)
			return MedicCap(account.GetMedicRank());

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: awards an outcome bonus to an on-duty account at the current time.
	//! \return The amount added to the pending bonus (0 when refused or capped).
	static int Award(LF_PlayerAccount account, LF_DutyBonusKind kind)
	{
		return AwardAt(account, kind, System.GetUnixTime());
	}

	//------------------------------------------------------------------------------------------------
	//! Awards an outcome bonus at unix second `now`. The amount is cut to what the hour window has left
	//! under the rank's cap; the window opens at the first bonus and runs WINDOW_SECONDS.
	//! \return The amount added to the pending bonus (0 when refused or capped).
	static int AwardAt(LF_PlayerAccount account, LF_DutyBonusKind kind, int now)
	{
		if (!account)
		{
			s_iRefusals++;
			LF_Debug.Error(FEATURE, "bonus refused: no account");
			return 0;
		}

		string id = account.GetPersistentId();
		int amount = AmountFor(kind);
		if (amount <= 0)
		{
			s_iRefusals++;
			LF_Debug.Warn(FEATURE, string.Format("bonus refused for %1: unknown outcome %2", id, kind));
			return 0;
		}

		if (!account.IsOnDuty() || account.GetFaction() != RoleFor(kind))
		{
			s_iRefusals++;
			LF_Debug.Info(FEATURE, string.Format("bonus refused for %1: %2 needs an on-duty %3", id, typename.EnumToString(LF_DutyBonusKind, kind), typename.EnumToString(LF_Faction, RoleFor(kind))));
			return 0;
		}

		LF_DutyBonusLedger ledger = Ledgers().Get(id);
		if (!ledger)
		{
			ledger = new LF_DutyBonusLedger();
			Ledgers().Set(id, ledger);
		}

		if (ledger.m_iWindowStart <= 0 || now - ledger.m_iWindowStart >= WINDOW_SECONDS || now < ledger.m_iWindowStart)
		{
			ledger.m_iWindowStart = now;
			ledger.m_iWindowEarned = 0;
		}

		int cap = CapFor(account);
		int room = LF_Utils.MaxInt(cap - ledger.m_iWindowEarned, 0);
		int added = LF_Utils.MinInt(amount, room);
		if (added <= 0)
		{
			s_iRefusals++;
			LF_Debug.Info(FEATURE, string.Format("bonus capped for %1: $%2 of $%3 this hour already earned", id, ledger.m_iWindowEarned, cap));
			return 0;
		}

		ledger.m_iWindowEarned += added;
		ledger.m_iPending += added;
		LF_Debug.Info(FEATURE, string.Format("bonus +$%1 (%2) for %3: $%4 of $%5 this hour, $%6 pending", added, typename.EnumToString(LF_DutyBonusKind, kind), id, ledger.m_iWindowEarned, cap, ledger.m_iPending));
		return added;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: awards an outcome bonus to the account with this persistent id (#4319: the call, booking and
	//! stolen-car call sites know the officer by uid).
	//! \return The amount added to the pending bonus (0 when refused or capped).
	static int AwardUid(string uid, LF_DutyBonusKind kind)
	{
		if (uid.IsEmpty())
		{
			s_iRefusals++;
			LF_Debug.Warn(FEATURE, string.Format("bonus %1 refused: no player", typename.EnumToString(LF_DutyBonusKind, kind)));
			return 0;
		}

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account;
		if (accounts)
			account = accounts.GetAccount(uid);

		if (!account)
		{
			s_iRefusals++;
			LF_Debug.Warn(FEATURE, string.Format("bonus %1 refused: no account for %2", typename.EnumToString(LF_DutyBonusKind, kind), uid));
			return 0;
		}

		return Award(account, kind);
	}

	//------------------------------------------------------------------------------------------------
	//! True when the two uids or character record keys belong to one account (a self-award, #4319). The
	//! ledger is per account, so an officer's other character counts as the same player.
	static bool SameAccount(string uidA, string uidB)
	{
		if (uidA.IsEmpty() || uidB.IsEmpty())
			return false;

		if (uidA == uidB)
			return true;

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
			return false;

		LF_PlayerAccount a = accounts.GetFromCache(uidA);
		LF_PlayerAccount b = accounts.GetFromCache(uidB);
		return a && b && a.GetPersistentId() == b.GetPersistentId();
	}

	//------------------------------------------------------------------------------------------------
	//! Save rows (LF_DutyBonusSavePayload): one per ledger with a pending bonus or an open hour window.
	static array<ref LF_DutyBonusRow> ExportRows()
	{
		array<ref LF_DutyBonusRow> rows = new array<ref LF_DutyBonusRow>();
		if (!s_mLedgers)
			return rows;

		foreach (string id, LF_DutyBonusLedger ledger : s_mLedgers)
		{
			if (!ledger || id.IsEmpty() || (ledger.m_iPending <= 0 && ledger.m_iWindowEarned <= 0))
				continue;

			rows.Insert(LF_DutyBonusRow.Create(id, ledger.m_iPending, ledger.m_iWindowStart, ledger.m_iWindowEarned));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces every ledger with the saved rows, so a second load ends in the same state. A row with no
	//! account is skipped; negative amounts read as 0. null clears the ledgers.
	//! \return The rows applied.
	static int ApplyRows(array<ref LF_DutyBonusRow> rows)
	{
		s_mLedgers = null;
		if (!rows)
			return 0;

		int applied = 0;
		foreach (LF_DutyBonusRow row : rows)
		{
			if (!row || row.m_sAccountId.IsEmpty())
			{
				LF_Debug.Warn(FEATURE, "skipped a duty bonus row with no account");
				continue;
			}

			LF_DutyBonusLedger ledger = new LF_DutyBonusLedger();
			ledger.m_iPending = LF_Utils.MaxInt(row.m_iPending, 0);
			ledger.m_iWindowStart = LF_Utils.MaxInt(row.m_iWindowStart, 0);
			ledger.m_iWindowEarned = LF_Utils.MaxInt(row.m_iWindowEarned, 0);
			Ledgers().Set(row.m_sAccountId, ledger);
			applied++;
		}

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! The bonus waiting for this account's clock-out.
	static int Pending(LF_PlayerAccount account)
	{
		if (!account || !s_mLedgers)
			return 0;

		LF_DutyBonusLedger ledger = s_mLedgers.Get(account.GetPersistentId());
		if (!ledger)
			return 0;

		return ledger.m_iPending;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the pending bonus for payment; a second call returns 0. The hour window stays, so clocking out
	//! and back in does not reopen the cap.
	static int TakePending(LF_PlayerAccount account)
	{
		if (!account || !s_mLedgers)
			return 0;

		LF_DutyBonusLedger ledger = s_mLedgers.Get(account.GetPersistentId());
		if (!ledger)
			return 0;

		int pending = ledger.m_iPending;
		ledger.m_iPending = 0;
		return pending;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes back an award that a later outcome replaces (a bed delivery's revive, LF_MedicDutyBonus): the
	//! pending bonus and the hour's count both drop, never below 0.
	static void Refund(LF_PlayerAccount account, int amount)
	{
		if (!account || amount <= 0 || !s_mLedgers)
			return;

		LF_DutyBonusLedger ledger = s_mLedgers.Get(account.GetPersistentId());
		if (!ledger)
			return;

		ledger.m_iPending = LF_Utils.MaxInt(ledger.m_iPending - amount, 0);
		ledger.m_iWindowEarned = LF_Utils.MaxInt(ledger.m_iWindowEarned - amount, 0);
		LF_Debug.Info(FEATURE, string.Format("bonus -$%1 for %2: replaced by a later outcome, $%3 pending", amount, account.GetPersistentId(), ledger.m_iPending));
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a taken bonus back when the clock-out could not pay it (no body, a full inventory).
	static void Restore(LF_PlayerAccount account, int amount)
	{
		if (!account || amount <= 0)
			return;

		LF_DutyBonusLedger ledger = Ledgers().Get(account.GetPersistentId());
		if (!ledger)
		{
			ledger = new LF_DutyBonusLedger();
			Ledgers().Set(account.GetPersistentId(), ledger);
		}

		ledger.m_iPending += amount;
		LF_Debug.Warn(FEATURE, string.Format("bonus $%1 kept for %2's next clock-out", amount, account.GetPersistentId()));
	}
}

//------------------------------------------------------------------------------------------------
//! One saved ledger (section "dutybonus", #4319), keyed by the account's persistent id like the ledger.
class LF_DutyBonusRow : Managed
{
	static const int ROW_VERSION = 1;

	//! Row format, written first. 1 is this shape.
	int m_iVersion;
	string m_sAccountId;
	int m_iPending;
	int m_iWindowStart;
	int m_iWindowEarned;

	//------------------------------------------------------------------------------------------------
	static LF_DutyBonusRow Create(string accountId, int pending, int windowStart, int windowEarned)
	{
		LF_DutyBonusRow row = new LF_DutyBonusRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sAccountId = accountId;
		row.m_iPending = pending;
		row.m_iWindowStart = windowStart;
		row.m_iWindowEarned = windowEarned;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_DutyBonus's statics (LF_StaticReset finds it by reflection).
class LF_DutyBonus_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_DutyBonus";
	}

	override void Apply()
	{
		LF_DutyBonus.ResetStatics();
	}
}
