// LF_ReserveCashBoxSlot.c - a cash box spot on the reserve depot's rack (RV-16, #5712). A placed marker: its slot
// number says which of the vault's boxes lies here. At the boot the server spawns the box prefab on the marker while
// the slot is within the pack's box count (LF_ReserveJobConfig.m_iBoxCount, D14), and at the start of each run day
// (one run a real UTC day) it lays a box again on a slot whose box is gone or was taken in a run. The place decides
// where the spots are, never a script.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Crime", description: "Reserve depot cash box spot.")]
class LF_ReserveCashBoxSlotComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! A box on the rack is session state: the world is built with the boxes and every boot lays them again, so a copy
//! the engine's world save kept (LF_ReserveCashBoxComponentSerializer writes a box on the ground) would stand beside
//! the new one and each restart would add the vault's whole count again. The box is held out of the world save
//! (LF_WorldSaveHold.Hold) while it is the vault's. Taken in a run it becomes the crew's money and goes back into the
//! save (LF_ReserveCashBoxComponent.StampRun releases it), so a box carried off in an earlier run survives a restart
//! on the ground or in a map vehicle, and a cut run's box goes back (the `reserve` section). Logs `[LFDebug:Reserve]`.
class LF_ReserveCashBoxSlotComponent : ScriptComponent
{
	//! A box this close to its marker, on the ground, still lies on the rack.
	static const float ON_RACK_M = 1.0; // lf-fixed: rack geometry slack, not a gameplay tunable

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
	//! The box this slot laid last, or null (never laid, opened, deleted). It may no longer be on the rack.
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

		LF_ReserveCashBoxStock.Register(owner);
		// The marker's own transform is set after the components init; lay the box on the next frame.
		GetGame().GetCallqueue().CallLater(Fill, 0, false);
		GetGame().GetCallqueue().CallLater(TickStock, LF_ReserveCashBoxStock.TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(Fill);
			GetGame().GetCallqueue().Remove(TickStock);
		}

		LF_ReserveCashBoxStock.Unregister(owner);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void TickStock()
	{
		LF_ReserveCashBoxStock.Tick();
	}

