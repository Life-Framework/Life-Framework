//------------------------------------------------------------------------------------------------
//! Inventory name of a house or vehicle key, read per item (#2470).
//!
//! WHY. Every key of a prefab shares one UIInfo, so writing the bound name into it (the old
//! UpdateDisplayName) gave every key the last name written, and only on the server. The inventory
//! calls GetInventoryItemName(item) on the client with the item in hand: this reads that item's own
//! replicated identifier (LF_KeyComponent.m_sHouseIdentifier / LF_VehicleKeyComponent.m_sVehicleIdentifier,
//! both RplProp, so a late joiner receives them with the item). Nothing is written back to the UIInfo.
//! An unbound key falls back to the prefab name. A house key shows the house's display name when the property catalogue
//! has one (#5335), else its identifier.
//------------------------------------------------------------------------------------------------
[BaseContainerProps()]
class LF_KeyItemUIInfo : SCR_InventoryUIInfo
{
	//------------------------------------------------------------------------------------------------
	//! What the key shows inside its brackets: the house's display name from the property catalogue (a pack names its
	//! houses, #5335), else the identifier. The catalogue is the shipped config plus the mission's pack overlays, which a
	//! client reads from its own addons, so the name resolves on every client.
	static string HouseLabel(string houseId)
	{
		string displayName = LF_PropertyConfig.HouseDisplayName(houseId);
		if (displayName.IsEmpty())
			return houseId;

		return displayName;
	}

	//------------------------------------------------------------------------------------------------
	override string GetInventoryItemName(InventoryItemComponent item)
	{
		if (!item || !item.GetOwner())
			return super.GetInventoryItemName(item);

		IEntity owner = item.GetOwner();
		LF_KeyComponent houseKey = LF_Component<LF_KeyComponent>.Find(owner);
		if (houseKey && !houseKey.GetHouseIdentifier().IsEmpty())
			return WidgetManager.Translate("#LF-ItemName_HouseKeyOf", HouseLabel(houseKey.GetHouseIdentifier()));

		LF_VehicleKeyComponent vehicleKey = LF_Component<LF_VehicleKeyComponent>.Find(owner);
		if (vehicleKey && !vehicleKey.GetVehicleIdentifier().IsEmpty())
			return WidgetManager.Translate("#LF-ItemName_VehicleKeyOf", vehicleKey.GetVehicleIdentifier());

		return super.GetInventoryItemName(item);
	}
}
