// LF_Garage.c — garage it to keep it (decision 2026-11-07).
//
// A vehicle survives a restart only when it is stored in a garage. Parking at the garage takes
// the car off the street into its record; the key stays in the owner's pocket. Retrieve places
// it on the garage's own pad. At restart every owned vehicle that was not stored is at the
// impound lot (LF_VehicleOwnership.IsImpounded), and the impound desk hands it back for the
// configured fee in carried cash. Reading the garage, or the impound desk, opens a ledger card
// that lists the reader's vehicles: model, plate, and where each one is.
//
// The lot sells; the garage and the impound desk do not. The old catalog screen here duplicated
// the lot's buy path and was unreachable from the world, so it is gone.

//------------------------------------------------------------------------------------------------
//! Garage and impound values. Loaded from Configs/Vehicles/LF_Garage.conf.
[BaseContainerProps(configRoot: true)]
class LF_GarageConfig
{
	static const ResourceName CONFIG_PATH = "{6A1E5C0D2B7F4E93}Configs/Vehicles/LF_Garage.conf";
	static const string OVERLAY_NAME = "garage";
	//! Used when the config does not resolve, so the desk still works and the error is logged.
	static const int DEFAULT_IMPOUND_FEE = 250;
	static const float DEFAULT_DESK_REACH = 5;
	static const float DEFAULT_GARAGE_RADIUS = 15;
	static const float DEFAULT_PAD_OCCUPIED_RADIUS = 3;
	static const int DEFAULT_BASE_SLOTS = 2; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const int DEFAULT_MAX_SLOTS = 6; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const int DEFAULT_SLOT_PRICE_START = 500; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const int DEFAULT_SLOT_PRICE_STEP = 250; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const int DEFAULT_TOW_AFTER_MINUTES = 60; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const int DEFAULT_TOW_FEE = 150; // lf-fixed: fallback when the conf does not resolve; the live value is the config field
	static const float DEFAULT_TOW_EXEMPT_NEAR_GARAGE = 30; // lf-fixed: fallback when the conf does not resolve; the live value is the config field

	[Attribute("250", UIWidgets.Auto, "Impound fee in carried cash to collect one vehicle. 0 releases for free")]
	int m_iImpoundFee;

	[Attribute("5", UIWidgets.Auto, "Metres a player may stand from a garage or impound desk for the server to accept a desk action", params: "1 30")]
	float m_fDeskReach;

	[Attribute("15", UIWidgets.Auto, "Metres from a garage within which a player and their vehicle can park or retrieve", params: "3 100")]
	float m_fGarageRadius;

	[Attribute("3", UIWidgets.Auto, "Metres around a vehicle pad that count as occupied by a parked vehicle", params: "1 20")]
	float m_fPadOccupiedRadius;

	[Attribute("2", UIWidgets.Auto, "Garage slots every character has for free (#774)", params: "0 20")]
	int m_iBaseSlots;

	[Attribute("6", UIWidgets.Auto, "Most garage slots one character can hold, bought ones included", params: "1 50")]
	int m_iMaxSlots;

	[Attribute("500", UIWidgets.Auto, "Price of the first bought slot, in cash", params: "0 1000000")]
	int m_iSlotPriceStart;

	[Attribute("250", UIWidgets.Auto, "Added to the price for each slot bought after the first", params: "0 1000000")]
	int m_iSlotPriceStep;

	[Attribute("60", UIWidgets.Auto, "Minutes a street vehicle may stand unattended before it is towed (#774)", params: "1 10000")]
	int m_iTowAfterMinutes;

	[Attribute("150", UIWidgets.Auto, "Fee in carried cash to collect a towed vehicle", params: "0 1000000")]
	int m_iTowFee;

	[Attribute("30", UIWidgets.Auto, "Metres from a garage within which a standing vehicle is never towed", params: "0 500")]
	float m_fTowExemptNearGarage;

