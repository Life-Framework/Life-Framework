//------------------------------------------------------------------------------------------------
class LF_VehicleBuyAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	[Attribute(ResourceName.Empty, UIWidgets.ResourcePickerThumbnail, desc: "Catalog prefab this action buys. Empty buys the first offer.", "et")]
	protected ResourceName m_sPrefab;

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return LotReady(user);
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the lot sheet: every car, its price, and Buy or what is missing (LF_VehicleLotSheet.c).
	//! The purchase itself happens when the player presses Buy on a row.
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_VehicleBuyAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn("Vehicle", "lot sheet refused: the player is not at the lot counter");
			return;
		}

		LF_VehicleLot.Show(pUserEntity, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Lot_Browse";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool LotReady(IEntity user)
	{
		if (!user || !GetOwner())
			return false;

		if (!LF_Component<LF_VehicleLotComponent>.Find(GetOwner()))
		{
			SetCannotPerformReason("#EL-Vehicle_NotSold");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Notify(IEntity user, string title, string message)
	{
		if (message.IsEmpty())
			return;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return;

		int playerId = playerManager.GetPlayerIdFromControlledEntity(user);
		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, title, message);
	}
}

//------------------------------------------------------------------------------------------------
class LF_VehicleExtraKeyAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || !GetOwner())
			return false;

		return LF_Component<LF_VehicleLotComponent>.Find(GetOwner()) != null;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_VehicleExtraKeyAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		LF_VehicleLotComponent lot = LF_Component<LF_VehicleLotComponent>.Find(pOwnerEntity);
		if (!lot)
		{
			LF_Debug.Error("Vehicle", "extra key action has no lot component");
			return;
		}

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn("Vehicle", "extra key refused: the player is not at the lot counter");
			return;
		}

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Vehicle", "extra key rejected: player UID is unavailable");
			return;
		}

		int cashCharged;
		if (!lot.IssueExtraKey(uid, pUserEntity, cashCharged))
		{
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_ExtraKey", "#EL-Vehicle_NotOwner");
			return;
		}

		LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_ExtraKey", "#EL-Vehicle_Bought");
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#EL-Vehicle_ExtraKey";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int PlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager || !user)
			return 0;

		return playerManager.GetPlayerIdFromControlledEntity(user);
	}
}

