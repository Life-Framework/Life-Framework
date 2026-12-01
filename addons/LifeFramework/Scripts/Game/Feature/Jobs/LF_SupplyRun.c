//------------------------------------------------------------------------------------------------
//! The lighthouse supply run (#5299, epic #4142, D8). Each lighthouse keeper takes one supply crate a
//! real day from each hauler (#5211: per hauler, so several haulers can each run every lighthouse a day,
//! the loop that pays a helicopter back). A hauler at the gate level (Hauling is the DELIVERY track,
//! level 15) takes a crate at the depot (it lands on the shoulder like any chain good), carries it by
//! truck or helicopter and hands it in at the lighthouse's drop spot: the hauler's first crate there that
//! day pays, their second one is refused in words and stays with them. The pay goes through the cash funnel every job uses
//! (`LF_MoneyUtils.AddCash`) and the job XP through `LF_JobLevels`; there is no new money path.
//!
//! The depot and the drop spots are components found through LF_Places (kinds `supply_depot` and
//! `lighthouse_drop`), never by name or coordinate. Not saved: the day book starts empty with each
//! server start, as the export order book does, and a restart only ever lets a keeper be served again.
class LF_SupplyRun
{
	static const string FEATURE = "SupplyRun";
	static const string DEPOT_KIND = "supply_depot";
	static const string DROP_KIND = "lighthouse_drop";
	static const ResourceName CRATE = "{70C382293F129701}Prefabs/Items/Haul/LF_GoodsCrate.et";
	static const int DAY_SECONDS = 86400;	// lf-fixed: a real day, not a tunable
	//! Metres from the spot the hauler must stand in: the action context's reach with room for lag.
	static const float REACH_M = 6.0;	// lf-fixed: what "at the spot" means, not a server tunable

	static const string REFUSE_LEVEL = "#LF-SupplyRun_RefuseLevel";
	static const string REFUSE_CLOSED = "#LF-SupplyRun_RefuseClosed";
	static const string REFUSE_CARRYING = "#LF-SupplyRun_RefuseCarrying";
	static const string REFUSE_NO_CRATE = "#LF-SupplyRun_RefuseNoCrate";
	static const string REFUSE_SERVED = "#LF-SupplyRun_RefuseServed";
	static const string REFUSE_FAR = "#LF-SupplyRun_RefuseFar";
	static const string REFUSE_NOT_TODAY = "#LF-SupplyRun_RefuseNotToday";