	protected static ref LF_GarageConfig s_Config;
	protected static bool s_bLoadAttempted;

	//------------------------------------------------------------------------------------------------
	//! World end: drop the cached config so the next world loads its own.
	static void ResetStatics()
	{
		s_Config = null;
		s_bLoadAttempted = false;
	}

//------------------------------------------------------------------------------------------------
	//! The loaded config, or null (logged once) when the file does not resolve.
	static LF_GarageConfig Get()
	{
		if (s_bLoadAttempted)
			return s_Config;

		s_bLoadAttempted = true;
		Resource container = BaseContainerTools.LoadContainer(CONFIG_PATH);
		if (!container || !container.GetResource())
		{
			LF_Debug.Error("Garage", string.Format("garage config does not resolve: %1", CONFIG_PATH));
			return null;
		}

		s_Config = LF_GarageConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(container.GetResource().ToBaseContainer()));
		if (!s_Config)
			LF_Debug.Error("Garage", string.Format("garage config has an unexpected root class: %1", CONFIG_PATH));
		else
			s_Config.ApplyLayers();

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: forget the loaded config so the next Get() reads the file and its pack layers again.
	static void Reload()
	{
		ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! Lays each pack overlay of this class over the core values, in load order (LF_ConfigOverlay).
	//! An overlay sets only the fields it writes.
	void ApplyLayers()
	{
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(CONFIG_PATH, LF_GarageConfig, OVERLAY_NAME, resources, names);
		foreach (int i, Resource resource : resources)
		{
			int changed = ApplyPackContainer(resource.GetResource().ToBaseContainer(), names[i]);
			LF_Debug.Info("Garage", string.Format("garage: pack overlay %1 changed %2 fields (base %3, max %4, first slot %5)", names[i], changed, m_iBaseSlots, m_iMaxSlots, m_iSlotPriceStart));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Copies the fields one pack overlay writes directly. A value below its floor is refused and
	//! logged; the earlier value stays. The cap never drops below the free slots.
	//! \return Fields changed.
	int ApplyPackContainer(notnull BaseContainer root, string source)
	{
		int changed;
		int value;
		if (PatchInt(root, "m_iImpoundFee", 0, source, value))
		{
			m_iImpoundFee = value;
			changed++;
		}

		if (PatchInt(root, "m_iBaseSlots", 0, source, value))
		{
			m_iBaseSlots = value;
			changed++;
		}

		if (PatchInt(root, "m_iMaxSlots", 1, source, value))
		{
			m_iMaxSlots = value;
			changed++;
		}

		if (PatchInt(root, "m_iSlotPriceStart", 0, source, value))
		{
			m_iSlotPriceStart = value;
			changed++;
		}

		if (PatchInt(root, "m_iSlotPriceStep", 0, source, value))
		{
			m_iSlotPriceStep = value;
			changed++;
		}

		if (PatchInt(root, "m_iTowAfterMinutes", 1, source, value))
		{
			m_iTowAfterMinutes = value;
			changed++;
		}

		if (PatchInt(root, "m_iTowFee", 0, source, value))
		{
			m_iTowFee = value;
			changed++;
		}

		float distance;
		if (root.IsVariableSetDirectly("m_fTowExemptNearGarage") && root.Get("m_fTowExemptNearGarage", distance) && distance >= 0)
		{
			m_fTowExemptNearGarage = distance;
			changed++;
		}

		if (m_iMaxSlots < m_iBaseSlots)
		{
			LF_Debug.Error("Garage", string.Format("garage: %1 leaves max slots %2 under the %3 free ones; the cap is the free slots", source, m_iMaxSlots, m_iBaseSlots));
			m_iMaxSlots = m_iBaseSlots;
		}

		return changed;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the overlay writes `field` directly with a value at or above `floor`; a
	//! value under it is logged and refused.
	protected static bool PatchInt(notnull BaseContainer root, string field, int floor, string source, out int value)
	{
		if (!root.IsVariableSetDirectly(field) || !root.Get(field, value))
			return false;

		if (value < floor)
		{
			LF_Debug.Error("Garage", string.Format("garage: %1 sets %2 to %3, below %4; keeping the earlier value", source, field, value, floor));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static int ImpoundFee()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_IMPOUND_FEE;

		return config.m_iImpoundFee;
	}

	//------------------------------------------------------------------------------------------------
	static float DeskReach()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_DESK_REACH;

		return config.m_fDeskReach;
	}

	//------------------------------------------------------------------------------------------------
	static float GarageRadius()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_GARAGE_RADIUS;

		return config.m_fGarageRadius;
	}

	//------------------------------------------------------------------------------------------------
	static float PadOccupiedRadius()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_PAD_OCCUPIED_RADIUS;

		return config.m_fPadOccupiedRadius;
	}

	//------------------------------------------------------------------------------------------------
	static int BaseSlots()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_BASE_SLOTS;

		return config.m_iBaseSlots;
	}

	//------------------------------------------------------------------------------------------------
	static int MaxSlots()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_MAX_SLOTS;

		return config.m_iMaxSlots;
	}