//------------------------------------------------------------------------------------------------
class LF_VehicleStoreAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user)
			return false;

		bool near = LF_VehicleGarageComponent.IsPositionNearAnyGarage(user.GetOrigin());
		bool inVehicle = false;
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (character && character.IsInVehicle())
			inVehicle = true;

		if (!LF_Garage.ParkAllowed(true, inVehicle, near))
		{
			if (inVehicle)
				SetCannotPerformReason("#LF-Garage_StepOut");
			else
				SetCannotPerformReason("#EL-Vehicle_NoSpawn");

			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_VehicleStoreAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Vehicle", "store rejected: player UID is unavailable");
			return;
		}

		bool inVehicle = false;
		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (character && character.IsInVehicle())
			inVehicle = true;

		LF_VehicleGarageComponent garage = LF_VehicleGarageComponent.FindAt(pUserEntity.GetOrigin());
		int slotCap = LF_GarageSlots.CapOf(uid);
		string refusalReason;
		if (!LF_Garage.CanPark(true, inVehicle, garage != null, LF_GarageSlots.UsedBy(uid), slotCap, refusalReason))
		{
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", refusalReason, 4.0, LF_ENotificationType.WARNING, slotCap.ToString());
			return;
		}

		// Storing takes the car off the street, so only the owner's car parked at this garage counts.
		string vehicleId = PickVehicleId(uid, garage, pOwnerEntity, pUserEntity);
		if (vehicleId.IsEmpty())
		{
			LF_Debug.Warn("Vehicle", string.Format("store refused: no vehicle of %1 is parked at this garage", uid));
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", "#LF-Garage_VehicleTooFar");
			return;
		}

		// A hangar helicopter is kept at the hangar pad only (#5384): say so, in words.
		string aircraftKey = LF_Garage.TownStoreAircraftKey(vehicleId);
		if (!aircraftKey.IsEmpty())
		{
			LF_Debug.Warn("Vehicle", string.Format("store refused: %1 is a hangar helicopter, a town garage does not keep it", vehicleId));
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", aircraftKey, 4.0, LF_ENotificationType.WARNING);
			return;
		}

		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (!vehicle || !LF_VehicleGarageComponent.SharesGarage(garage.GetOwner().GetOrigin(), pUserEntity.GetOrigin(), vehicle.GetOrigin()))
		{
			LF_Debug.Warn("Vehicle", string.Format("store refused: vehicle %1 and player %2 are not at one garage", vehicleId, uid));
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", "#LF-Garage_VehicleTooFar");
			return;
		}

		string refusalKey = LF_Garage.StoreRefusalKey(vehicle, vehicleId, uid);
		if (!refusalKey.IsEmpty())
		{
			LF_Debug.Warn("Vehicle", string.Format("store refused: vehicle %1 (%2)", vehicleId, refusalKey));
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", refusalKey, 4.0, LF_ENotificationType.WARNING);
			return;
		}

		// A stranger in the car is put out (no keyholder is seated, checked above); a seat that stays taken keeps the car.
		LF_Garage.StopAndEject(vehicle);
		if (LF_Garage.HasOccupants(vehicle))
		{
			LF_Debug.Warn("Vehicle", string.Format("store refused: vehicle %1 still has someone seated after the eject; try again", vehicleId));
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", "#LF-Garage_Occupied", 4.0, LF_ENotificationType.WARNING);
			return;
		}

		if (!LF_VehicleOwnership.Store(vehicleId, uid))
		{
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", "#EL-Vehicle_NotOwner");
			return;
		}

		LF_PlayerInteraction.PlayGesture(pUserEntity, LF_PlayerInteraction.GESTURE_POINT);
		LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Store", "#LF-Garage_Stored", 5.0, LF_ENotificationType.SUCCESS, LF_VehicleOwnership.GetPlate(vehicleId));
	}

	//------------------------------------------------------------------------------------------------
	//! The garage counter stores the owner's car parked at the garage.
	protected string PickVehicleId(string uid, LF_VehicleGarageComponent garage, IEntity actionOwner, IEntity user)
	{
		// The owner's car first: a helicopter landed beside the counter must not shadow it (#5384).
		string carId = LF_VehicleOwnership.OwnedVehicleNear(uid, garage.GetOwner().GetOrigin(), LF_GarageConfig.GarageRadius());
		if (!carId.IsEmpty())
			return carId;

		return LF_VehicleOwnership.OwnedVehicleNear(uid, garage.GetOwner().GetOrigin(), LF_GarageConfig.GarageRadius(), true);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#EL-Vehicle_Store";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int PlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager || !user)
			return 0;

		return playerManager.GetPlayerIdFromControlledEntity(user);
	}
}

//------------------------------------------------------------------------------------------------
//! "Store in garage" on the car itself: the same server park path and refusals as the garage
//! counter (owner only, on foot, car and player within one garage's radius), but it stores this car.
class LF_VehicleStoreHereAction : LF_VehicleStoreAction
{
	//------------------------------------------------------------------------------------------------
	//! \return True when offered: the owner on foot, car and user sharing one garage.
	static bool IsOffered(bool isOwner, bool inVehicle, bool garageFound, vector garageOrigin, vector playerOrigin, vector vehicleOrigin)
	{
		if (!LF_Garage.ParkAllowed(isOwner, inVehicle, garageFound))
			return false;

		return LF_VehicleGarageComponent.SharesGarage(garageOrigin, playerOrigin, vehicleOrigin);
	}