	//------------------------------------------------------------------------------------------------
	//! Server, at the boot: lays this slot's box once. A box already laid (the id still resolves) is never laid
	//! again, so applying it to a live world adds none; a box carried off or opened is laid again by Restock at
	//! the next run day. \return The box on the slot, or null (slot beyond the count, no prefab, spawn failed,
	//! already laid and gone).
	IEntity Fill()
	{
		if (!Replication.IsServer() || !GetOwner())
			return null;

		IEntity box = GetBox();
		if (box && !box.IsDeleted())
			return box;

		if (m_BoxId != EntityID.INVALID)
			return null;

		box = Lay("laid");
		if (box)
			LF_ReserveCashBoxStock.Stocked(LF_ReserveJob.Today());

		return box;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, at the start of a run day (LF_ReserveCashBoxStock): lays a box again when the one this slot laid
	//! is gone (opened, deleted) or was taken in a run. A box that is still the vault's (no run took it, not
	//! opened; on the rack or knocked beside it) stays and no second one is laid.
	//! \return The new box, or null when none was laid.
	IEntity Restock()
	{
		if (!Replication.IsServer() || !GetOwner())
			return null;

		IEntity box = GetBox();
		if (box && !box.IsDeleted())
		{
			LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
			if (OnRack(box) || (component && component.GetRunDay() == 0 && !component.IsOpened()))
				return null;
		}

		return Lay("restocked");
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p box lies on this slot: on the ground (in no hand, pack or trunk) within ON_RACK_M of the marker.
	bool OnRack(IEntity box)
	{
		IEntity owner = GetOwner();
		if (!box || !owner)
			return false;

		InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(box);
		if (item && item.GetParentSlot())
			return false;

		return vector.Distance(box.GetOrigin(), owner.GetOrigin()) <= ON_RACK_M;
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns this slot's box on the marker, held out of the world save. \p how names it in the log.
	protected IEntity Lay(string how)
	{
		IEntity owner = GetOwner();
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

		IEntity box = LF_Utils.SpawnEntityPrefab(m_BoxPrefab, owner.GetOrigin(), owner.GetAngles());
		if (!box)
		{
			LF_Debug.Error(LF_ReserveJob.FEATURE, string.Format("cash box slot %1 could not spawn %2", m_iSlot, m_BoxPrefab));
			return null;
		}

		// The vault's box: every boot lays it again, so a saved copy would stand beside this one.
		LF_WorldSaveHold.Hold(box);
		m_BoxId = box.GetID();
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("cash box %1 %2 on slot %3 of %4", m_BoxId, how, m_iSlot, count));
		return box;
	}
}

//------------------------------------------------------------------------------------------------
//! The vault's daily restock. The rack is stocked at the boot (LF_ReserveCashBoxSlotComponent.Fill); once the
//! real UTC day (LF_ReserveJob.Today, the "one run a day" key) moves on, the next tick with no reserve run live
//! lays the slots again (Restock). A run live at midnight keeps its vault as it is until it ends. Server only.
class LF_ReserveCashBoxStock
{
	//! How often a slot asks whether the run day moved on.
	static const int TICK_MS = 60000; // lf-fixed: polling cadence, not a gameplay tunable

	//! The slot markers on this server.
	protected static ref array<EntityID> s_aSlots;
	//! The UTC day key the rack was last stocked for, 0 for never.
	protected static int s_iStockDay;
	//! Whether the first tick after the boot locked the depot.
	protected static bool s_bBootLocked;

	//------------------------------------------------------------------------------------------------
	static void Register(IEntity marker)
	{
		if (!marker)
			return;

		if (!s_aSlots)
			s_aSlots = {};

		if (s_aSlots.Find(marker.GetID()) < 0)
			s_aSlots.Insert(marker.GetID());
	}

	//------------------------------------------------------------------------------------------------
	static void Unregister(IEntity marker)
	{
		if (marker && s_aSlots)
			s_aSlots.RemoveItem(marker.GetID());
	}

	//------------------------------------------------------------------------------------------------
	//! The rack was stocked for \p day (the boot's lay). A later day only moves it on.
	static void Stocked(int day)
	{
		s_iStockDay = LF_Utils.MaxInt(s_iStockDay, day);
	}

	//------------------------------------------------------------------------------------------------
	static int StockDay()
	{
		return s_iStockDay;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: the day the rack counts as stocked for (0: never).
	static void SetStockDayForTests(int day)
	{
		s_iStockDay = day;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the slots' tick. Restocks when the run day moved on and no run is live.
	static int Tick()
	{
		if (!Replication.IsServer())
			return 0;

		bool runLive = LF_ReserveJob.Phase(LF_BigJobLock.Now()) != LF_EReservePhase.NONE;
		// The first tick after the boot (the save is loaded by then): a door a run blew before the restart is
		// locked again, or the rack the boot laid would lie open to anyone.
		if (!s_bBootLocked && !runLive)
		{
			LF_ReserveVault.LockAll();
			s_bBootLocked = true;
		}

		return Restock(LF_ReserveJob.Today(), runLive);
	}

	//------------------------------------------------------------------------------------------------
	//! Restocks every slot for \p day, once: nothing on a day already stocked, nothing while \p runLive.
	//! \return How many boxes were laid.
	static int Restock(int day, bool runLive)
	{
		if (day <= 0 || day == s_iStockDay || runLive)
			return 0;

		// A fresh rack behind a door a past run blew would be anyone's money with no run: lock the depot first.
		LF_ReserveVault.LockAll();
		int laid;
		if (s_aSlots && GetGame() && GetGame().GetWorld())
		{
			for (int i = s_aSlots.Count() - 1; i >= 0; i--)
			{
				IEntity marker = GetGame().GetWorld().FindEntityByID(s_aSlots[i]);
				LF_ReserveCashBoxSlotComponent slot = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
				if (!slot)
				{
					s_aSlots.Remove(i);
					continue;
				}

				if (slot.Restock())
					laid++;
			}
		}

		s_iStockDay = day;
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("reserve vault restocked for day %1: %2 cash box(es) laid", day, laid));
		return laid;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aSlots = null;
		s_iStockDay = 0;
		s_bBootLocked = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveCashBoxStock's statics (LF_StaticReset finds it by reflection).
class LF_ReserveCashBoxStock_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveCashBoxStock";
	}

	override void Apply()
	{
		LF_ReserveCashBoxStock.ResetStatics();
	}
}
