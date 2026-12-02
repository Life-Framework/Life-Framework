//------------------------------------------------------------------------------------------------
//! One weekly boat contact (#5287, SO-15): at the weekly session a smuggler's crate lands at a cove
//! spot and stays for a window. The first crew to carry it to the outpost buyer sells it there: the
//! boat crate is the run (#5577), so LF_OutpostBuyer takes a crate marked here without a convoy run,
//! once, at the buyer's crate price. The pack says when and where
//! (`LF_BoatContactConfig`); the core holds no time and no place.
[BaseContainerProps()]
class LF_BoatContactRow
{
	[Attribute("", UIWidgets.EditBox, "Id of the drop spot: the placeId of an LF_BoatContactComponent")]
	string m_sPlaceId;

	[Attribute("6", UIWidgets.Auto, "UK weekday the crate lands: 1 Monday to 7 Sunday", params: "1 7")]
	int m_iWeekday;

	[Attribute("19", UIWidgets.Auto, "UK hour it lands (0 to 23)", params: "0 23")]
	int m_iStartHour;

	[Attribute("0", UIWidgets.Auto, "UK minute it lands (0 to 59)", params: "0 59")]
	int m_iStartMinute;

	[Attribute("120", UIWidgets.Auto, "Minutes the crate stays before the boat takes it back", params: "1 1440")]
	int m_iWindowMinutes;