	//------------------------------------------------------------------------------------------------
	//! The vehicle id when `uid` owns this car, else "". The server reads the ownership tables. A client
	//! has none (they fill on the server only, #3366), so it reads the owner key the lock replicates;
	//! that only decides whether the row shows, the server re-checks the tables on PerformAction.
	//! \param useTables True on the server; false for the client branch (tests call it too).
	static string OwnedIdFor(IEntity vehicle, string uid, bool useTables)
	{
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(vehicle);
		if (!vehicleLock || uid.IsEmpty())
			return "";

		string vehicleId = vehicleLock.GetVehicleIdentifier();
		if (vehicleId.IsEmpty())
			return "";

		if (!useTables)
		{
			if (LF_VehicleLockComponent.OwnerMatches(vehicleLock.GetOwnerUid(), uid))
				return vehicleId;

			return "";
		}

		if (LF_VehicleOwnership.GetOwner(vehicleId) != uid)
			return "";

		if (LF_VehicleOwnership.GetVehicle(vehicleId) != vehicle)
			return "";

		return vehicleId;
	}

	//------------------------------------------------------------------------------------------------
	protected string OwnedId(IEntity vehicle, IEntity user)
	{
		if (!user)
			return "";

		return OwnedIdFor(vehicle, LF_Utils.GetPlayerUID(user), Replication.IsServer());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Vehicles"))
			return false;

		if (!user || !GetOwner() || OwnedId(GetOwner(), user).IsEmpty())
			return false;

		LF_VehicleGarageComponent garage = LF_VehicleGarageComponent.FindAt(GetOwner().GetOrigin());
		if (!garage)
			return false;

		bool inVehicle = false;
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (character && character.IsInVehicle())
			inVehicle = true;

		return IsOffered(true, inVehicle, true, garage.GetOwner().GetOrigin(), user.GetOrigin(), GetOwner().GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override protected string PickVehicleId(string uid, LF_VehicleGarageComponent garage, IEntity actionOwner, IEntity user)
	{
		return OwnedId(actionOwner, user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Garage_StoreHere";
		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_VehicleRetrieveAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user)
			return false;

		if (!LF_VehicleGarageComponent.IsPositionNearAnyGarage(user.GetOrigin()))
		{
			SetCannotPerformReason("#EL-Vehicle_NoSpawn");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_VehicleRetrieveAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Vehicle", "retrieve rejected: player UID is unavailable");
			return;
		}

		LF_VehicleGarageComponent garage = LF_Component<LF_VehicleGarageComponent>.Find(pOwnerEntity);
		if (!garage || garage.GetPadId().IsEmpty())
		{
			LF_Debug.Error("Vehicle", "retrieve refused: this garage has no pad");
			return;
		}

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn("Vehicle", "retrieve refused: the player is not at the garage");
			return;
		}

		string vehicleId = LF_VehicleOwnership.LatestStored(uid);
		if (vehicleId.IsEmpty())
		{
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Retrieve", "#LF-Garage_NothingStored", 4.0, LF_ENotificationType.WARNING);
			return;
		}

		bool onLotBay;
		if (!LF_VehicleOwnership.RetrieveAt(vehicleId, uid, garage.GetPadId(), onLotBay, pUserEntity))
		{
			LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Retrieve", "#LF-Garage_PadBusy", 4.0, LF_ENotificationType.WARNING);
			return;
		}

		LF_PlayerInteraction.PlayGesture(pUserEntity, LF_PlayerInteraction.GESTURE_POINT);
		string doneKey = "#LF-Garage_Retrieved";
		if (onLotBay)
			doneKey = "#LF-Garage_RetrievedBay";

		LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), "#EL-Vehicle_Retrieve", doneKey, 5.0, LF_ENotificationType.SUCCESS, LF_VehicleOwnership.GetPlate(vehicleId), LF_NotificationManagerComponent.SLOT_VEHICLE);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#EL-Vehicle_Retrieve";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int PlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager || !user)
			return 0;

		return playerManager.GetPlayerIdFromControlledEntity(user);
	}
}
