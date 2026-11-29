//------------------------------------------------------------------------------------------------
//! The client half of the landing rule (WW-13, #5290): the server tells each rider of a helicopter held after
//! an off-pad touchdown, so the get-out row hides on their machine too. The held state is keyed by the
//! vehicle's RplId (an EntityID is not the same on both machines) and is never saved.
//------------------------------------------------------------------------------------------------
class LF_LandingRuleClient
{
	protected static ref array<RplId> s_aHeld;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aHeld = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: whether the server told this machine the vehicle is held.
	static bool IsHeld(IEntity vehicle)
	{
		if (!s_aHeld || !vehicle)
			return false;

		RplComponent rpl = RplComponent.Cast(vehicle.FindComponent(RplComponent));
		if (!rpl)
			return false;

		return s_aHeld.Contains(rpl.Id());
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the server's answer arrived.
	static void Apply(RplId vehicleId, bool held)
	{
		if (!s_aHeld)
			s_aHeld = {};

		if (held)
		{
			if (!s_aHeld.Contains(vehicleId))
				s_aHeld.Insert(vehicleId);

			return;
		}

		s_aHeld.RemoveItem(vehicleId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: tell every player seated in the vehicle (the listen host included).
	static void Tell(IEntity vehicle, bool held)
	{
		RplComponent rpl = RplComponent.Cast(vehicle.FindComponent(RplComponent));
		SCR_BaseCompartmentManagerComponent compartments = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!rpl || !compartments)
			return;

		array<IEntity> occupants = {};
		compartments.GetOccupants(occupants);
		foreach (IEntity occupant : occupants)
		{
			int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(occupant);
			if (playerId <= 0)
				continue;

			SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
			if (controller)
				controller.LF_LandingHold(rpl.Id(), held);
		}
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Server: tell this controller's player a helicopter is held (or free). The listen host's own controller
	//! is local, so it applies the answer directly (an RPC is never executed on the sender).
	void LF_LandingHold(RplId vehicleId, bool held)
	{
		if (GetGame().GetPlayerController() == this)
		{
			LF_LandingRuleClient.Apply(vehicleId, held);
			return;
		}

		Rpc(RpcDo_LF_LandingHold, vehicleId, held);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_LandingHold(RplId vehicleId, bool held)
	{
		LF_LandingRuleClient.Apply(vehicleId, held);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_LandingRuleClient's statics (LF_StaticReset finds it by reflection).
class LF_LandingRuleClient_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_LandingRuleClient";
	}

	override void Apply()
	{
		LF_LandingRuleClient.ResetStatics();
	}
}
