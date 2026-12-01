//------------------------------------------------------------------------------------------------
//! "Hook car" on the police tow truck (#5730): an on-duty officer hooks the nearest owned civilian
//! car beside the truck (LF_PoliceTow). The client only hides the row from players off duty; the
//! server re-reads the officer's real account and runs every refusal.
class LF_PoliceTowHookAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police"))
			return false;

		return LF_PoliceUtils.IsOnDutyCharacter(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-PoliceTow_Hook";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PoliceTowHookAction"))
			return;

		if (!Replication.IsServer())
			return;

		bool onDuty = LF_PoliceUtils.IsOnDutyOfficer(LF_PoliceUtils.GetAccountForEntity(pUserEntity));
		IEntity car = LF_PoliceTow.NearestCar(pOwnerEntity);
		string refusal = LF_PoliceTow.Hook(onDuty, pOwnerEntity, car);
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		if (playerId <= 0)
			return;

		if (!refusal.IsEmpty())
		{
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PoliceTow_Title", refusal, 4.0, LF_ENotificationType.WARNING);
			return;
		}

		string vehicleId = LF_PoliceTow.HookedOn(pOwnerEntity);
		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PoliceTow_Title", "#LF-PoliceTow_Hooked", 5.0, LF_ENotificationType.INFO, LF_VehicleOwnership.GetPlate(vehicleId));
	}
}
