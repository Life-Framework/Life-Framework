// LF_HideoutCaptureGuard.c - a leased hideout cannot be captured while its lease is paid (#5684, TU-7, D17).
// The farm compound and the hilltop mast are both hideouts and contested sites. A base lease whose rent is
// paid (a rent row with no day owed, LF_HideoutRent) is safe from capture; the day the rent goes unpaid, the
// lease is given up or it lapses, the site follows the ordinary capture rules again (LF_ContestedSites,
// LF_SiteHold). A captured site (#2816) pays no rent and so is never protected. Nothing is saved: the
// answer is read from the lease and rent tables on every sweep.
//------------------------------------------------------------------------------------------------

class LF_HideoutCaptureGuard
{
	static const string FEATURE = "Hideouts";
	//! The reason a capture is refused while the lease is paid.
	static const string REASON_PAID = "lease paid";

	protected static ref array<string> s_aNoted;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aNoted = null;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the site is a base lease whose rent is paid: no day owed on its rent row.
	static bool IsProtected(string hideoutId)
	{
		string lessee = LF_Hideout.GetOwner(hideoutId);
		if (lessee.IsEmpty() || LF_Hideout.IsCaptured(hideoutId))
			return false;

		LF_HideoutRentState rent = LF_HideoutRent.Find(hideoutId);
		if (!rent || rent.m_sOrgId != lessee)
			return false;

		return rent.m_iUnpaidDays <= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Why a capture of the site is refused now; "" when it may be captured (no lease, a captured site,
	//! or a lease with rent owed).
	static string RefusalFor(string hideoutId)
	{
		if (!IsProtected(hideoutId))
			return "";

		return REASON_PAID;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the site's gate for a challenger. Logs the refusal once per site until the site is
	//! capturable again, so the 5 s sweep does not flood the log.
	//! \return True when the capture may go on; false when refused (GetLastRefusal-style reason in the log).
	static bool Allows(string hideoutId, string challengerOrgId)
	{
		string refusal = RefusalFor(hideoutId);
		if (refusal.IsEmpty())
		{
			ForgetNote(hideoutId);
			return true;
		}

		if (!s_aNoted)
			s_aNoted = {};

		if (s_aNoted.Find(hideoutId) < 0)
		{
			s_aNoted.Insert(hideoutId);
			LF_Debug.Info(FEATURE, string.Format("capture of %1 by %2 refused: %3 by %4", hideoutId, challengerOrgId, refusal, LF_Hideout.GetOwner(hideoutId)));
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The site is capturable again: the next refusal is logged afresh.
	static void ForgetNote(string hideoutId)
	{
		if (!s_aNoted)
			return;

		int at = s_aNoted.Find(hideoutId);
		if (at >= 0)
			s_aNoted.Remove(at);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutCaptureGuard's statics (LF_StaticReset finds it by reflection).
class LF_HideoutCaptureGuard_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutCaptureGuard";
	}

	override void Apply()
	{
		LF_HideoutCaptureGuard.ResetStatics();
	}
}
