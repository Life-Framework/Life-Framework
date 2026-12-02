//------------------------------------------------------------------------------------------------
//! LF_StreetTax.c: a held village taxes illicit sales (#5680, turf chapter #5645, D17). An illicit sale
//! (the street buyer, a bar's counter, an outpost's carton or crate buyer) made inside the tax radius of
//! a held turf pole pays STREET_TAX_PCT of the sale into the holder's organisation fund, at most
//! DAILY_CAP per pole per real (UTC) day. The tax is held back from the payout, once: the seller is paid
//! the net and never charged twice, and a sale under two overlapping poles pays only the nearest. Tax on
//! marked notes reaches the fund less the laundering cut (LF_LaunderConfig m_iCutPct), so the fund is no
//! free wash. A sale outside every pole's radius, or at an unheld pole, pays nothing. The day's tally is
//! saved in the "turf_poles" section (version 2, LF_TurfSavePayload) keyed by pole id and real day, so a
//! restart keeps the day's cap closed and sends no second radio tax line.
//!
//! A sale path calls Quote before its payout, pays `total - tax`, and calls Collect once the payout
//! landed. Owed and Book are the seams tests use.
class LF_StreetTax
{
	static const string FEATURE = "Turf";
	static const string REASON = "street-tax";
	static const int STREET_TAX_PCT = 10;	// lf-fixed: D17, 10% street tax
	static const int DAILY_CAP = 1500;	// lf-fixed: D17, $1,500 per pole per real day
	static const int SECONDS_PER_DAY = 86400;	// lf-fixed: a real day

	//! Pole id -> the real day its tally belongs to, and the tally that day.
	protected static ref map<string, int> s_mDay;
	protected static ref map<string, int> s_mPaid;
	protected static int s_iCollected;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mDay = null;
		s_mPaid = null;
		s_iCollected = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The real (UTC) day number of a unix time.
	static int RealDay(int unixSeconds)
	{
		if (unixSeconds <= 0)
			return 0;

		return unixSeconds / SECONDS_PER_DAY;
	}

	//------------------------------------------------------------------------------------------------
	//! STREET_TAX_PCT of a sale, rounded down; safe for any positive int (no overflow).
	static int Cut(int sale)
	{
		if (sale <= 0)
			return 0;

		return (sale / 100) * STREET_TAX_PCT + ((sale % 100) * STREET_TAX_PCT) / 100;
	}

	//------------------------------------------------------------------------------------------------
	//! What the pole has taken on this real day.
	static int PaidOn(string poleId, int day)
	{
		if (!s_mDay || !s_mPaid || s_mDay.Get(poleId) != day)
			return 0;

		return s_mPaid.Get(poleId);
	}

	//------------------------------------------------------------------------------------------------
	//! What the pole may still take on this real day.
	static int RoomOn(string poleId, int day)
	{
		return LF_Utils.MaxInt(0, DAILY_CAP - PaidOn(poleId, day));
	}

	//------------------------------------------------------------------------------------------------
	//! The holder's fund for a pole, null when nobody holds it or the holder is gone.
	protected static LF_Organization HolderFund(string poleId)
	{
		string holder = LF_TurfPoles.HolderOf(poleId);
		if (holder.IsEmpty())
			return null;

		return LF_OrganizationManager.Get(holder);
	}

	//------------------------------------------------------------------------------------------------
	//! The tax a sale of this size owes the pole today: the cut, capped by the day's room; 0 when the
	//! pole is unheld. Books nothing.
	static int Owed(string poleId, int sale, int day)
	{
		if (poleId.IsEmpty() || sale <= 0 || !HolderFund(poleId))
			return 0;

		return LF_Utils.MinInt(Cut(sale), RoomOn(poleId, day));
	}

	//------------------------------------------------------------------------------------------------
	//! Books this tax on the pole's day tally and credits the holder's fund its share (FundShare: marked
	//! tax less the laundering cut). Returns the tax booked: 0 when unheld, the amount clipped to the
	//! day's room and to what the fund can hold.
	static int Book(string poleId, int amount, int day, bool marked = false)
	{
		if (!Replication.IsServer() || poleId.IsEmpty() || amount <= 0)
			return 0;

		LF_Organization org = HolderFund(poleId);
		if (!org)
			return 0;

		int credit = LF_Utils.MinInt(amount, RoomOn(poleId, day));
		credit = LF_Utils.MinInt(credit, int.MAX - org.GetFund());
		if (credit <= 0)
			return 0;

		int share = FundShare(credit, marked);
		org.Credit(share);
		if (!s_mDay)
			s_mDay = new map<string, int>();
		if (!s_mPaid)
			s_mPaid = new map<string, int>();

		int before = PaidOn(poleId, day);
		s_mDay.Set(poleId, day);
		s_mPaid.Set(poleId, before + credit);
		s_iCollected += share;
		// The first tax of the pole's day goes out on the gang radio, once per held pole per day (TU-17, #5694).
		if (before == 0)
			LF_GangRadioTurf.NoticeTax(org.GetId(), poleId, credit);

		LF_Debug.Info(FEATURE, string.Format("street tax pole=%1 org=%2 amount=%3 marked=%4 fund+%5 today=%6/%7 fund=%8", poleId, org.GetId(), credit, marked, share, before + credit, DAILY_CAP, org.GetFund()));
		return credit;
	}

