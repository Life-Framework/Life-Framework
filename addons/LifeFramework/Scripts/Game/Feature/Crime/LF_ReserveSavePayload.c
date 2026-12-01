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
//! Save section "reserve" (RV-12, #5708, D14): the gangs' rota papers, the day's run lock (one run a
//! real UTC day) and the run in progress.
//!
//! A run never survives a restart. One saved in progress is resolved on load as FAILED:
//! - the cash boxes go back to the vault: every reserve cash box is stripped from the stored inventories
//!   (a player's carried snapshot, an owned car's cargo, a locker or stash), so the only boxes are the
//!   ones the vault holds after the boot;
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
	protected static bool s_bAnnouncePending;

	//------------------------------------------------------------------------------------------------
	override string Name()
	{
		return NAME;
	}

	//------------------------------------------------------------------------------------------------
	override int Version()
	{
		return 1;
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
		LF_Debug.Log("Persistence", string.Format("saved %1 reserve rota(s), last run day %2, run gang '%3'", rotas.Count(), run.m_iLastRunDay, run.m_sRunGang));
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

		ApplyRows(rotas, run, LF_BigJobLock.Now());
		return true;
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
	static void ApplyRows(array<ref LF_ReserveRotaRow> rotas, LF_ReserveRunRow run, int now)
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
			ResolveCutRun(cutGang, cutPhase, now);
	}

	//------------------------------------------------------------------------------------------------
	//! A run that was in progress at the save ends FAILED: its boxes go back to the vault, the lock is
	//! free, and it is logged and announced. A run live in this session (a re-apply onto a running
	//! server) is left alone: that run is not the one the save cut off.
	//! \return The cash boxes taken out of stored inventories.
	static int ResolveCutRun(string gangId, int phase, int now)
	{
		if (LF_ReserveJob.Phase(now) != LF_EReservePhase.NONE)
		{
			LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("saved reserve run of gang %1 not resolved: a run is live in this session", gangId));
			return 0;
		}

		// Already resolved by an earlier load of this save: the boxes went then; a second strip could
		// take boxes the session moved into storage since.
		if (s_sRestartFailedGang == gangId)
			return 0;

		int stripped = StripCashBoxes();
		string phaseName = typename.EnumToString(LF_EReservePhase, phase);
		LF_Debug.Warn(LF_ReserveJob.FEATURE, string.Format("reserve run of gang %1 was cut off by a restart in phase %2; it ended FAILED, %3 cash box(es) went back to the vault, the big-job lock is free", gangId, phaseName, stripped));
		s_sRestartFailedGang = gangId;
		ScheduleAnnounce();
		return stripped;
	}

	//------------------------------------------------------------------------------------------------
	//! Removes every reserve cash box from every stored inventory snapshot.
	//! \return How many boxes were removed.
	static int StripCashBoxes()
	{
		array<string> boxPrefabs = {};
		int removed;
		foreach (LF_StorageSnapshotRecord exported : LF_StorageSnapshot.ExportAll())
		{
			if (!exported || !exported.m_aItems)
				continue;

			LF_StorageSnapshotRecord record = LF_StorageSnapshot.Get(exported.m_sOwnerKey, exported.m_sSlot);
			if (!record || !record.m_aItems)
				continue;

			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				if (item && boxPrefabs.Find(item.m_sPrefab) < 0 && IsCashBoxPrefab(item.m_sPrefab))
					boxPrefabs.Insert(item.m_sPrefab);
			}

			int before = removed;
			foreach (string prefab : boxPrefabs)
			{
				removed += LF_StorageSnapshot.StripPrefabFrom(record, prefab);
			}

			if (removed > before)
				LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("%1 cash box(es) taken from the saved %2 of %3", removed - before, record.m_sSlot, record.m_sOwnerKey));
		}

		return removed;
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
