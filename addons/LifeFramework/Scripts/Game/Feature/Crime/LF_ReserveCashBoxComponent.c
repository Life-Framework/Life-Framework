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
	//! The UTC day key of the reserve run the box was taken in (first moved into a hand, pack or trunk while a
	//! run was live), 0 when it never was. A restart that cuts that run takes the box back (LF_ReserveSavePayload).
	protected int m_iRunDay;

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
	//! The day key of the run the box was taken in, 0 for none.
	int GetRunDay()
	{
		return m_iRunDay;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the box's run as a save or a snapshot recorded it. A record with no run (0) leaves a run the
	//! box has. A box of the run a restart cut is deleted on the next frame (LF_ReserveCashBox.VanishIfCut).
	void RestoreRunDay(int day)
	{
		if (day <= 0)
			return;

		m_iRunDay = day;
		if (Replication.IsServer() && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(VanishIfCut, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the box moved into a slot (a carrier's hands, a trunk). Taken from where it first lay (the
	//! vault) while a run is live, it is tied to that run; a box already tied keeps its run, and one with no
	//! home (restored into a snapshot after a restart) is never tied.
	void StampRun()
	{
		if (m_iRunDay != 0 || !Replication.IsServer() || !m_bHasHome)
			return;

		IEntity owner = GetOwner();
		if (!owner || vector.Distance(owner.GetOrigin(), m_vHome) >= LF_ReserveCashBox.SAFE_DISTANCE_M)
			return;

		int day = LF_ReserveCashBox.LiveRunDay();
		if (day == 0)
			return;

		m_iRunDay = day;
		// The vault's box was held out of the world save (LF_ReserveCashBoxSlotComponent); taken in a run it is
		// the crew's money now, so the save keeps it on the ground or in a map vehicle and a cut run takes it back.
		bool held = LF_WorldSaveHold.IsHeld(owner);
		if (held)
			LF_WorldSaveHold.Release(owner);

		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("cash box taken in the reserve run of day %1 (back in the world save: %2)", day, held));
	}

	//------------------------------------------------------------------------------------------------
	protected void VanishIfCut()
	{
		LF_ReserveCashBox.VanishIfCut(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSlotChanged(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		if (newSlot)
			StampRun();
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

		LF_ReserveCashBox.Register(owner);
		InventoryItemComponent inventoryItem = LF_Component<InventoryItemComponent>.Find(owner);
		if (inventoryItem)
			inventoryItem.m_OnParentSlotChangedInvoker.Insert(OnSlotChanged);

		// The spawn transform is set after the components init; read the spot on the next frame.
		GetGame().GetCallqueue().CallLater(RememberHome, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(RememberHome);
			GetGame().GetCallqueue().Remove(VanishIfCut);
		}

		LF_ReserveCashBox.Unregister(owner);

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

		// A box that has a run when the server first sees it was carried off before a restart (the world save
		// brought it back where the crew left it): that spot is not the vault, so it opens there.
		if (m_iRunDay != 0)
			return;

		SetHome(owner.GetOrigin());
	}
}

//------------------------------------------------------------------------------------------------
//! Saves a cash box's run with the box when the engine world save keeps it (on the ground, in a map
//! vehicle's storage), so a restart that cuts that run can take it back. Bound in
//! Configs/Systems/Persistence/LifeFramework.conf. Version first, then the run day only when it has one.
class LF_ReserveCashBoxComponentSerializer : ScriptedComponentSerializer
{
	//------------------------------------------------------------------------------------------------
	override static typename GetTargetType()
	{
		return LF_ReserveCashBoxComponent;
	}

	//------------------------------------------------------------------------------------------------
	override protected ESerializeResult Serialize(notnull IEntity owner, notnull GenericComponent component, notnull SaveContext context)
	{
		LF_ReserveCashBoxComponent box = LF_ReserveCashBoxComponent.Cast(component);
		if (!box)
			return ESerializeResult.ERROR;

		context.WriteValue("version", 1);
		int day = box.GetRunDay();
		if (day == 0)
			return ESerializeResult.OK;

		context.Write(day);
		return ESerializeResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool Deserialize(notnull IEntity owner, notnull GenericComponent component, notnull LoadContext context)
	{
		LF_ReserveCashBoxComponent box = LF_ReserveCashBoxComponent.Cast(component);
		if (!box)
			return false;

		int version;
		context.ReadValue("version", version);
		if (version < 1)
			return true;

		int day;
		if (!context.Read(day) || day == 0)
			return true;

		box.RestoreRunDay(day);
		return true;
	}
}