	//------------------------------------------------------------------------------------------------
	//! The pole whose tax radius holds this point, the nearest when radii overlap; "" when none.
	static string PoleAt(vector where)
	{
		array<IEntity> poles = {};
		LF_Places.FindAll(LF_TurfPoles.PLACE_KIND, poles);
		array<string> ids = {};
		array<vector> origins = {};
		array<float> radii = {};
		foreach (IEntity pole : poles)
		{
			LF_TurfPoleComponent component = LF_TurfPoleComponent.Cast(pole.FindComponent(LF_TurfPoleComponent));
			if (!component || component.GetPoleId().IsEmpty())
				continue;

			ids.Insert(component.GetPoleId());
			origins.Insert(pole.GetOrigin());
			radii.Insert(component.GetTaxRadius());
		}

		return NearestPole(where, ids, origins, radii);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure lookup: the nearest of these poles whose radius holds the point; "" when none.
	static string NearestPole(vector where, notnull array<string> ids, notnull array<vector> origins, notnull array<float> radii)
	{
		string best;
		float bestDistance = -1;
		for (int i = 0; i < ids.Count() && i < origins.Count() && i < radii.Count(); i++)
		{
			float distance = vector.DistanceXZ(where, origins[i]);
			if (distance > radii[i])
				continue;

			if (bestDistance < 0 || distance < bestDistance)
			{
				best = ids[i];
				bestDistance = distance;
			}
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! The street tax a sale of this size owes where the seller stands (server); 0 outside every held
	//! village or past the day's cap. Call before the payout and pay the seller `sale - tax`.
	static int Quote(IEntity seller, int sale, int nowUnix)
	{
		if (!Replication.IsServer() || !seller || sale <= 0)
			return 0;

		return Owed(PoleAt(seller.GetOrigin()), sale, RealDay(nowUnix));
	}

	//------------------------------------------------------------------------------------------------
	//! Books a quoted tax once the net payout landed (server): the holder's fund is credited and the
	//! day's tally grows. Whatever cannot be booked (the holder vanished in between) is paid to the
	//! seller in the sale's notes, so the seller always ends with the whole sale less what was booked.
	static int Collect(IEntity seller, int tax, bool marked, int nowUnix)
	{
		if (!Replication.IsServer() || !seller || tax <= 0)
			return 0;

		string poleId = PoleAt(seller.GetOrigin());
		int booked = Book(poleId, tax, RealDay(nowUnix), marked);
		if (booked < tax)
		{
			int back = tax - booked;
			if (marked)
				LF_MarkedCash.Add(seller, back, REASON + "-refund", true);
			else
				LF_MoneyUtils.AddCash(seller, back, REASON + "-refund", "", true);

			LF_Debug.Warn(FEATURE, string.Format("street tax at pole '%1': %2 of %3 booked, %4 paid to the seller", poleId, booked, tax, back));
		}

		return booked;
	}

	//------------------------------------------------------------------------------------------------
	//! What reaches the fund of a tax paid in these notes: marked tax less the laundering cut.
	static int FundShare(int tax, bool marked)
	{
		if (!marked || tax <= 0)
			return tax;

		LF_LaunderConfig rules = LF_LaunderConfig.GetRules();
		if (!rules || rules.m_iCutPct <= 0)
			return tax;

		int cut = LF_Utils.ClampInt(rules.m_iCutPct, 0, 100);
		return tax - (tax / 100) * cut - ((tax % 100) * cut) / 100;
	}


	//------------------------------------------------------------------------------------------------
	//! Every pole's day tally: pole ids, the real day and what it took that day, index for index.
	static void Tallies(notnull array<string> poleIds, notnull array<int> days, notnull array<int> paid)
	{
		if (!s_mDay || !s_mPaid)
			return;

		foreach (string poleId, int day : s_mDay)
		{
			int took = s_mPaid.Get(poleId);
			if (took <= 0)
				continue;

			poleIds.Insert(poleId);
			days.Insert(day);
			paid.Insert(took);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces every pole's day tally (the save load). Idempotent; the caller checks the rows.
	static void RestoreTallies(notnull array<string> poleIds, notnull array<int> days, notnull array<int> paid)
	{
		s_mDay = new map<string, int>();
		s_mPaid = new map<string, int>();
		for (int i = 0; i < poleIds.Count() && i < days.Count() && i < paid.Count(); i++)
		{
			s_mDay.Set(poleIds[i], days[i]);
			s_mPaid.Set(poleIds[i], paid[i]);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Street tax credited to funds since the last reset.
	static int Collected()
	{
		return s_iCollected;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_StreetTax's statics (LF_StaticReset finds it by reflection).
class LF_StreetTax_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_StreetTax";
	}

	override void Apply()
	{
		LF_StreetTax.ResetStatics();
	}
}
