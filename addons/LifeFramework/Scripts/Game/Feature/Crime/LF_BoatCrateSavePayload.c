//------------------------------------------------------------------------------------------------
//! Boat crates of one stored snapshot (#5581): the item indexes that are boat crates, and the snapshot's
//! item count so a load applies them only to the same list. Keyed by the snapshot's stable owner key and
//! slot name. Field order is the save order; append only.
class LF_StorageBoatCrateRecord : Managed
{
	string m_sOwnerKey;
	string m_sSlot;
	int m_iItemCount;
	ref array<int> m_aBoatCrates = {};
}

//------------------------------------------------------------------------------------------------
//! Save section "boatcrate" (#5581): which items of every stored inventory snapshot (a player's carried
//! inventory, a car's trunk, a stash) are crates the weekly boat landed (LF_BoatContact). The live mark
//! is an entity ID, so without this a restart brings the crate back as a plain one the outpost buyer
//! refuses. A relog needs no save: the snapshot in memory carries LF_StorageItemRecord.m_bBoatCrate.
//! Sections apply after every legacy payload, so the "carried" payload has already loaded the snapshots
//! this fills in.
//------------------------------------------------------------------------------------------------
class LF_BoatCrateSavePayload : LF_SavePayload
{
	static const string NAME = "boatcrate";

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
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_StorageBoatCrateRecord> rows = ExportRows();
		context.WriteValue("rows", rows);
		LF_Debug.Log("Persistence", string.Format("saved boat crates of %1 snapshot(s)", rows.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_StorageBoatCrateRecord> rows = new array<ref LF_StorageBoatCrateRecord>();
		if (!context.ReadValue("rows", rows))
		{
			LF_Debug.Warn(LF_BoatContact.FEATURE, "boat crates failed to read, saved boat crates load as plain crates");
			return false;
		}

		int matched = ApplyRows(rows);
		LF_Debug.Info("Persistence", string.Format("applied boat crates to %1 of %2 snapshot(s)", matched, rows.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before #5581: the mark was never saved, so a saved crate loads as a plain one, as it
	//! did after any restart before.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_BoatContact.FEATURE, "save has no boat crates; saved crates load as plain crates");
	}

	//------------------------------------------------------------------------------------------------
	//! One row per stored snapshot that holds a boat crate.
	static array<ref LF_StorageBoatCrateRecord> ExportRows()
	{
		array<ref LF_StorageBoatCrateRecord> rows = new array<ref LF_StorageBoatCrateRecord>();
		foreach (LF_StorageSnapshotRecord record : LF_StorageSnapshot.ExportAll())
		{
			if (!record || !record.m_aItems)
				continue;

			LF_StorageBoatCrateRecord row = new LF_StorageBoatCrateRecord();
			row.m_sOwnerKey = record.m_sOwnerKey;
			row.m_sSlot = record.m_sSlot;
			row.m_iItemCount = record.m_aItems.Count();
			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				LF_StorageItemRecord item = record.m_aItems[index];
				if (item && item.m_bBoatCrate)
					row.m_aBoatCrates.Insert(index);
			}

			if (!row.m_aBoatCrates.IsEmpty())
				rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs after the carried payload loaded the snapshots. Replacement: every item of a matched snapshot
	//! takes the row's mark, so a second load ends the same. A row whose snapshot is gone or whose item
	//! count differs is skipped with a warning (those crates come back plain).
	//! \return Number of snapshots that took their boat crates.
	static int ApplyRows(array<ref LF_StorageBoatCrateRecord> rows)
	{
		if (!rows)
			return 0;

		int matched;
		foreach (LF_StorageBoatCrateRecord row : rows)
		{
			if (!row || !row.m_aBoatCrates)
				continue;

			LF_StorageSnapshotRecord record = LF_StorageSnapshot.Get(row.m_sOwnerKey, row.m_sSlot);
			if (!record || !record.m_aItems || record.m_aItems.Count() != row.m_iItemCount)
			{
				LF_Debug.Warn(LF_BoatContact.FEATURE, string.Format("boat crates for %1/%2 skipped: no matching snapshot", row.m_sOwnerKey, row.m_sSlot));
				continue;
			}

			for (int index = 0; index < record.m_aItems.Count(); index++)
			{
				if (record.m_aItems[index])
					record.m_aItems[index].m_bBoatCrate = row.m_aBoatCrates.Find(index) >= 0;
			}

			matched++;
		}

		return matched;
	}
}
