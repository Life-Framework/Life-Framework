//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Crime", description: "A reserve depot cash box: a two-handed shoulder load that opens once for marked notes")]
class LF_ReserveCashBoxComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! The reserve depot's armored cash box (RV-7, #5703, D14). The box is the money: it holds m_iCash marked notes
//! until it is opened, once, away from where it first lay (LF_ReserveCashBox.Open). Its home spot is where the
//! server first saw it, the vault floor; there is no other copy of the money, so dropping and picking the box up
//! moves it and never makes a second one.
class LF_ReserveCashBoxComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.Auto, "Marked notes the box pays when opened. 0: the pack's box cash (LF_ReserveJobConfig.m_iBoxCash, D14: $10,000)", params: "0 100000")]
	protected int m_iCash;

	protected vector m_vHome;
	protected bool m_bHasHome;
	protected bool m_bOpened;

	//------------------------------------------------------------------------------------------------
	int GetCash()
	{
		if (m_iCash > 0)
			return m_iCash;

		return LF_ReserveJobSettings.Get().m_iBoxCash;
	}

	//------------------------------------------------------------------------------------------------
	bool IsOpened()
	{
		return m_bOpened;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the box is spent. Returns false when it already was, so a second open pays nothing.
	bool MarkOpened()
	{
		if (m_bOpened)
			return false;

		m_bOpened = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a payout that paid nothing leaves the box shut again.
	void UnmarkOpened()
	{
		m_bOpened = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the box first lay (the vault), and whether it has one yet.
	bool GetHome(out vector home)
	{
		home = m_vHome;
		return m_bHasHome;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: records the home spot once; later calls keep the first.
	void SetHome(vector home)
	{
		if (m_bHasHome)
			return;

		m_vHome = home;
		m_bHasHome = true;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		// The spawn transform is set after the components init; read the spot on the next frame.
		GetGame().GetCallqueue().CallLater(RememberHome, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RememberHome);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void RememberHome()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		// A box restored inside a trunk after a restart has no home: it was carried out before, so it opens anywhere.
		InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(owner);
		if (item && item.GetParentSlot())
			return;

		SetHome(owner.GetOrigin());
	}
}
