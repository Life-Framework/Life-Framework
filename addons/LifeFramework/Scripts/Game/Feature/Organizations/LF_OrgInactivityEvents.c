//------------------------------------------------------------------------------------------------
//! Gang inactivity events on the server bus (docs/architecture/events.md). Plain values only.

//! A gang with no member online for LF_OrgInactivity.LAPSE_DAYS lost its turf poles and hideout
//! leases (#5683, D17). Published once per lapse that took something, after the state changed.
class LF_OnOrgInactivityLapsed : LF_Event
{
	string m_sOrgId;
	int m_iDays;
	int m_iPoles;
	int m_iLeases;

	static LF_OnOrgInactivityLapsed Create(string orgId, int days, int poles, int leases)
	{
		LF_OnOrgInactivityLapsed e = new LF_OnOrgInactivityLapsed();
		e.m_sOrgId = orgId;
		e.m_iDays = days;
		e.m_iPoles = poles;
		e.m_iLeases = leases;
		return e;
	}
}
