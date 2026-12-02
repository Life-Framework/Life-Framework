//------------------------------------------------------------------------------------------------
//! One gang's rota papers in the "reserve" save section (RV-12, #5708): the gang and the unix second
//! the papers run out. Field order is the save order; append only.
class LF_ReserveRotaRow : Managed
{
	string m_sGangId;
	int m_iExpiresAt;
}

//------------------------------------------------------------------------------------------------
//! The reserve run state in the "reserve" save section: the UTC day of the last run started, and the
//! run in progress at the save ("" gang: none). Field order is the save order; append only.
class LF_ReserveRunRow : Managed
{
	int m_iLastRunDay;
	string m_sRunGang;
	int m_iRunPhase;
}

//------------------------------------------------------------------------------------------------
//! The cash boxes of one stored inventory (a snapshot, or an owned car's hidden compartment) and the run
//! each was taken in (version 2). The item count lets a load apply it only to the same list. Field order
//! is the save order; append only.
class LF_ReserveBoxRunRow : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	int m_iItemCount;
	ref array<int> m_aIndexes = {};
	ref array<int> m_aRunDays = {};
}

//------------------------------------------------------------------------------------------------
//! Save section "reserve" (RV-12, #5708, D14): the gangs' rota papers, the day's run lock (one run a
//! real UTC day), the run in progress, and (version 2) the run each stored cash box was taken in.
//!
//! A run never survives a restart. One saved in progress is resolved on load as FAILED:
//! - the cash boxes of that run go back to the vault: each box taken in it is stripped from the stored
//!   inventories (a player's carried snapshot, an owned car's cargo, its hidden compartment, a locker or
//!   stash), and a box the engine world save brought back (on the ground, in a map vehicle) is deleted
//!   (LF_ReserveCashBox.VanishIfCut). A box from an earlier run stays. A version 1 save did not record
//!   the runs, so every stored box is stripped;
//! - the big-job lock is released: the "bigjob" section brings a job running at the save back as its
//!   full cooldown and nothing running;
//! - the day stays used;
//! - it is logged `[LFDebug:Reserve]` and announced to everyone online a little after the boot.
//! Loading twice ends the same. A save from before the section (OnAbsent) keeps the boot state: no
//! papers, the day free.
class LF_ReserveSavePayload : LF_SavePayload
{
	static const string NAME = "reserve";
	//! The core cash box prefab; a pack child is found by its LF_ReserveCashBoxComponent.
	static const ResourceName CASH_BOX_PREFAB = "{C4172EBF2648F707}Prefabs/Items/Haul/LF_ReserveCashBox.et";
	//! Seconds after the load before the failed run is announced, so the first players are in.
	static const int ANNOUNCE_DELAY_S = 90; // lf-fixed: boot-to-join slack, not a gameplay tunable

	//! The gang whose run the last load ended as FAILED ("" for none). RV-13's Courier reads it.
	protected static string s_sRestartFailedGang;
	//! The day key of the run the last load ended as FAILED (0 for none): its boxes are taken back.
	protected static int s_iCutRunDay;
	protected static bool s_bAnnouncePending;

	//------------------------------------------------------------------------------------------------
	override string Name()
	{
		return NAME;
	}

	//------------------------------------------------------------------------------------------------
	override int Version()
	{
		return 2;
	}

