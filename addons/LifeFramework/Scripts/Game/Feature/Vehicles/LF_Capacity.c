// LF_Capacity.c: the capacity ladder (0.3.0 W16 #4189, v2 in 0.4.0 WW-2 #5253). One table says what a player
// carries on foot (pockets, then a small or a large pack, in ore) and what each sold vehicle class carries
// (car, pickup, van, truck, in ore-sack units: native sacks plus cargo bed units), with the helicopter beside the
// ladder: fast, never the best hauler. It also says which vehicle each chain's best loop needs.
// Data: Configs/Vehicles/LF_Capacity.conf; each row's m_sAudit says what vanilla gives against the target
// (docs/balance/capacity-audit.md), so the storage overrides (WW-3 to WW-5) touch only the gaps. A sold prefab
// finds its rung through the m_sCapacityClass on its price row (RowForPrefab).
// tools/validation/validate-capacity-ladder.mjs checks the same ladder rule on the file text.

//------------------------------------------------------------------------------------------------
//! One rung of the ladder.
[BaseContainerProps()]
class LF_CapacityRow : Managed
{
	[Attribute("", UIWidgets.EditBox, "Class: pockets, small-pack, large-pack, car, pickup, van, truck or helicopter")]
	string m_sClass;

	[Attribute("0", UIWidgets.Auto, "Position in the table, 0 (pockets) up to 7 (helicopter)", params: "0 7")]
	int m_iRung;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "The vehicle prefab that stands for the class. Empty on foot, and for a class not sold yet", "et")]
	ResourceName m_Prefab;

	[Attribute("0", UIWidgets.Auto, "What the native storage holds: ore on foot (pockets, or what a pack adds), sacks in a vehicle", params: "0 100")]
	int m_iNativeSacks;

	[Attribute("0", UIWidgets.Auto, "Units of the vehicle's cargo bed; a bed the prefab has must hold this many", params: "0 100")]
	int m_iBedUnits;

	[Attribute("", UIWidgets.EditBox, "What vanilla gives against this row (docs/balance/capacity-audit.md) and what closes the gap")]
	string m_sAudit;

	//------------------------------------------------------------------------------------------------
	//! What the rung carries in all: its native storage plus its bed.
	int Total()
	{
		return m_iNativeSacks + m_iBedUnits;
	}

	//------------------------------------------------------------------------------------------------
	static LF_CapacityRow Make(string className, int rung, int nativeSacks, int bedUnits)
	{
		LF_CapacityRow row = new LF_CapacityRow();
		row.m_sClass = className;
		row.m_iRung = rung;
		row.m_iNativeSacks = nativeSacks;
		row.m_iBedUnits = bedUnits;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! One chain's best loop: the load of a single run and the vehicle class it cannot be done without.
[BaseContainerProps()]
class LF_CapacityLoop : Managed
{
	[Attribute("", UIWidgets.EditBox, "The chain, such as coal, iron or lumber")]
	string m_sChain;

	[Attribute("0", UIWidgets.Auto, "Sacks of the chain's best single run", params: "1 100")]
	int m_iBestRun;

	[Attribute("", UIWidgets.EditBox, "The vehicle class the run needs: the smallest rung that holds it (car to truck)")]
	string m_sNeeds;

	//------------------------------------------------------------------------------------------------
	static LF_CapacityLoop Make(string chain, int bestRun, string needs)
	{
		LF_CapacityLoop loop = new LF_CapacityLoop();
		loop.m_sChain = chain;
		loop.m_iBestRun = bestRun;
		loop.m_sNeeds = needs;
		return loop;
	}
}

//------------------------------------------------------------------------------------------------
//! The ladder rule, pure: no config, no entities.
class LF_CapacityRules
{
	//! The table, in order. Rows 0 to 2 are on foot (ore), 3 to 6 the hauling ladder (sacks), 7 the helicopter.
	static const ref array<string> CLASSES = {"pockets", "small-pack", "large-pack", "car", "pickup", "van", "truck", "helicopter"};
	static const int FIRST_VEHICLE = 3;	// lf-fixed: car
	static const int TOP_HAULER = 6;	// lf-fixed: truck
	static const int HELICOPTER = 7;	// lf-fixed: beside the ladder

	//------------------------------------------------------------------------------------------------
	//! The first thing wrong with a table, or "" when it is sound:
	//! - the eight classes in order, each on its own rung;
	//! - on foot: pockets carry something, a large pack adds more than a small one, and none has a bed;
	//! - car, pickup, van, truck each carry strictly more than the one below;
	//! - the helicopter carries something but less than the truck (fast, never the best hauler);
	//! - every loop needs a hauling class that holds its run, and the class below (from the pickup up) does not.
	static string Check(array<ref LF_CapacityRow> rows, array<ref LF_CapacityLoop> loops)
	{
		if (!rows || rows.Count() != CLASSES.Count())
			return "the table needs exactly 8 rows (pockets, small-pack, large-pack, car, pickup, van, truck, helicopter)";

		for (int i = 0; i < rows.Count(); i++)
		{
			LF_CapacityRow row = rows[i];
			if (!row || row.m_sClass != CLASSES[i])
				return string.Format("row %1 must be %2", i, CLASSES[i]);

			if (row.m_iRung != i)
				return string.Format("%1 is on rung %2, expected %3", row.m_sClass, row.m_iRung, i);

			if (i < FIRST_VEHICLE && row.m_iBedUnits != 0)
				return string.Format("%1 is on foot and has no cargo bed", row.m_sClass);

			if (row.Total() <= 0)
				return string.Format("%1 carries nothing", row.m_sClass);
		}

		if (rows[2].Total() <= rows[1].Total())
			return string.Format("large-pack adds %1, no more than small-pack (%2)", rows[2].Total(), rows[1].Total());

		for (int v = FIRST_VEHICLE + 1; v <= TOP_HAULER; v++)
		{
			if (rows[v].Total() <= rows[v - 1].Total())
				return string.Format("%1 carries %2, no more than %3 (%4)", rows[v].m_sClass, rows[v].Total(), rows[v - 1].m_sClass, rows[v - 1].Total());
		}

		if (rows[HELICOPTER].Total() >= rows[TOP_HAULER].Total())
			return string.Format("helicopter carries %1, as much as the truck (%2): it must never be the best hauler", rows[HELICOPTER].Total(), rows[TOP_HAULER].Total());

		if (!loops)
			return string.Empty;

		foreach (LF_CapacityLoop loop : loops)
		{
			if (!loop)
				continue;

			int rung = RungOf(rows, loop.m_sNeeds);
			if (rung < FIRST_VEHICLE)
				return string.Format("chain %1 needs %2, which is not a hauling class (car, pickup, van or truck)", loop.m_sChain, loop.m_sNeeds);

			if (loop.m_iBestRun > rows[rung].Total())
				return string.Format("chain %1 best run %2 does not fit a %3 (%4)", loop.m_sChain, loop.m_iBestRun, loop.m_sNeeds, rows[rung].Total());

			if (rung > FIRST_VEHICLE && loop.m_iBestRun <= rows[rung - 1].Total())
				return string.Format("chain %1 best run %2 fits a %3 (%4): it must need the next vehicle up", loop.m_sChain, loop.m_iBestRun, rows[rung - 1].m_sClass, rows[rung - 1].Total());
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! The hauling rung of a class (0 pockets up to 6 truck), or -1 for an unknown class and for the
	//! helicopter, which sits beside the ladder: owning one opens no hauling gate.
	static int RungOf(array<ref LF_CapacityRow> rows, string className)
	{
		int index = IndexOf(rows, className);
		if (index == HELICOPTER)
			return -1;

		return index;
	}

	//------------------------------------------------------------------------------------------------
	//! The row index of a class, the helicopter included, or -1.
	static int IndexOf(array<ref LF_CapacityRow> rows, string className)
	{
		if (!rows)
			return -1;

		foreach (int i, LF_CapacityRow row : rows)
		{
			if (row && row.m_sClass == className)
				return i;
		}

		return -1;
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(configRoot: true)]
class LF_CapacityConfig
{
	static const string FEATURE = "Vehicle";
	static const ResourceName CONFIG_PATH = "{9C41D7E205B3A68F}Configs/Vehicles/LF_Capacity.conf";

	[Attribute("", UIWidgets.Object, "The table, one row per rung, pockets first and the helicopter last")]
	ref array<ref LF_CapacityRow> m_aRows;

	[Attribute("", UIWidgets.Object, "Each chain's best loop and the vehicle it needs")]
	ref array<ref LF_CapacityLoop> m_aLoops;

	protected static ref LF_CapacityConfig s_Config;
	protected static bool s_bLoadAttempted;

	//------------------------------------------------------------------------------------------------
	//! The loaded table, or null (logged once) when the file does not resolve.
	static LF_CapacityConfig Get()
	{
		if (s_bLoadAttempted)
			return s_Config;

		s_bLoadAttempted = true;
		Resource container = BaseContainerTools.LoadContainer(CONFIG_PATH);
		if (!container || !container.GetResource())
		{
			LF_Debug.Error(FEATURE, string.Format("capacity table does not resolve: %1", CONFIG_PATH));
			return null;
		}

		s_Config = LF_CapacityConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(container.GetResource().ToBaseContainer()));
		if (!s_Config)
		{
			LF_Debug.Error(FEATURE, string.Format("capacity table has an unexpected root class: %1", CONFIG_PATH));
			return null;
		}

		string problem = LF_CapacityRules.Check(s_Config.m_aRows, s_Config.m_aLoops);
		if (!problem.IsEmpty())
			LF_Debug.Error(FEATURE, "capacity table is not a ladder: " + problem);

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! Drops the cached table so the next Get() loads it again.
	static void Reload()
	{
		s_Config = null;
		s_bLoadAttempted = false;
	}

	//------------------------------------------------------------------------------------------------
	//! The row of a class (the helicopter included), or null.
	LF_CapacityRow Find(string className)
	{
		int index = LF_CapacityRules.IndexOf(m_aRows, className);
		if (index < 0)
			return null;

		return m_aRows[index];
	}

	//------------------------------------------------------------------------------------------------
	//! What a class carries in all (ore on foot, sacks in a vehicle); 0 for an unknown class or no table
	//! (a caller never reads that as "carries nothing" by luck: it logs).
	static int SacksOf(string className)
	{
		LF_CapacityRow row = RowOf(className);
		if (!row)
			return 0;

		return row.Total();
	}

	//------------------------------------------------------------------------------------------------
	//! Ore a player carries on foot with this tier: the pockets alone, or the pockets plus one pack.
	//! 0 (logged) for a class that is not on foot.
	static int OnFootOre(string className)
	{
		LF_CapacityConfig config = Get();
		if (!config)
			return 0;

		int index = LF_CapacityRules.IndexOf(config.m_aRows, className);
		if (index < 0 || index >= LF_CapacityRules.FIRST_VEHICLE)
		{
			LF_Debug.Warn(FEATURE, "capacity table has no on-foot tier " + className);
			return 0;
		}

		int ore = config.m_aRows[0].Total();
		if (index > 0)
			ore += config.m_aRows[index].Total();

		return ore;
	}

	//------------------------------------------------------------------------------------------------
	//! The row of a class from the loaded table, or null (logged).
	static LF_CapacityRow RowOf(string className)
	{
		LF_CapacityConfig config = Get();
		if (!config)
			return null;

		LF_CapacityRow row = config.Find(className);
		if (!row)
			LF_Debug.Warn(FEATURE, "capacity table has no class " + className);

		return row;
	}

	//------------------------------------------------------------------------------------------------
	//! The rung of a sold vehicle prefab, through the m_sCapacityClass on its price row; null when the
	//! prefab is not sold or its row names no class (an unclassed row is logged, so a gap shows).
	static LF_CapacityRow RowForPrefab(ResourceName prefab)
	{
		LF_VehiclePricesConfig prices = LF_VehiclePricesConfig.Get();
		if (!prices)
			return null;

		string capacityClass = prices.CapacityClassOf(prefab);
		if (capacityClass.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, "sold vehicle has no capacity class: " + prefab);
			return null;
		}

		return RowOf(capacityClass);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of the capacity table cache (LF_StaticReset finds it by reflection).
class LF_CapacityConfig_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_CapacityConfig";
	}

	override void Apply()
	{
		LF_CapacityConfig.Reload();
	}
}
