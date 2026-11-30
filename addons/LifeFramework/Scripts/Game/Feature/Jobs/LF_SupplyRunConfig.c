//------------------------------------------------------------------------------------------------
//! One lighthouse the supply run serves (#5299): its place id (the drop spot registers under it), the
//! name the toasts use, what a crate pays and how many minutes the run takes (a truck or a helicopter
//! from the depot, the figure `tools\cli economy` turns into dollars an hour).
[BaseContainerProps()]
class LF_SupplyRunSite
{
	[Attribute("", UIWidgets.EditBox, "Supply run: the lighthouse's place id; its drop spot component carries the same id")]
	string m_sId;

	[Attribute("", UIWidgets.EditBox, "Supply run: the lighthouse's name in a toast (a #key or plain US English text)")]
	string m_sName;

	[Attribute("0", UIWidgets.Auto, "Supply run: cash paid once for the day's crate", params: "0 100000")]
	int m_iPay;

	[Attribute("30", UIWidgets.Auto, "Supply run: minutes a steady run takes, depot to drop spot and back; the economy tool prices the hour from it", params: "5 600")]
	int m_iRunMinutes;

	//------------------------------------------------------------------------------------------------
	//! \return Dollars an hour of steady runs on this lighthouse; 0 for a run with no time.
	int HourlyPay()
	{
		if (m_iRunMinutes <= 0)
			return 0;

		return (m_iPay * 60 + m_iRunMinutes / 2) / m_iRunMinutes;
	}
}

//------------------------------------------------------------------------------------------------
//! Supply run numbers (#5299). The core ships no lighthouses (they are pack data); a pack overlay of
//! this class, listed in its mission header, sets the gate and its sites.
[BaseContainerProps(configRoot: true)]
class LF_SupplyRunConfig
{
	//! No core file: the overlays are matched by class, so there is no core path to name.
	static const ResourceName CONFIG_PATH = "";
	static const string LOG_LABEL = "supplyRun";

	static const int DEFAULT_MIN_LEVEL = 15;	// lf-fixed: fallback only, the card's rule (Hauling 15)
	static const int DEFAULT_XP = 100;	// lf-fixed: fallback only

	[Attribute("DELIVERY", UIWidgets.EditBox, "Supply run: the job track whose level gates the run and earns the XP (Hauling is the DELIVERY track)")]
	string m_sJob;

	[Attribute("15", UIWidgets.Auto, "Supply run: the job level a hauler needs to take or deliver a crate", params: "0 100")]
	int m_iMinLevel;

	[Attribute("100", UIWidgets.Auto, "Supply run: job XP for a crate delivered", params: "0 100000")]
	int m_iXp;

	[Attribute(desc: "Supply run: the lighthouses, each wanting one crate a real day")]
	ref array<ref LF_SupplyRunSite> m_aSites;

	protected static ref LF_SupplyRunConfig s_Config;
	protected static bool s_bLoadAttempted;

	//------------------------------------------------------------------------------------------------
	static LF_SupplyRunConfig CreateDefault()
	{
		LF_SupplyRunConfig config = new LF_SupplyRunConfig();
		config.m_sJob = "DELIVERY";
		config.m_iMinLevel = DEFAULT_MIN_LEVEL;
		config.m_iXp = DEFAULT_XP;
		config.m_aSites = {};
		return config;
	}

	//------------------------------------------------------------------------------------------------
	//! The defaults with every pack overlay of this class laid over them, in load order.
	static LF_SupplyRunConfig Get()
	{
		if (s_bLoadAttempted)
			return s_Config;

		s_bLoadAttempted = true;
		s_Config = CreateDefault();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(CONFIG_PATH, LF_SupplyRunConfig, LOG_LABEL, resources, names);
		foreach (int i, Resource resource : resources)
		{
			int changed = s_Config.ApplyContainer(resource.GetResource().ToBaseContainer());
			LF_Debug.Info(LF_ConfigService.FEATURE, string.Format("supplyRun: pack overlay %1 changed %2 fields", names[i], changed));
		}

		if (s_Config.m_aSites.IsEmpty())
			LF_Debug.Info(LF_SupplyRun.FEATURE, "no lighthouses configured: the supply run stays closed");

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	static void Reload()
	{
		s_Config = null;
		s_bLoadAttempted = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes `config` the one Get returns until Reload.
	static void UseForTest(LF_SupplyRunConfig config)
	{
		s_Config = config;
		s_bLoadAttempted = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Applies one pack `.conf`: the fields it sets directly; a site list it sets replaces ours.
	//! \return Fields changed.
	int ApplyContainer(BaseContainer container)
	{
		if (!container)
			return 0;

		int changed;
		if (container.IsVariableSetDirectly("m_sJob") && container.Get("m_sJob", m_sJob))
			changed++;
		if (container.IsVariableSetDirectly("m_iMinLevel") && container.Get("m_iMinLevel", m_iMinLevel))
			changed++;
		if (container.IsVariableSetDirectly("m_iXp") && container.Get("m_iXp", m_iXp))
			changed++;

		if (container.IsVariableSetDirectly("m_aSites"))
		{
			BaseContainerList list = container.GetObjectArray("m_aSites");
			if (list)
			{
				m_aSites = {};
				for (int i = 0; i < list.Count(); i++)
				{
					LF_SupplyRunSite site = LF_SupplyRunSite.Cast(BaseContainerTools.CreateInstanceFromContainer(list.Get(i)));
					if (site && !site.m_sId.IsEmpty() && site.m_iPay > 0)
						m_aSites.Insert(site);
					else
						LF_Debug.Error(LF_SupplyRun.FEATURE, string.Format("supply run site %1 skipped: it needs an id and a pay", i));
				}

				changed++;
			}
		}

		return changed;
	}

	//------------------------------------------------------------------------------------------------
	LF_SupplyRunSite FindSite(string id)
	{
		foreach (LF_SupplyRunSite site : m_aSites)
		{
			if (site && site.m_sId == id)
				return site;
		}
		return null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_SupplyRunConfig's statics (LF_StaticReset finds it by reflection).
class LF_SupplyRunConfig_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_SupplyRunConfig";
	}

	override void Apply()
	{
		LF_SupplyRunConfig.Reload();
	}
}
