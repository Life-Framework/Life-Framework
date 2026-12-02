//------------------------------------------------------------------------------------------------
//! The booking number on a prisoner's coverall (#5662). Sits on the coverall prefab. A coverall variant
//! (a child prefab with its own chest texture) names the number printed on its texture in
//! m_iPrintedNumber: the prefab data is the same on the server and every client, so the number read
//! from it always matches the print. A plain coverall with no printed number is stamped by the server
//! when the outfit is dressed (LF_PrisonNumber.Stamp); that number is a plain int RplProp, so every
//! client that streams the coverall, a late joiner included, reads the same value.
[ComponentEditorProps(category: "LifeFramework/Feature/Police", description: "Booking number of the prisoner wearing this coverall.")]
class LF_PrisonNumberComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_PrisonNumberComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.EditBox, "The number printed on this coverall's texture; 0 = a plain coverall that the booking stamps")]
	protected int m_iPrintedNumber;

	[RplProp()]
	protected int m_iNumber;

	//------------------------------------------------------------------------------------------------
	//! Server: sets the number of a plain coverall. Replicates only when it changes. A coverall with a
	//! printed number keeps it (the booking never overwrites the print). \return False off the server.
	bool SetNumber(int number)
	{
		if (!Replication.IsServer())
			return false;

		if (m_iPrintedNumber > 0 || m_iNumber == number)
			return true;

		m_iNumber = number;
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The number printed on the texture, 0 for a plain coverall.
	int GetPrintedNumber()
	{
		return m_iPrintedNumber;
	}

	//------------------------------------------------------------------------------------------------
	//! The printed number when the coverall has one, else the stamped one (0 until the server has stamped it).
	int GetNumber()
	{
		if (m_iPrintedNumber > 0)
			return m_iPrintedNumber;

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