	//------------------------------------------------------------------------------------------------
	//! After the order-0 sections: stripping a box changes a snapshot's item count, and sections such as
	//! "toolcondition" match their rows to the snapshot by that count.
	override int Order()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_ReserveRotaRow> rotas = ExportRotas();
		LF_ReserveRunRow run = ExportRun(LF_BigJobLock.Now());
		context.WriteValue("reserveRotas", rotas);
		context.WriteValue("reserveRun", run);
		array<ref LF_ReserveBoxRunRow> boxes = ExportBoxRuns();
		context.WriteValue("reserveBoxes", boxes);
		LF_Debug.Log("Persistence", string.Format("saved %1 reserve rota(s), last run day %2, run gang '%3', box runs of %4 inventory(ies)", rotas.Count(), run.m_iLastRunDay, run.m_sRunGang, boxes.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_ReserveRotaRow> rotas = new array<ref LF_ReserveRotaRow>();
		LF_ReserveRunRow run = new LF_ReserveRunRow();
		if (!context.ReadValue("reserveRotas", rotas) || !context.ReadValue("reserveRun", run))
		{
			LF_Debug.Error(LF_ReserveJob.FEATURE, "reserve section failed to read; rota papers and the run day stay as the boot left them");
			return false;
		}

		// Version 1 recorded no box runs: a cut run then strips every stored box, as it did.
		bool boxRunsKnown = savedVersion >= 2;
		if (boxRunsKnown)
		{
			array<ref LF_ReserveBoxRunRow> boxes = new array<ref LF_ReserveBoxRunRow>();
			if (context.ReadValue("reserveBoxes", boxes))
			{
				ApplyBoxRuns(boxes);
			}
			else
			{
				LF_Debug.Error(LF_ReserveJob.FEATURE, "reserve box runs failed to read; a cut run strips every stored cash box");
				boxRunsKnown = false;
			}
		}

		ApplyRows(rotas, run, LF_BigJobLock.Now(), boxRunsKnown);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Every stored inventory a cash box can sit in: the stored snapshots and the owned cars' hidden
	//! compartments (live records).
	protected static void StoredInventories(notnull array<LF_StorageSnapshotRecord> found)
	{
		foreach (LF_StorageSnapshotRecord exported : LF_StorageSnapshot.ExportAll())
		{
			if (!exported)
				continue;

			LF_StorageSnapshotRecord record = LF_StorageSnapshot.Get(exported.m_sOwnerKey, exported.m_sSlot);
			if (record && record.m_aItems)
				found.Insert(record);
		}

		array<LF_StorageSnapshotRecord> compartments = {};
		LF_VehicleCache.GetAllGoods(compartments);
		foreach (LF_StorageSnapshotRecord goods : compartments)
		{
			if (goods && goods.m_aItems)
				found.Insert(goods);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! One row per stored inventory that holds a cash box tied to a run.
	static array<ref LF_ReserveBoxRunRow> ExportBoxRuns()
	{
		array<ref LF_ReserveBoxRunRow> rows = new array<ref LF_ReserveBoxRunRow>();
		array<LF_StorageSnapshotRecord> inventories = {};
		StoredInventories(inventories);
		foreach (LF_StorageSnapshotRecord record : inventories)
		{
			LF_ReserveBoxRunRow row = new LF_ReserveBoxRunRow();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			row.m_iItemCount = record.m_aItems.Count();
			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				LF_StorageItemRecord item = record.m_aItems[index];
				if (!item || item.m_iReserveRun == 0)
					continue;

				row.m_aIndexes.Insert(index);
				row.m_aRunDays.Insert(item.m_iReserveRun);
			}

			if (!row.m_aIndexes.IsEmpty())
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload and the "vehiclecache" section loaded the inventories. Replacement:
	//! every item of a matched inventory takes the row's run (0 when not listed), so a second load ends
	//! the same. A row whose inventory is gone or whose item count differs is skipped with a warning.
	//! \return Inventories that took their box runs.
	static int ApplyBoxRuns(array<ref LF_ReserveBoxRunRow> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_ReserveBoxRunRow row : rows)
		{
			if (!row || !row.m_aIndexes || !row.m_aRunDays)
				continue;

			LF_StorageSnapshotRecord record;
			if (row.m_sSlot == LF_VehicleCache.SLOT_COMPARTMENT)
				record = LF_VehicleCache.GetGoods(row.m_sOwnerKey);
			else
				record = LF_StorageSnapshot.Get(row.m_sOwnerKey, row.m_sSlot);

			if (!record || !record.m_aItems)
			{
				LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("cash box runs for %1/%2 skipped: no matching inventory", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			if (record.m_aItems.Count() != row.m_iItemCount)
			{
				// An earlier load step changed the list (a job refund took an item): fail closed. Every box
				// in it takes the latest run the row lists, so a box of a cut run cannot slip through.
				int latest;
				foreach (int listed : row.m_aRunDays)
				{
					latest = LF_Utils.MaxInt(latest, listed);
				}

				foreach (LF_StorageItemRecord shifted : record.m_aItems)
				{
					if (shifted && IsCashBoxPrefab(shifted.m_sPrefab))
						shifted.m_iReserveRun = latest;
				}

				LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("cash box runs for %1/%2: the item list changed since the save; every box there takes run %3", row.m_sOwnerKey, row.m_sSlot, latest));
				matched++;
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				LF_StorageItemRecord item = record.m_aItems[index];
				if (!item)
					continue;

				int at = row.m_aIndexes.Find(index);
				if (at >= 0 && at < row.m_aRunDays.Count())
					item.m_iReserveRun = row.m_aRunDays[at];
				else
					item.m_iReserveRun = 0;
			}

			matched++;
		}

		return matched;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before RV-12: no papers and no run day were saved, which is the boot state.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_ReserveJob.FEATURE, "save has no reserve section; no rota papers, the run day is free");
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_ReserveRotaRow> ExportRotas()
	{
		array<ref LF_ReserveRotaRow> rows = new array<ref LF_ReserveRotaRow>();
		array<string> gangIds = {};
		array<int> expiries = {};
		LF_ReserveRota.GetAll(gangIds, expiries);
		foreach (int i, string gangId : gangIds)
		{
			if (gangId.IsEmpty() || i >= expiries.Count())
				continue;

			LF_ReserveRotaRow row = new LF_ReserveRotaRow();
			row.m_sGangId = gangId;
			row.m_iExpiresAt = expiries[i];
			rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	static LF_ReserveRunRow ExportRun(int now)
	{
		LF_ReserveRunRow run = new LF_ReserveRunRow();
		run.m_iLastRunDay = LF_ReserveJob.LastRunDay();
		LF_EReservePhase phase = LF_ReserveJob.Phase(now);
		if (phase != LF_EReservePhase.NONE)
		{
			run.m_sRunGang = LF_ReserveJob.RunningGang(now);
			run.m_iRunPhase = phase;
		}

		return run;
	}

	//------------------------------------------------------------------------------------------------
	//! Replacement: the saved papers replace the live ones, the saved day is applied, and a run saved in
	//! progress is resolved as FAILED (ResolveCutRun). Idempotent.
	//! \param[in] boxRunsKnown False for a version 1 save, which recorded no box runs.
	static void ApplyRows(array<ref LF_ReserveRotaRow> rotas, LF_ReserveRunRow run, int now, bool boxRunsKnown = true)
	{
		array<string> liveGangs = {};
		array<int> liveExpiries = {};
		LF_ReserveRota.GetAll(liveGangs, liveExpiries);
		foreach (string live : liveGangs)
		{
			LF_ReserveRota.Apply(live, 0);
		}

		int applied;
		if (rotas)
		{
			foreach (LF_ReserveRotaRow row : rotas)
			{
				if (!row || row.m_sGangId.IsEmpty() || row.m_iExpiresAt <= 0)
					continue;

				LF_ReserveRota.Apply(row.m_sGangId, row.m_iExpiresAt);
				applied++;
			}
		}

		int lastDay;
		string cutGang;
		int cutPhase;
		if (run)
		{
			lastDay = run.m_iLastRunDay;
			cutGang = run.m_sRunGang;
			cutPhase = run.m_iRunPhase;
		}

		// A re-apply onto a live session never rolls back a day used since the save.
		lastDay = LF_Utils.MaxInt(lastDay, LF_ReserveJob.LastRunDay());
		LF_ReserveJob.ApplyLastRunDay(lastDay);
		LF_Debug.Info("Persistence", string.Format("applied %1 reserve rota(s), last run day %2", applied, lastDay));
		if (!cutGang.IsEmpty())
			ResolveCutRun(cutGang, cutPhase, run.m_iLastRunDay, now, boxRunsKnown);
	}

	//------------------------------------------------------------------------------------------------
	//! A run that was in progress at the save ends FAILED: its boxes go back to the vault, the lock is
	//! free, and it is logged and announced. A run live in this session (a re-apply onto a running
	//! server) is left alone: that run is not the one the save cut off.
	//! \param[in] runDay The day key of the cut run: only boxes taken in it go back.
	//! \param[in] boxRunsKnown False for a version 1 save: every stored box goes back.
	//! \return The cash boxes taken out of stored inventories and the world.
	static int ResolveCutRun(string gangId, int phase, int runDay, int now, bool boxRunsKnown = true)
	{
		if (LF_ReserveJob.Phase(now) != LF_EReservePhase.NONE)
		{
			LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("saved reserve run of gang %1 not resolved: a run is live in this session", gangId));
			return 0;
		}

		// The strip only takes the cut run's boxes, so a second load of the same save strips again (its
		// records list those boxes again); only the log and the announcement are once.
		bool again = s_sRestartFailedGang == gangId && s_iCutRunDay == runDay;
		s_sRestartFailedGang = gangId;
		s_iCutRunDay = runDay;
		int stripped = StripCashBoxes(runDay, boxRunsKnown);
		// Boxes the engine world save keeps (on the ground, in a map vehicle). One it loads after this
		// deletes itself when it takes its run (LF_ReserveCashBoxComponent.RestoreRunDay).
		stripped += LF_ReserveCashBox.VanishRun(runDay);
		if (again)
			return stripped;

		string phaseName = typename.EnumToString(LF_EReservePhase, phase);
		LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("reserve run of gang %1 (day %2) was cut off by a restart in phase %3; it ended FAILED, %4 cash box(es) went back to the vault, the big-job lock is free", gangId, runDay, phaseName, stripped));
		ScheduleAnnounce();
		return stripped;
	}

	//------------------------------------------------------------------------------------------------
	//! A run that ended in this session without escaping (failed, abandoned, timed out; #5900) gives its boxes
	//! back like a run a restart cut off: the stored inventories lose them, the live ones are deleted, and a box
	//! a snapshot brings back later deletes itself (IsCutRun). No announcement: the run's own end was logged.
	//! \return The cash boxes taken back.
	static int TakeBackRun(int runDay)
	{
		if (runDay == 0)
			return 0;

		s_iCutRunDay = runDay;
		int taken = StripCashBoxes(runDay);
		taken += LF_ReserveCashBox.VanishRun(runDay);
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("reserve run of day %1 ended without escaping: %2 cash box(es) went back to the vault", runDay, taken));
		return taken;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes the reserve cash boxes of the run of \p runDay from every stored inventory (snapshots and
	//! hidden compartments). A box of another run, or one no run took, stays.
	//! \param[in] boxRunsKnown False: the save recorded no runs, so every box goes.
	//! \return How many boxes were removed.
	static int StripCashBoxes(int runDay, bool boxRunsKnown = true)
	{
		array<string> boxPrefabs = {};
		array<string> plainPrefabs = {};
		int removed;
		array<LF_StorageSnapshotRecord> inventories = {};
		StoredInventories(inventories);
		foreach (LF_StorageSnapshotRecord record : inventories)
		{
			int count = record.m_aItems.Count();
			array<bool> drop = {};
			drop.Resize(count);
			bool any;
			for (int index = 0; index < count; index++)
			{
				LF_StorageItemRecord item = record.m_aItems[index];
				if (!item || plainPrefabs.Find(item.m_sPrefab) >= 0)
					continue;

				if (boxPrefabs.Find(item.m_sPrefab) < 0)
				{
					if (!IsCashBoxPrefab(item.m_sPrefab))
					{
						plainPrefabs.Insert(item.m_sPrefab);
						continue;
					}

					boxPrefabs.Insert(item.m_sPrefab);
				}

				if (boxRunsKnown && (runDay == 0 || item.m_iReserveRun != runDay))
					continue;

				drop[index] = true;
				any = true;
			}

			if (!any)
				continue;

			int taken = LF_StorageSnapshot.StripAt(record, drop);
			removed += taken;
			if (taken > 0)
				LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("%1 cash box(es) taken from the saved %2 of %3", taken, record.m_sSlot, record.m_sOwnerKey));
		}

		return removed;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a box taken in the run of \p runDay belongs to the run the last load ended as FAILED.
	static bool IsCutRun(int runDay)
	{
		return runDay != 0 && runDay == s_iCutRunDay;
	}

	//------------------------------------------------------------------------------------------------
	//! The core cash box, or a prefab that carries LF_ReserveCashBoxComponent (a pack model child).
	static bool IsCashBoxPrefab(string prefab)
	{
		if (prefab.IsEmpty())
			return false;

		if (LF_Utils.SamePrefab(prefab, CASH_BOX_PREFAB))
			return true;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return false;

		IEntitySource source = resource.GetResource().ToEntitySource();
		if (!source)
			return false;

		for (int i = 0, count = source.GetComponentCount(); i < count; i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component)
				continue;

			typename type = component.GetClassName().ToType();
			if (type && type.IsInherited(LF_ReserveCashBoxComponent))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScheduleAnnounce()
	{
		if (s_bAnnouncePending)
			return;

		if (!GetGame() || !GetGame().GetCallqueue())
		{
			Announce();
			return;
		}

		s_bAnnouncePending = true;
		GetGame().GetCallqueue().CallLater(Announce, ANNOUNCE_DELAY_S * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Announce()
	{
		s_bAnnouncePending = false;
		if (s_sRestartFailedGang.IsEmpty())
			return;

		LF_NotificationManagerComponent.NotifyAll("#LF-Reserve_RestartTitle", "#LF-Reserve_RestartFailed", 10.0, LF_ENotificationType.WARNING);
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("announced the reserve run of gang %1 failed by the restart", s_sRestartFailedGang));
	}

	//------------------------------------------------------------------------------------------------
	//! The gang whose run the last load ended as FAILED, "" for none.
	static string RestartFailedGang()
	{
		return s_sRestartFailedGang;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_sRestartFailedGang = string.Empty;
		s_iCutRunDay = 0;
		s_bAnnouncePending = false;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Announce);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveSavePayload's statics (LF_StaticReset finds it by reflection).
class LF_ReserveSavePayload_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveSavePayload";
	}

	override void Apply()
	{
		LF_ReserveSavePayload.ResetStatics();
	}
}