	//------------------------------------------------------------------------------------------------
	static int SlotPriceStart()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_SLOT_PRICE_START;

		return config.m_iSlotPriceStart;
	}

	//------------------------------------------------------------------------------------------------
	static int SlotPriceStep()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_SLOT_PRICE_STEP;

		return config.m_iSlotPriceStep;
	}

	//------------------------------------------------------------------------------------------------
	static int TowAfterMinutes()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_TOW_AFTER_MINUTES;

		return config.m_iTowAfterMinutes;
	}

	//------------------------------------------------------------------------------------------------
	static int TowFee()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_TOW_FEE;

		return config.m_iTowFee;
	}

	//------------------------------------------------------------------------------------------------
	static float TowExemptNearGarage()
	{
		LF_GarageConfig config = Get();
		if (!config)
			return DEFAULT_TOW_EXEMPT_NEAR_GARAGE;

		return config.m_fTowExemptNearGarage;
	}
}

//------------------------------------------------------------------------------------------------
class LF_Garage
{
	//------------------------------------------------------------------------------------------------
	static bool ParkAllowed(bool isOwner, bool inVehicle, bool garageNearby)
	{
		if (!isOwner)
			return false;

		if (inVehicle)
			return false;

		if (!garageNearby)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool CanPark(bool isOwner, bool inVehicle, bool garageNearby)
	{
		if (!isOwner)
		{
			LF_Debug.Log("Garage", "park refused: not the owner");
			return false;
		}

		if (inVehicle)
		{
			LF_Debug.Log("Garage", "park refused: still in the vehicle");
			return false;
		}

		if (!garageNearby)
		{
			LF_Debug.Log("Garage", "park refused: no garage nearby");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! CanPark plus the slot cap (#2655): an owner whose stored vehicles already fill slotCap is
	//! refused. reasonKey is the string key naming why ("" when parking is allowed); a caller
	//! shows it with the cap as its argument.
	static bool CanPark(bool isOwner, bool inVehicle, bool garageNearby, int slotsUsed, int slotCap, out string reasonKey)
	{
		reasonKey = "";
		if (!CanPark(isOwner, inVehicle, garageNearby))
		{
			reasonKey = "#LF-Garage_StepOut";
			return false;
		}

		if (slotsUsed >= slotCap)
		{
			LF_Debug.Log("Garage", string.Format("park refused: all %1 garage slots are in use", slotCap));
			reasonKey = "#LF-Garage_SlotsFull";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when user stands within the configured desk reach of desk.
	static bool WithinReach(IEntity user, IEntity desk)
	{
		if (!user || !desk)
			return false;

		return vector.Distance(user.GetOrigin(), desk.GetOrigin()) <= LF_GarageConfig.DeskReach();
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the vehicle's storages hold an item beyond the prefab's own fill (the
	//! MultiSlots a stock car spawns with, such as the S105's two field dressings). The garage keeps
	//! the cargo since #2809 (LF_VehicleOwnership.CaptureCargo); the stolen-car recover still asks
	//! the officer to search the car first.
	static bool HasCargo(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		map<string, int> stockFill = new map<string, int>();
		CollectStockFill(vehicle, stockFill);

		array<Managed> storages = {};
		vehicle.FindComponents(BaseInventoryStorageComponent, storages);
		array<IEntity> items = {};
		foreach (Managed managed : storages)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(managed);
			if (!storage)
				continue;

			items.Clear();
			storage.GetAll(items);
			foreach (IEntity item : items)
			{
				string guid = PrefabGuid(item);
				int left = stockFill.Get(guid);
				if (guid.IsEmpty() || left <= 0)
					return true;

				stockFill.Set(guid, left - 1);
			}
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Fills stockFill with prefab GUID -> count of the items vehicle's prefab puts in its storages.
	protected static void CollectStockFill(notnull IEntity vehicle, notnull map<string, int> stockFill)
	{
		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return;

		Resource resource = Resource.Load(prefabData.GetPrefabName());
		if (!resource || !resource.IsValid())
			return;

		IEntitySource source = resource.GetResource().ToEntitySource();
		array<IEntityComponentSource> storageSources = {};
		SCR_BaseContainerTools.FindComponentSourcesOfClass(source, BaseInventoryStorageComponent, false, storageSources);
		foreach (IEntityComponentSource storageSource : storageSources)
		{
			BaseContainerList slots = storageSource.GetObjectArray("MultiSlots");
			if (!slots)
				continue;

			for (int i, count = slots.Count(); i < count; i++)
			{
				BaseContainer slot = slots.Get(i);
				BaseContainer slotTemplate = slot.GetObject("SlotTemplate");
				if (!slotTemplate)
					continue;

				ResourceName prefab;
				slotTemplate.Get("Prefab", prefab);
				int numSlots = 1;
				slot.Get("NumSlots", numSlots);
				string guid = GuidOf(prefab);
				if (!guid.IsEmpty())
					stockFill.Set(guid, stockFill.Get(guid) + numSlots);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string PrefabGuid(IEntity item)
	{
		if (!item || !item.GetPrefabData())
			return "";

		return GuidOf(item.GetPrefabData().GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	//! "{GUID}path" -> "GUID"; empty when the name carries none.
	protected static string GuidOf(ResourceName prefab)
	{
		string name = prefab;
		int close = name.IndexOf("}");
		if (!name.StartsWith("{") || close < 2)
			return "";

		return name.Substring(1, close - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when anyone is seated in vehicle. Storing deletes the vehicle with its children.
	static bool HasOccupants(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		SCR_BaseCompartmentManagerComponent compartments = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!compartments)
			return false;

		array<IEntity> occupants = {};
		compartments.GetOccupants(occupants);
		return !occupants.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! The store rule for one person seated in the car (#2411 follow-up): the owner and anyone
	//! carrying the car's key block the store (they step out themselves); everyone else is ejected
	//! by the store, so a stranger in an unlocked car cannot keep its owner from garaging it.
	static bool OccupantBlocksStore(bool isOwner, bool holdsKey)
	{
		return isOwner || holdsKey;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the owner, or a player carrying the car's key, is seated in vehicle.
	static bool KeyholderInside(IEntity vehicle, string vehicleId, string ownerUid)
	{
		if (!vehicle)
			return false;

		SCR_BaseCompartmentManagerComponent compartments = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!compartments)
			return false;

		array<IEntity> occupants = {};
		compartments.GetOccupants(occupants);
		string keyId = LF_VehicleOwnership.GetKeyId(vehicleId);
		foreach (IEntity occupant : occupants)
		{
			string uid = LF_Utils.GetPlayerUID(occupant);
			bool isOwner = !ownerUid.IsEmpty() && uid == ownerUid;
			if (OccupantBlocksStore(isOwner, LF_VehicleOwnership.HoldsKey(occupant, keyId)))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Why vehicle cannot go into the garage as it is, as a string key; empty when it can.
	//! A car with the owner or a keyholder still seated is refused (#2411). Cargo does not refuse:
	//! the record keeps it (#2809), and the garage has no capacity limit that would need it. Other occupants do not refuse: the store ejects them (StopAndEject) and Store
	//! checks the seats again before deleting, so a player is never deleted with the car.
	static string StoreRefusalKey(IEntity vehicle, string vehicleId, string ownerUid)
	{
		if (KeyholderInside(vehicle, vehicleId, ownerUid))
			return "#LF-Garage_Occupied";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Why a town garage's Store refuses this vehicle as an aircraft, as a string key; empty when it does
	//! not. A hangar helicopter (#5286) is kept at the hangar pad only (#5384). The hangar's own put-away
	//! goes through LF_VehicleOwnership.Store and never asks this.
	static string TownStoreAircraftKey(string vehicleId)
	{
		if (LF_VehicleOwnership.IsHangarVehicle(vehicleId))
			return "#LF-Garage_Aircraft";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static void StopAndEject(IEntity vehicle)
	{
		if (!vehicle)
		{
			LF_Debug.Error("Garage", "park skipped: no vehicle");
			return;
		}

		VehicleControllerComponent controller = VehicleControllerComponent.Cast(vehicle.FindComponent(VehicleControllerComponent));
		if (controller)
			controller.StopEngine();

		SCR_BaseCompartmentManagerComponent compartments = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!compartments)
		{
			LF_Debug.Error("Garage", "park skipped: no compartments");
			return;
		}

		array<IEntity> occupants = {};
		compartments.GetOccupants(occupants);
		foreach (IEntity occupant : occupants)
		{
			ChimeraCharacter character = ChimeraCharacter.Cast(occupant);
			if (!character)
				continue;

			CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
			if (!access)
				continue;

			if (!access.GetOutVehicle(EGetOutType.TELEPORT, 0, ECloseDoorAfterActions.CLOSE_DOOR, false))
				LF_Debug.Error("Garage", "park eject failed");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the reader's ledger as parallel arrays (LF_VehicleGarageDialog.LedgerRows order).
	static void CollectLedger(string ownerUid, notnull array<string> nameKeys, notnull array<string> plates, notnull array<int> places)
	{
		array<ref LF_VehicleGarageRow> rows = LF_VehicleGarageDialog.LedgerRows(ownerUid);
		foreach (LF_VehicleGarageRow row : rows)
		{
			nameKeys.Insert(row.m_sLabelKey);
			plates.Insert(row.m_sPlate);
			places.Insert(row.m_iPlace);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open the reader's ledger on their machine.
	static bool ShowLedger(IEntity reader, IEntity desk)
	{
		if (!Replication.IsServer() || !reader)
			return false;

		string uid = LF_Utils.GetPlayerUID(reader);
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Garage", "ledger refused: player UID is unavailable");
			return false;
		}

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(reader);
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!controller)
		{
			LF_Debug.Warn("Garage", "ledger refused: the reader has no player controller");
			return false;
		}

		array<string> nameKeys = {};
		array<string> plates = {};
		array<int> places = {};
		CollectLedger(uid, nameKeys, plates, places);
		int ledgerFee = LF_GarageConfig.ImpoundFee();
		string nextOut = LF_VehicleOwnership.LatestImpounded(uid);
		if (!nextOut.IsEmpty())
			ledgerFee = LF_VehicleTow.FeeOf(nextOut);
		controller.LF_ShowGarageLedger(nameKeys, plates, places, ledgerFee, LF_NetworkUtils.GetRplId(desk));
		LF_Debug.Info("Garage", string.Format("ledger shown to %1: %2 vehicle(s)", uid, nameKeys.Count()));
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The ledger card: one paper sheet, client-only. Closes on Close, MenuBack, death, losing the
//! character, or walking CLOSE_DISTANCE meters from the desk it was read at.
class LF_GarageLedger
{
	// lf-fixed: UI close distance of an interaction sheet, an interaction-feel constant, not a balance value
	static const float CLOSE_DISTANCE = 5;
	static const int PLACE_STORED = 0;
	static const int PLACE_IMPOUNDED = 1;
	static const int PLACE_STREET = 2;

	protected static ref LF_UIScreen s_Screen;

	//------------------------------------------------------------------------------------------------
	//! \return One ROW per vehicle (model, plate, where it is), the fee line when any is impounded.
	static array<ref LF_UIPart> BuildParts(array<string> nameKeys, array<string> plates, array<int> places, int fee)
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, "LedgerTitle", "#LF-Garage_LedgerTitle"));

		int count = 0;
		if (nameKeys && plates && places && nameKeys.Count() == plates.Count() && nameKeys.Count() == places.Count())
			count = nameKeys.Count();
		else if (nameKeys && nameKeys.Count() > 0)
			LF_Debug.Error("Garage", "ledger rows skipped: name, plate, and place lists differ in length");

		bool anyImpounded = false;
		for (int i = 0; i < count; i++)
		{
			string where = "#LF-Garage_LedgerStored";
			if (places.Get(i) == PLACE_IMPOUNDED)
			{
				where = "#LF-Garage_LedgerImpounded";
				anyImpounded = true;
			}
			else if (places.Get(i) == PLACE_STREET)
			{
				where = "#LF-Garage_LedgerStreet";
			}

			string line = WidgetManager.Translate("#LF-Garage_LedgerRow", WidgetManager.Translate(nameKeys.Get(i)), plates.Get(i), WidgetManager.Translate(where));
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LedgerRow" + i, line));
		}

		if (count == 0)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LedgerEmpty", "#LF-Garage_LedgerEmpty"));

		if (anyImpounded)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LedgerFee", LF_Terms.Text("#LF-Garage_LedgerFee", fee.ToString())));

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.CLOSE, "LedgerCloseButton", "#LF-Garage_LedgerClose"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	static LF_UIScreen Open(array<string> nameKeys, array<string> plates, array<int> places, int fee, IEntity desk)
	{
		Hide();
		s_Screen = LF_UIScreen.Open(BuildParts(nameKeys, plates, places, fee));
		if (!s_Screen)
		{
			LF_Debug.Error("Garage", "ledger card failed to open");
			return null;
		}

		s_Screen.CloseOnDeath();
		s_Screen.CloseWhenUncontrolled();
		if (desk)
			s_Screen.CloseBeyond(CLOSE_DISTANCE, desk.GetID());
		else
			LF_Debug.Warn("Garage", "ledger card open without the desk in this client's world; no distance close");

		LF_Debug.Info("Garage", "ledger card open");
		return s_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static LF_UIScreen Current()
	{
		return s_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static void Hide()
	{
		if (!s_Screen)
			return;

		s_Screen.Close();
		s_Screen = null;
	}
}

//------------------------------------------------------------------------------------------------
//! server -> owner: LF_ShowGarageLedger (RpcDo_LF_ShowGarageLedger, RplRcver.Owner). The records
//! are server-only, so the server sends the reader their own rows.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void LF_ShowGarageLedger(array<string> nameKeys, array<string> plates, array<int> places, int fee, RplId desk)
	{
		if (GetGame().GetPlayerController() == this)
			RpcDo_LF_ShowGarageLedger(nameKeys, plates, places, fee, desk);
		else
			Rpc(RpcDo_LF_ShowGarageLedger, nameKeys, plates, places, fee, desk);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_ShowGarageLedger(array<string> nameKeys, array<string> plates, array<int> places, int fee, RplId desk)
	{
		if (!GetGame().GetWorkspace())
		{
			LF_Debug.Error("Garage", "ledger card not opened: no workspace on this machine");
			return;
		}

		LF_GarageLedger.Open(nameKeys, plates, places, fee, LF_NetworkUtils.FindEntityByRplId(desk));
	}
}

//------------------------------------------------------------------------------------------------
//! "Read the ledger" at a garage or the impound desk.
class LF_GarageLedgerAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_GarageLedgerAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		LF_Garage.ShowLedger(pUserEntity, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Garage_ReadLedger";
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The impound desk: the pad its released vehicles are placed on. The fee is LF_GarageConfig.
[ComponentEditorProps(category: "EveronLife/Feature/Vehicles", description: "Impound desk. Releases an impounded vehicle onto its pad for the configured fee.")]
class LF_ImpoundDeskComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_ImpoundDeskComponent : ScriptComponent
{
	[Attribute("roadmap-impound", UIWidgets.EditBox, desc: "Pad id of the LF_VehicleSpawnPointComponent inside the impound yard.")]
	protected string m_sPadId;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (m_sPadId.IsEmpty())
			LF_Debug.Error("Vehicle", "impound desk has no pad id: collect is refused there");
	}

	//------------------------------------------------------------------------------------------------
	string GetPadId()
	{
		return m_sPadId;
	}
}

//------------------------------------------------------------------------------------------------
//! "Pay the fee and collect" at the impound desk. Releases the owner's most recently impounded
//! vehicle onto the yard pad. The server checks ownership, the impound state, and the cash.
class LF_ImpoundCollectAction : ScriptedUserAction
{
	//! The Vehicles system is off (#1076): no prompt.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Vehicles");
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_ImpoundCollectAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		LF_ImpoundDeskComponent desk = LF_Component<LF_ImpoundDeskComponent>.Find(pOwnerEntity);
		if (!desk)
		{
			LF_Debug.Error("Vehicle", "impound collect action has no LF_ImpoundDeskComponent");
			return;
		}

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn("Vehicle", "impound collect refused: the player is not at the desk");
			return;
		}

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		if (uid.IsEmpty())
		{
			LF_Debug.Error("Vehicle", "impound collect refused: player UID is unavailable");
			return;
		}

		string reasonKey = "#LF-Impound_NothingHere";
		string vehicleId = LF_VehicleOwnership.LatestImpounded(uid);
		int fee = LF_GarageConfig.ImpoundFee();
		if (!vehicleId.IsEmpty())
			fee = LF_VehicleTow.FeeOf(vehicleId);
		bool collected = false;
		if (!vehicleId.IsEmpty())
			collected = LF_VehicleTow.Collect(vehicleId, uid, pUserEntity, desk.GetPadId(), reasonKey);
		else
			LF_Debug.Info("Vehicle", string.Format("impound collect refused: nothing impounded for %1", uid));

		if (!collected)
		{
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-Impound_Title", reasonKey, 4.0, LF_ENotificationType.WARNING, fee.ToString());
			return;
		}

		LF_PlayerInteraction.PlayGesture(pUserEntity, LF_PlayerInteraction.GESTURE_POINT);
		LF_PlayerInteraction.PlayHandoverSound(pUserEntity, LF_PlayerInteraction.SOUND_HANDOVER);
		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-Impound_Title", reasonKey, 5.0, LF_ENotificationType.SUCCESS, LF_VehicleOwnership.GetPlate(vehicleId));
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Impound_Collect";
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_GarageConfig's statics (LF_StaticReset finds it by reflection).
class LF_GarageConfig_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_GarageConfig";
	}

	override void Apply()
	{
		LF_GarageConfig.ResetStatics();
	}
}