	//! "<hauler uid>|<lighthouse id>" -> the real day (unix days) that hauler last served that lighthouse.
	protected static ref map<string, int> s_mServed;
	protected static int s_iDayForTest = -1;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mServed = null;
		s_iDayForTest = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The real day now, counted in whole days since 1970.
	static int Today()
	{
		if (s_iDayForTest >= 0)
			return s_iDayForTest;

		return System.GetUnixTime() / DAY_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: pins the day Today returns until ResetStatics.
	static void SetDayForTest(int day)
	{
		s_iDayForTest = day;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> Served()
	{
		if (!s_mServed)
			s_mServed = new map<string, int>();

		return s_mServed;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The day book key of one hauler at one lighthouse.
	protected static string ServedKey(string uid, string siteId)
	{
		return uid + "|" + siteId;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when hauler `uid` has brought the lighthouse its crate on the real day `day`.
	static bool IsServed(string uid, string siteId, int day)
	{
		int last;
		if (!Served().Find(ServedKey(uid, siteId), last))
			return false;

		return last == day;
	}

	//------------------------------------------------------------------------------------------------
	//! The lighthouse a drop spot entity stands for, found through LF_Places, or null.
	static LF_SupplyRunSite SiteOf(notnull LF_SupplyRunConfig config, IEntity drop)
	{
		if (!drop)
			return null;

		foreach (LF_SupplyRunSite site : config.m_aSites)
		{
			if (site && LF_Places.Find(DROP_KIND, site.m_sId) == drop)
				return site;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Empty when the hauler's job level opens the run, else the refusal key.
	static string CheckLevel(string uid, notnull LF_SupplyRunConfig config)
	{
		int level = LF_JobLevels.LevelOf(uid, config.m_sJob);
		if (level < config.m_iMinLevel)
		{
			LF_Debug.Info(FEATURE, string.Format("refused: %1 is %2 level %3, the supply run needs %4", uid, config.m_sJob, level, config.m_iMinLevel));
			return REFUSE_LEVEL;
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` takes one supply crate at the depot. The crate is spawned beside the hauler and
	//! hoisted onto the shoulder (the same rule the F-key runs); a refused hoist deletes it again.
	//! \return Empty on success, else the refusal as a string key.
	static string Take(IEntity user, IEntity depot)
	{
		if (!user || !depot || (Replication.IsRunning() && !Replication.IsServer()))
			return REFUSE_CLOSED;

		if (LF_Systems.Refuses(LF_CivilianJob.SYSTEM, "supply run"))
			return REFUSE_CLOSED;

		LF_SupplyRunConfig config = LF_SupplyRunConfig.Get();
		string uid = LF_Utils.GetPlayerUid(user);
		if (!config || config.m_aSites.IsEmpty() || uid.IsEmpty())
			return REFUSE_CLOSED;

		string refusal = CheckLevel(uid, config);
		if (!refusal.IsEmpty())
			return refusal;

		if (vector.Distance(user.GetOrigin(), depot.GetOrigin()) > REACH_M)
		{
			LF_Debug.Warn(FEATURE, string.Format("take refused: %1 is %2 m from the depot", uid, vector.Distance(user.GetOrigin(), depot.GetOrigin())));
			return REFUSE_FAR;
		}

		if (LF_ShoulderCarry.Carried(user))
		{
			LF_Debug.Info(FEATURE, string.Format("take refused: %1 already carries a load", uid));
			return REFUSE_CARRYING;
		}

		vector transform[4];
		user.GetWorldTransform(transform);
		IEntity crate = LF_Utils.SpawnEntityPrefab(CRATE, transform[3] + transform[2] * 0.6 + "0 0.3 0");
		if (!crate)
		{
			LF_Debug.Error(FEATURE, "take refused: the crate prefab did not spawn");
			return REFUSE_CLOSED;
		}

		if (!LF_ShoulderCarry.Hoist(user, crate))
		{
			LF_Debug.Warn(FEATURE, string.Format("take refused: the hoist was refused for %1", uid));
			SCR_EntityHelper.DeleteEntityAndChildren(crate);
			return REFUSE_CARRYING;
		}

		LF_Debug.Info(FEATURE, string.Format("%1 took a supply crate", uid));
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` hands the crate in at the drop spot `drop`: from the shoulder, or from the trunk of
	//! a vehicle backed up to the spot. A lighthouse this hauler already served today refuses it and nothing moves.
	//! \param[out] paid The cash handed over, 0 on a refusal.
	//! \param[out] siteName The lighthouse's name, for the toast.
	//! \return Empty on success, else the refusal as a string key.
	static string Deliver(IEntity user, IEntity drop, out int paid, out string siteName)
	{
		paid = 0;
		siteName = string.Empty;
		if (!user || !drop || (Replication.IsRunning() && !Replication.IsServer()))
			return REFUSE_CLOSED;

		if (LF_Systems.Refuses(LF_CivilianJob.SYSTEM, "supply run"))
			return REFUSE_CLOSED;

		LF_SupplyRunConfig config = LF_SupplyRunConfig.Get();
		string uid = LF_Utils.GetPlayerUid(user);
		if (!config || uid.IsEmpty())
			return REFUSE_CLOSED;

		string refusal = CheckLevel(uid, config);
		if (!refusal.IsEmpty())
			return refusal;

		LF_SupplyRunSite site = SiteOf(config, drop);
		if (!site)
		{
			LF_Debug.Error(FEATURE, string.Format("delivery refused: the spot of %1 is no configured lighthouse's drop spot", uid));
			return REFUSE_CLOSED;
		}

		siteName = site.m_sName;
		if (vector.Distance(user.GetOrigin(), drop.GetOrigin()) > REACH_M)
		{
			LF_Debug.Warn(FEATURE, string.Format("delivery refused: %1 is %2 m from %3", uid, vector.Distance(user.GetOrigin(), drop.GetOrigin()), site.m_sId));
			return REFUSE_FAR;
		}

		int today = Today();
		if (!LF_SupplyBoard.IsOffered(config, site.m_sId, today))
		{
			LF_Debug.Info(FEATURE, string.Format("delivery refused: %1 is not on the supply board for day %2", site.m_sId, today));
			return REFUSE_NOT_TODAY;
		}

		if (IsServed(uid, site.m_sId, today))
		{
			LF_Debug.Info(FEATURE, string.Format("delivery refused: %1 already has %2's crate for day %3", site.m_sId, uid, today));
			return REFUSE_SERVED;
		}

		// The crate goes first: only a crate really removed pays.
		if (!RemoveCrate(user, drop))
		{
			LF_Debug.Info(FEATURE, string.Format("delivery refused: %1 brought no crate to %2", uid, site.m_sId));
			return REFUSE_NO_CRATE;
		}

		Served().Set(ServedKey(uid, site.m_sId), today);
		paid = site.m_iPay;
		int given = LF_MoneyUtils.AddCash(user, paid, "supply-run", "", true);
		if (given != paid)
			LF_Debug.Error(FEATURE, string.Format("supply run pay short: %1 of %2 for %3", given, paid, uid));

		if (config.m_iXp > 0)
			LF_JobLevels.AddXp(uid, config.m_sJob, config.m_iXp, "supply_run");

		LF_Debug.Info(FEATURE, string.Format("%1 delivered the crate to %2: %3", uid, site.m_sId, LF_MoneyFormat.FormatMoney(paid)));
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes one supply crate from the hauler's shoulder, else from the trunk of a vehicle at the spot.
	//! \return True when a crate was removed.
	protected static bool RemoveCrate(IEntity user, IEntity drop)
	{
		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried && LF_Utils.PrefabGuid(LF_Utils.GetPrefabName(carried)) == LF_Utils.PrefabGuid(CRATE))
		{
			LF_ShoulderCarry.Drop(user);
			SCR_EntityHelper.DeleteEntityAndChildren(carried);
			return true;
		}

		IEntity vehicle = LF_FeedFromVehicle.FindVehicle(drop);
		if (!vehicle)
		{
			LF_Debug.Info(FEATURE, "no crate on the shoulder and no vehicle within the trunk reach of the drop spot");
			return false;
		}

		if (LF_FeedFromVehicle.IsLocked(vehicle))
		{
			LF_Debug.Info(FEATURE, "the vehicle at the drop spot is locked: its trunk is closed");
			return false;
		}

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!trunk || LF_InventoryUtils.GetAmount(trunk, CRATE) < 1)
		{
			LF_Debug.Info(FEATURE, "the vehicle at the drop spot holds no supply crate");
			return false;
		}

		return LF_InventoryUtils.RemoveAmount(trunk, CRATE, 1) >= 1;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_SupplyRun's statics (LF_StaticReset finds it by reflection).
class LF_SupplyRun_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_SupplyRun";
	}

	override void Apply()
	{
		LF_SupplyRun.ResetStatics();
	}
}