	//------------------------------------------------------------------------------------------------
	static LF_BoatContactRow Make(string placeId, int weekday, int hour, int minute, int windowMinutes)
	{
		LF_BoatContactRow row = new LF_BoatContactRow();
		row.m_sPlaceId = placeId;
		row.m_iWeekday = weekday;
		row.m_iStartHour = hour;
		row.m_iStartMinute = minute;
		row.m_iWindowMinutes = windowMinutes;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	//! \return An empty string when the row is usable, else why not.
	string Problem()
	{
		if (m_sPlaceId.IsEmpty())
			return "no place id";
		if (m_iWeekday < 1 || m_iWeekday > 7)
			return "weekday outside 1 to 7";
		if (m_iStartHour < 0 || m_iStartHour > 23 || m_iStartMinute < 0 || m_iStartMinute > 59)
			return "start time outside the day";
		if (m_iWindowMinutes < 1 || m_iStartHour * 60 + m_iStartMinute + m_iWindowMinutes > 1440)
			return "window empty or running past midnight";

		return "";
	}
}

//------------------------------------------------------------------------------------------------
//! One week's cargo of the boat crate (#5725, D19): what the smuggler brought. The pack lists them in
//! order; the week number picks one, so two weeks in a row differ and no state is saved.
[BaseContainerProps()]
class LF_BoatContactContentsRow
{
	[Attribute("", UIWidgets.EditBox, "Id of this week's cargo, e.g. cigarettes. Unique in the table")]
	string m_sId;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "The crate prefab that week: a prefab inheriting the contraband crate, with the cargo's name and look. Its buyer row (outpost:<id>:boat plus this prefab) prices it. Empty lands the plain contraband crate", "et")]
	ResourceName m_sCratePrefab;

	//------------------------------------------------------------------------------------------------
	static LF_BoatContactContentsRow Make(string id, ResourceName cratePrefab = "")
	{
		LF_BoatContactContentsRow row = new LF_BoatContactContentsRow();
		row.m_sId = id;
		row.m_sCratePrefab = cratePrefab;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! The pack overlay file root: one row per drop spot, and the weekly cargo table.
[BaseContainerProps(configRoot: true)]
class LF_BoatContactConfig
{
	[Attribute("", UIWidgets.Object, "One row per drop spot")]
	ref array<ref LF_BoatContactRow> m_aRows;

	[Attribute("", UIWidgets.Object, "The cargo table: week n lands row n modulo the row count")]
	ref array<ref LF_BoatContactContentsRow> m_aContents;
}

//------------------------------------------------------------------------------------------------
//! The schedule's pure rules: UK local time from a unix second, and whether a row's window is open.
//! No world and no clock; the caller passes the time. Ints stay exact (unix seconds fit until 2038).
class LF_BoatContactRules
{
	static const int HOUR_S = 3600;
	static const int DAY_S = 86400;

	//------------------------------------------------------------------------------------------------
	//! The calendar year a day number (days since 1970-01-01) falls in.
	static int YearOfDay(int dayNumber)
	{
		int year = 1970 + dayNumber / 366;
		while (LF_IslandCalendarRules.DayNumber(year + 1, 1, 1) <= dayNumber)
		{
			year++;
		}

		return year;
	}

	//------------------------------------------------------------------------------------------------
	//! The day number of the last Sunday of a 31-day month (March or October).
	static int LastSunday(int year, int month)
	{
		int dayNumber = LF_IslandCalendarRules.DayNumber(year, month, 31);
		int weekday = LF_IslandCalendarRules.Weekday(dayNumber);
		if (weekday < 7)
			dayNumber -= weekday;

		return dayNumber;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds UK local time runs ahead of UTC at a unix second: one hour from 01:00 UTC on the last
	//! Sunday of March to 01:00 UTC on the last Sunday of October, none outside.
	static int UkOffsetSeconds(int unix)
	{
		int year = YearOfDay(unix / DAY_S);
		int summerStart = LastSunday(year, 3) * DAY_S + HOUR_S;
		int summerEnd = LastSunday(year, 10) * DAY_S + HOUR_S;
		if (unix >= summerStart && unix < summerEnd)
			return HOUR_S;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The unix second the window open at `unix` began, or -1 when the row is closed then.
	static int WindowStart(int unix, LF_BoatContactRow row)
	{
		if (!row || !row.Problem().IsEmpty())
			return -1;

		int local = unix + UkOffsetSeconds(unix);
		int dayNumber = local / DAY_S;
		int secondOfDay = local % DAY_S;
		if (LF_IslandCalendarRules.Weekday(dayNumber) != row.m_iWeekday)
			return -1;

		int from = (row.m_iStartHour * 60 + row.m_iStartMinute) * 60;
		int to = from + row.m_iWindowMinutes * 60;
		if (secondOfDay < from || secondOfDay >= to)
			return -1;

		return unix - (secondOfDay - from);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpen(int unix, LF_BoatContactRow row)
	{
		return WindowStart(unix, row) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The UK week a unix second falls in, counted from the epoch with Monday the first day (1970-01-01 was
	//! a Thursday, so day 4 is the first Monday). A pure function of the date: a restart gives the same week.
	static int WeekNumber(int unix)
	{
		int local = unix + UkOffsetSeconds(unix);
		return (local / DAY_S + 3) / 7;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The index into a cargo table of `count` rows for a week, or -1 for an empty table.
	static int ContentsIndex(int week, int count)
	{
		if (count < 1)
			return -1;

		return week % count;
	}
}

//------------------------------------------------------------------------------------------------
//! The crate lying at one spot: which window dropped it and which entity it is.
class LF_BoatContactDrop : Managed
{
	int m_iWindow;
	EntityID m_CrateId = EntityID.INVALID;
	//! The cargo id that week's table row gave (empty when the pack has no table).
	string m_sContentsId;
	//! The prefab that crate was landed as (the cargo's own crate, else the plain contraband crate).
	ResourceName m_sCratePrefab;
}

//------------------------------------------------------------------------------------------------
//! Server: lands the crate when a spot's window opens and takes it back when the window closes.
//! Nothing is saved: the window is worked out from the real date, so a restart inside the window
//! lands a fresh crate and one outside it lands none.
class LF_BoatContact
{
	static const string FEATURE = "BoatContact";
	static const string PLACE_KIND = "boat_contact";
	//! How often a spot looks at the clock.
	static const int TICK_MS = 30000;	// lf-fixed: how often a spot reads the clock; the window, not this, is the tuning knob

	protected static ref array<ref LF_BoatContactRow> s_aRows;
	//! The pack's weekly cargo table (#5725), loaded with the rows.
	protected static ref array<ref LF_BoatContactContentsRow> s_aContents;
	protected static bool s_bLoaded;
	protected static ref map<string, ref LF_BoatContactDrop> s_mDrops;
	//! Every crate the boat landed that has not been sold or taken back (#5577): the boat crate is the
	//! run, so the outpost buyer takes a marked crate without a convoy run. Server only. The live mark is
	//! the entity ID; a crate in an inventory snapshot (carried, a car's trunk, a stash) keeps it through a
	//! relog and a restart because the snapshot records it (LF_StorageItemRecord.m_bBoatCrate, the
	//! "boatcrate" section, #5581) and MarkBoatCrate puts it back on the restored entity. A crate left on
	//! the ground is not saved at all.
	protected static ref array<EntityID> s_aBoatCrates;
	//! Dev clock (the `boat clock` harness verb): the unix second the spots read instead of the real one; 0 is off.
	protected static int s_iClockOverride;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aRows = null;
		s_aContents = null;
		s_bLoaded = false;
		s_mDrops = null;
		s_aBoatCrates = null;
		s_iClockOverride = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when `crate` is a crate the boat landed and nobody has sold yet.
	static bool IsBoatCrate(IEntity crate)
	{
		return crate && s_aBoatCrates && s_aBoatCrates.Find(crate.GetID()) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: mark `crate` as a boat crate (the boat landed it, or a snapshot restore put a saved boat
	//! crate back as a new entity, #5581). Marking twice is a no-op.
	static void MarkBoatCrate(IEntity crate)
	{
		if (!crate || !Replication.IsServer() || IsBoatCrate(crate))
			return;

		if (!s_aBoatCrates)
			s_aBoatCrates = {};

		s_aBoatCrates.Insert(crate.GetID());
		LF_Debug.Info(FEATURE, "boat contact: a crate carries the boat mark");
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `crate` is no boat crate (a snapshot restore matched it to a plain crate's record, #5581).
	static void UnmarkBoatCrate(IEntity crate)
	{
		if (!crate || !Replication.IsServer() || !IsBoatCrate(crate))
			return;

		s_aBoatCrates.RemoveItem(crate.GetID());
		LF_Debug.Info(FEATURE, "boat contact: a restore matched a boat crate to a plain record; its mark is off");
	}

	//------------------------------------------------------------------------------------------------
	//! \return The first boat crate `user` carries (inventory, hands or gadget slot), or null.
	static IEntity CarriedBoatCrate(IEntity user)
	{
		if (!user || !s_aBoatCrates || s_aBoatCrates.IsEmpty())
			return null;

		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(user);
		if (storage)
		{
			// The plain crate and every cargo crate of the pack's table are boat crates when marked.
			array<ResourceName> prefabs = CargoPrefabs();
			prefabs.Insert(LF_Contraband.ITEM);
			foreach (ResourceName prefab : prefabs)
			{
				foreach (IEntity stored : LF_InventoryUtils.FindItemsByPrefab(storage, prefab))
				{
					if (IsBoatCrate(stored))
						return stored;
				}
			}
		}

		foreach (IEntity held : LF_InventoryUtils.CollectCarried(user))
		{
			if (!IsBoatCrate(held))
				continue;

			string heldPrefab = LF_Utils.GetPrefabName(held);
			if (LF_Utils.SamePrefab(heldPrefab, LF_Contraband.ITEM) || !ContentsIdForPrefab(heldPrefab).IsEmpty())
				return held;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the buyer took boat crate `crate` from `user`: forget its mark and delete it, so it sells
	//! once. \return True when the crate was a carried boat crate and is gone.
	static bool ConsumeBoatCrate(IEntity user, IEntity crate)
	{
		if (!Replication.IsServer() || !user || !IsBoatCrate(crate))
			return false;

		s_aBoatCrates.RemoveItem(crate.GetID());
		CharacterControllerComponent controller = LF_Component<CharacterControllerComponent>.Find(user);
		if (controller && controller.GetAttachedGadgetAtLeftHandSlot() == crate)
			controller.RemoveGadgetFromHand(true);

		SCR_EntityHelper.DeleteEntityAndChildren(crate);
		LF_Debug.Info(FEATURE, "boat contact: a boat crate was sold and is gone");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Dev harness: makes the spots read this unix second until reset (0 returns to the real clock).
	static void SetClockOverride(int unix)
	{
		s_iClockOverride = unix;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The unix second the spots read: the dev override when one is set, else the real clock.
	static int Now()
	{
		if (s_iClockOverride > 0)
			return s_iClockOverride;

		return System.GetUnixTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes `rows` the schedule until ResetStatics.
	static void UseRowsForTest(array<ref LF_BoatContactRow> rows)
	{
		s_aRows = rows;
		s_bLoaded = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes `contents` the cargo table until ResetStatics (the rows stay as they are).
	static void UseContentsForTest(array<ref LF_BoatContactContentsRow> contents)
	{
		if (!s_aRows)
			s_aRows = new array<ref LF_BoatContactRow>();

		s_aContents = contents;
		s_bLoaded = true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The id of the cargo the boat brings in the week `week` falls in, or an empty string when the
	//! pack has no table. Derived from the week alone: nothing is saved, a restart gives the same answer.
	static string ContentsIdForWeek(int week)
	{
		Rows();
		if (!s_aContents)
			return "";

		int index = LF_BoatContactRules.ContentsIndex(week, s_aContents.Count());
		if (index < 0 || !s_aContents[index])
			return "";

		return s_aContents[index].m_sId;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The crate prefab the cargo `contentsId` lands as: the table row's own crate, else the plain
	//! contraband crate (a pack with no table, or a row with no prefab).
	static ResourceName CratePrefabForContents(string contentsId)
	{
		Rows();
		if (s_aContents && !contentsId.IsEmpty())
		{
			foreach (LF_BoatContactContentsRow row : s_aContents)
			{
				if (row && row.m_sId == contentsId && !row.m_sCratePrefab.IsEmpty())
					return row.m_sCratePrefab;
			}
		}

		return LF_Contraband.ITEM;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The cargo id whose crate prefab is `prefab`, or an empty string for the plain crate or any other item.
	static string ContentsIdForPrefab(ResourceName prefab)
	{
		Rows();
		if (!s_aContents || prefab.IsEmpty() || LF_Utils.SamePrefab(prefab, LF_Contraband.ITEM))
			return "";

		foreach (LF_BoatContactContentsRow row : s_aContents)
		{
			if (row && !row.m_sCratePrefab.IsEmpty() && LF_Utils.SamePrefab(prefab, row.m_sCratePrefab))
				return row.m_sId;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! \return The cargo crate prefabs of the pack's table (never the plain contraband crate), each once.
	static array<ResourceName> CargoPrefabs()
	{
		Rows();
		array<ResourceName> prefabs = {};
		if (!s_aContents)
			return prefabs;

		foreach (LF_BoatContactContentsRow row : s_aContents)
		{
			if (!row || row.m_sCratePrefab.IsEmpty() || LF_Utils.SamePrefab(row.m_sCratePrefab, LF_Contraband.ITEM))
				continue;

			bool known;
			foreach (ResourceName seen : prefabs)
			{
				if (LF_Utils.SamePrefab(seen, row.m_sCratePrefab))
					known = true;
			}

			if (!known)
				prefabs.Insert(row.m_sCratePrefab);
		}

		return prefabs;
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many cargo crates (a table prefab, not the plain contraband crate) `user` carries.
	static int CountCargoCrates(IEntity user)
	{
		if (!user)
			return 0;

		int total;
		foreach (ResourceName prefab : CargoPrefabs())
		{
			int amount = LF_InventoryUtils.GetAmount(user, prefab);
			if (amount > 0)
				total += amount;
		}

		return total;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The cargo id of the crate lying at a spot, or an empty string when none lies there.
	static string DropContentsId(string placeId)
	{
		if (!s_mDrops)
			return "";

		LF_BoatContactDrop drop = s_mDrops.Get(placeId);
		if (!drop)
			return "";

		return drop.m_sContentsId;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The prefab of the crate lying at a spot (its cargo's own crate), or empty when none lies there.
	static ResourceName DropCratePrefab(string placeId)
	{
		if (!s_mDrops)
			return "";

		LF_BoatContactDrop drop = s_mDrops.Get(placeId);
		if (!drop)
			return "";

		return drop.m_sCratePrefab;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The pack's row for a drop spot, or null when it has none (the core drops nothing).
	static LF_BoatContactRow RowFor(string placeId)
	{
		foreach (LF_BoatContactRow row : Rows())
		{
			if (row.m_sPlaceId == placeId)
				return row;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while a crate this spot dropped is still in the world (or in somebody's hands).
	static bool HasDrop(string placeId)
	{
		return s_mDrops && s_mDrops.Contains(placeId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one look at the clock for one spot. Lands one crate when the window opens (a later call
	//! in the same window lands none), takes an unclaimed crate back when it closes.
	//! \return True when this call landed a crate.
	static bool TickPlace(string placeId, int unixNow)
	{
		if (!Replication.IsServer())
			return false;

		LF_BoatContactRow row = RowFor(placeId);
		if (!row)
			return false;

		int window = LF_BoatContactRules.WindowStart(unixNow, row);
		if (window < 0)
		{
			Withdraw(placeId);
			return false;
		}

		if (!s_mDrops)
			s_mDrops = new map<string, ref LF_BoatContactDrop>();

		LF_BoatContactDrop held = s_mDrops.Get(placeId);
		if (held && held.m_iWindow == window)
			return false;

		IEntity spot = LF_Places.Find(PLACE_KIND, placeId);
		if (!spot)
		{
			LF_Debug.Error(FEATURE, string.Format("boat contact: no drop spot '%1' is placed, nothing lands", placeId));
			return false;
		}

		Withdraw(placeId);
		// The week's cargo decides which crate lands (#5725): its own prefab, so the player sees what came in.
		string contentsId = ContentsIdForWeek(LF_BoatContactRules.WeekNumber(window));
		ResourceName cratePrefab = CratePrefabForContents(contentsId);
		IEntity crate = LF_Utils.SpawnEntityPrefab(cratePrefab, spot.GetOrigin());
		if (!crate && !LF_Utils.SamePrefab(cratePrefab, LF_Contraband.ITEM))
		{
			// A cargo crate that does not load still lands as the plain crate: the week is not lost.
			LF_Debug.Error(FEATURE, string.Format("boat contact: cargo crate '%1' for '%2' did not spawn, the plain crate lands", cratePrefab, contentsId));
			cratePrefab = LF_Contraband.ITEM;
			crate = LF_Utils.SpawnEntityPrefab(cratePrefab, spot.GetOrigin());
		}

		if (!crate)
		{
			LF_Debug.Error(FEATURE, string.Format("boat contact: the crate did not spawn at '%1'", placeId));
			return false;
		}

		LF_BoatContactDrop drop = new LF_BoatContactDrop();
		drop.m_iWindow = window;
		drop.m_CrateId = crate.GetID();
		drop.m_sContentsId = contentsId;
		drop.m_sCratePrefab = cratePrefab;
		s_mDrops.Set(placeId, drop);
		MarkBoatCrate(crate);
		LF_Debug.Info(FEATURE, string.Format("boat contact: a crate landed at '%1' for %2 min, cargo '%3'", placeId, row.m_iWindowMinutes, drop.m_sContentsId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The window closed: the boat takes back a crate nobody lifted. A crate in a crew's hands stays
	//! theirs and keeps its boat mark (it still sells at the outpost buyer).
	protected static void Withdraw(string placeId)
	{
		if (!s_mDrops)
			return;

		LF_BoatContactDrop drop = s_mDrops.Get(placeId);
		if (!drop)
			return;

		s_mDrops.Remove(placeId);
		if (!GetGame() || !GetGame().GetWorld())
			return;

		IEntity crate = GetGame().GetWorld().FindEntityByID(drop.m_CrateId);
		if (!crate)
		{
			// Gone already (sold, or deleted with a body): drop a stale mark.
			if (s_aBoatCrates)
				s_aBoatCrates.RemoveItem(drop.m_CrateId);
			return;
		}

		if (crate.GetParent())
			return;

		if (s_aBoatCrates)
			s_aBoatCrates.RemoveItem(drop.m_CrateId);

		SCR_EntityHelper.DeleteEntityAndChildren(crate);
		LF_Debug.Info(FEATURE, string.Format("boat contact: the boat took back the crate at '%1'", placeId));
	}

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_BoatContactRow> Rows()
	{
		if (s_bLoaded && s_aRows)
			return s_aRows;

		s_bLoaded = true;
		s_aRows = new array<ref LF_BoatContactRow>();
		s_aContents = new array<ref LF_BoatContactContentsRow>();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_BoatContactConfig, FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_BoatContactConfig overlay = LF_BoatContactConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay)
				continue;

			if (overlay.m_aContents)
			{
				foreach (LF_BoatContactContentsRow cargo : overlay.m_aContents)
				{
					if (!cargo || cargo.m_sId.IsEmpty())
					{
						LF_Debug.Error(FEATURE, string.Format("boat contact cargo row in %1 has no id", names[i]));
						continue;
					}

					s_aContents.Insert(cargo);
				}
			}

			if (!overlay.m_aRows)
				continue;

			foreach (LF_BoatContactRow row : overlay.m_aRows)
			{
				if (!row)
					continue;

				string problem = row.Problem();
				if (!problem.IsEmpty())
				{
					LF_Debug.Error(FEATURE, string.Format("boat contact row '%1' in %2 is unusable: %3", row.m_sPlaceId, names[i], problem));
					continue;
				}

				s_aRows.Insert(row);
			}

			LF_Debug.Info(FEATURE, string.Format("boat contact: overlay %1 gave %2 rows", names[i], overlay.m_aRows.Count()));
		}

		return s_aRows;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_BoatContact's statics (LF_StaticReset finds it by reflection).
class LF_BoatContact_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_BoatContact";
	}

	override void Apply()
	{
		LF_BoatContact.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Marks the cove spot the smuggler's crate lands at. It registers its entity in LF_Places under
//! `boat_contact` on the server and looks at the clock every LF_BoatContact.TICK_MS. A pack places it
//! and names the spot in its schedule row; the core holds no place.
[ComponentEditorProps(category: "LifeFramework/Feature/Crime", description: "The cove spot a weekly smuggler's crate lands at.")]
class LF_BoatContactComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_BoatContactComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Stable spot id the pack's schedule row names. Empty uses the entity name.")]
	protected string m_sPlaceId;

	//------------------------------------------------------------------------------------------------
	string GetPlaceId()
	{
		if (!m_sPlaceId.IsEmpty())
			return m_sPlaceId;

		IEntity owner = GetOwner();
		if (owner)
			return owner.GetName();

		return "";
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// The boat's schedule is the server's; a client never learns where the cove is.
		if (!Replication.IsServer())
			return;

		string id = GetPlaceId();
		if (id.IsEmpty())
		{
			LF_Debug.Error(LF_BoatContact.FEATURE, "boat contact spot has no id and the entity is unnamed");
			return;
		}

		LF_Places.Register(LF_BoatContact.PLACE_KIND, id, owner);
		GetGame().GetCallqueue().CallLater(Tick, LF_BoatContact.TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		LF_BoatContact.TickPlace(GetPlaceId(), LF_BoatContact.Now());
	}
}
