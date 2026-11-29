//------------------------------------------------------------------------------------------------
//! Hideout events on the server bus (docs/architecture/events.md). Fields are plain values: hideout
//! and organisation ids, never IEntity or EntityID. Published on the server only, after the state
//! change happened. A new event of this feature is appended to this file, not to a central list.

//! The lease of a site changed (#2834): an organisation took it (`m_bLeased` true) or lost it (false:
//! given up, lapsed idle, captured away, organisation emptied). A capture publishes the loss for the
//! old lessee and the lease for the new one. The org ledger reads it to refresh an open page.
class LF_OnHideoutLeaseChanged : LF_Event
{
	string m_sHideoutId;
	string m_sOrgId;
	bool m_bLeased;

	static LF_OnHideoutLeaseChanged Create(string hideoutId, string orgId, bool leased)
	{
		LF_OnHideoutLeaseChanged e = new LF_OnHideoutLeaseChanged();
		e.m_sHideoutId = hideoutId;
		e.m_sOrgId = orgId;
		e.m_bLeased = leased;
		return e;
	}
}

//------------------------------------------------------------------------------------------------
//! An organisation took a new lease on a site (#5291): a desk lease (a base, at most
//! LF_Hideout.MAX_BASE_LEASES) or a capture. Not published for a lease it already held, nor by a save
//! load (a subscriber reads LF_HideoutRegistry after the load). The hideout perks (HO-2 to HO-6) subscribe.
class LF_OnHideoutLeased : LF_Event
{
	string m_sHideoutId;
	string m_sOrgId;

	static LF_OnHideoutLeased Create(string hideoutId, string orgId)
	{
		LF_OnHideoutLeased e = new LF_OnHideoutLeased();
		e.m_sHideoutId = hideoutId;
		e.m_sOrgId = orgId;
		return e;
	}
}

//------------------------------------------------------------------------------------------------
//! An organisation lost a site (#5291): given up, lapsed idle, captured away or the organisation
//! emptied; `m_sReason` is the reason LF_Hideout.Release logged. Not published by a save load.
class LF_OnHideoutReleased : LF_Event
{
	string m_sHideoutId;
	string m_sOrgId;
	string m_sReason;

	static LF_OnHideoutReleased Create(string hideoutId, string orgId, string reason)
	{
		LF_OnHideoutReleased e = new LF_OnHideoutReleased();
		e.m_sHideoutId = hideoutId;
		e.m_sOrgId = orgId;
		e.m_sReason = reason;
		return e;
	}
}
