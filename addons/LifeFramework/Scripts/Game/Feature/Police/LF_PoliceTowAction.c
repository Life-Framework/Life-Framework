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

		LF_PlayerAccount officer = LF_PoliceUtils.GetAccountForEntity(pUserEntity);
		bool onDuty = LF_PoliceUtils.IsOnDutyOfficer(officer);
		string officerUid;
		if (officer)
			officerUid = officer.GetPersistentId();

		IEntity car = LF_PoliceTow.NearestCar(pOwnerEntity);
		string refusal = LF_PoliceTow.Hook(onDuty, pOwnerEntity, car, officerUid);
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

//------------------------------------------------------------------------------------------------
//! "Unhook car" on the police tow truck (#5730): an on-duty officer lets go of the hooked car (the
//! wrong car was hooked). The hook lives on the server, so the row shows to every on-duty officer.
class LF_PoliceTowUnhookAction : ScriptedUserAction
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
		outName = "#LF-PoliceTow_Unhook";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PoliceTowUnhookAction"))
			return;

		if (!Replication.IsServer())
			return;

		if (!LF_PoliceUtils.IsOnDutyOfficer(LF_PoliceUtils.GetAccountForEntity(pUserEntity)))
		{
			LF_Debug.Warn(LF_PoliceTow.FEATURE, string.Format("unhook refused: %1 is not an on-duty officer", pUserEntity));
			return;
		}

		string vehicleId = LF_PoliceTow.Unhook(pOwnerEntity);
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		if (playerId <= 0)
			return;

		if (vehicleId.IsEmpty())
		{
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PoliceTow_Title", "#LF-PoliceTow_Empty", 4.0, LF_ENotificationType.INFO);
			return;
		}

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PoliceTow_Title", "#LF-PoliceTow_Unhooked", 5.0, LF_ENotificationType.INFO, LF_VehicleOwnership.GetPlate(vehicleId));
	}
}
