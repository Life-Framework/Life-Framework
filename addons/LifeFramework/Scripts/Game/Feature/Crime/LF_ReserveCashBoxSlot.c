// LF_ReserveCashBoxSlot.c - a cash box spot on the reserve depot's rack (RV-16, #5712). A placed marker: its slot
// number says which of the vault's boxes lies here. At the boot the server spawns the box prefab on the marker while
// the slot is within the pack's box count (LF_ReserveJobConfig.m_iBoxCount, D14). The place decides where the spots
// are, never a script.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Crime", description: "Reserve depot cash box spot.")]
class LF_ReserveCashBoxSlotComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! A box is session state: the world is built with the boxes and every boot lays them again, so a copy the
//! engine's world save kept (LF_ReserveCashBoxComponentSerializer writes a box on the ground) would stand beside the
//! new one and each restart would add the vault's whole count again. The box is held out of the world save
//! (LF_WorldSaveHold.Hold). A box a crew carried off lives on in the inventory snapshots (the `reserve` section), not
//! here. Logs `[LFDebug:Reserve]`.
class LF_ReserveCashBoxSlotComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.EditBox, desc: "Which box of the vault lies here: 1..the box count (LF_ReserveJobConfig.m_iBoxCount). A slot above the count stays empty.", params: "1 20")]
	protected int m_iSlot;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, desc: "The cash box that lies here.", params: "et")]
	protected ResourceName m_BoxPrefab;

	protected EntityID m_BoxId = EntityID.INVALID;

	//------------------------------------------------------------------------------------------------
	//! Pure: whether the box of \p slot is laid for a vault of \p boxCount boxes.
	static bool Wanted(int slot, int boxCount)
	{
		return slot >= 1 && slot <= boxCount;
	}

	//------------------------------------------------------------------------------------------------
	int GetSlot()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: a marker placed by a test takes its slot here (a placed one has it from its prefab).
	void SetSlotForTests(int slot)
	{
		m_iSlot = slot;
	}

	//------------------------------------------------------------------------------------------------
	//! The box lying here, or null (never laid, taken and deleted, opened).
	IEntity GetBox()
	{
		if (m_BoxId == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(m_BoxId);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		// The marker's own transform is set after the components init; lay the box on the next frame.
		GetGame().GetCallqueue().CallLater(Fill, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Fill);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: lays this slot's box once. A box already laid (the id still resolves) is never laid again, so
	//! applying it to a live world adds none. \return The box on the slot, or null (slot beyond the count, no
	//! prefab, spawn failed).
	IEntity Fill()
	{
		if (!Replication.IsServer())
			return null;

		IEntity owner = GetOwner();
		if (!owner)
			return null;

		IEntity box = GetBox();
		if (box && !box.IsDeleted())
			return box;

		// Laid once per boot: a box carried off or opened leaves its slot empty until the next boot.
		if (m_BoxId != EntityID.INVALID)
			return null;

		int count = LF_ReserveJobSettings.Get().m_iBoxCount;
		if (!Wanted(m_iSlot, count))
		{
			LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("cash box slot %1 stays empty (the vault holds %2)", m_iSlot, count));
			return null;
		}

		if (m_BoxPrefab.IsEmpty())
		{
			LF_Debug.Error(LF_ReserveJob.FEATURE, string.Format("cash box slot %1 has no box prefab", m_iSlot));
			return null;
		}

		box = LF_Utils.SpawnEntityPrefab(m_BoxPrefab, owner.GetOrigin(), owner.GetAngles());
		if (!box)
		{
			LF_Debug.Error(LF_ReserveJob.FEATURE, string.Format("cash box slot %1 could not spawn %2", m_iSlot, m_BoxPrefab));
			return null;
		}

		// Session state: the vault is stocked again at each boot, so a saved copy would stand beside this one.
		LF_WorldSaveHold.Hold(box);
		m_BoxId = box.GetID();
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("cash box %1 laid on slot %2 of %3", m_BoxId, m_iSlot, count));
		return box;
	}
}
