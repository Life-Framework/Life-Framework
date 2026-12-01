//------------------------------------------------------------------------------------------------
//! The booking number on a prisoner's coverall (#5662). Sits on the coverall prefab; the server sets
//! it once when the outfit is dressed (LF_PrisonNumber.Stamp). The number is a plain int RplProp, so
//! every client that streams the coverall, a late joiner included, reads the same value.
[ComponentEditorProps(category: "LifeFramework/Feature/Police", description: "Booking number of the prisoner wearing this coverall.")]
class LF_PrisonNumberComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_PrisonNumberComponent : ScriptComponent
{
	[RplProp()]
	protected int m_iNumber;

	//------------------------------------------------------------------------------------------------
	//! Server: sets the number. Replicates only when it changes. \return False off the server.
	bool SetNumber(int number)
	{
		if (!Replication.IsServer())
			return false;

		if (m_iNumber == number)
			return true;

		m_iNumber = number;
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! 0 until the server has stamped the coverall.
	int GetNumber()
	{
		return m_iNumber;
	}
}

//------------------------------------------------------------------------------------------------
//! Inventory hover: the coverall's own booking number, read by whoever sees it.
[BaseContainerProps()]
class LF_PrisonNumberUIInfo : SCR_InventoryUIInfo
{
	//------------------------------------------------------------------------------------------------
	override string GetInventoryItemDescription(InventoryItemComponent item)
	{
		if (!item || !item.GetOwner())
			return super.GetInventoryItemDescription(item);

		LF_PrisonNumberComponent tag = LF_PrisonNumberComponent.Cast(item.GetOwner().FindComponent(LF_PrisonNumberComponent));
		if (!tag || tag.GetNumber() <= 0)
			return super.GetInventoryItemDescription(item);

		return WidgetManager.Translate("#LF-Prison_Coverall_Number", tag.GetNumber().ToString());
	}
}
