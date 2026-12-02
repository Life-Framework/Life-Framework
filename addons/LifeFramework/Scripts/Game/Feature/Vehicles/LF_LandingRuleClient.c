//------------------------------------------------------------------------------------------------
//! The replicated half of the landing rule (WW-13, #5290; #5411): the hold after an off-pad touchdown in a town is
//! a replicated flag on the vehicle itself. Every machine reads it the same way, so a rider who boards after the
//! touchdown, a late joiner and a dedicated-server client all see the hold, and no machine keeps a stale copy after
//! its player leaves (there is no per-client list to forget). Server-written only; never saved.
//------------------------------------------------------------------------------------------------
modded class Vehicle
{
	[RplProp()]
	protected bool m_bLF_LandingHeld;

	//------------------------------------------------------------------------------------------------
	//! Server: set or clear the hold. Bumped only on a real change.
	void LF_SetLandingHeld(bool held)
	{
		if (!Replication.IsServer() || held == m_bLF_LandingHeld)
			return;

		m_bLF_LandingHeld = held;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Any machine: whether the landing rule holds this vehicle (nobody gets out).
	bool LF_IsLandingHeld()
	{
		return m_bLF_LandingHeld;
	}
}
