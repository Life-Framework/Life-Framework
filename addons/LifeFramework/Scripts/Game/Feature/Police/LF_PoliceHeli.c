//------------------------------------------------------------------------------------------------
//! The police helicopter's table (#5734, RF-6): which prefab the force flies and the lowest rank that
//! may draw it. The core names no vehicle; the pack overlay `LF_PoliceHeli_Everon1989.conf` of this
//! root class gives the white and navy UH-1H and the rank id "lieutenant". A later overlay replaces an
//! earlier one whole.
[BaseContainerProps(configRoot: true)]
class LF_PoliceHeliConfig
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "The helicopter prefab an officer draws at the hangar pad", params: "et")]
	ResourceName m_sPrefab;

	[Attribute("", UIWidgets.EditBox, "Id of the lowest police rank (a row of the ladder in the police config) that may draw it")]
	string m_sRankId;
}

//------------------------------------------------------------------------------------------------
//! The pure draw rule, so a test can walk every refusal without a world.
class LF_PoliceHeliRules
{
	//! \return "" when the officer may draw, else the localization key of the first refusal.
	//! The order is what the officer is told first: duty, then rank, then the license, then the single airframe.
	static string Refusal(bool onDutyPolice, int rank, int neededRank, bool holdsPilotLicence, bool helicopterOut)
	{
		if (!onDutyPolice)
			return LF_PoliceHeli.REFUSED_OFF_DUTY;

		if (neededRank < 0)
			return LF_PoliceHeli.REFUSED_NOT_ISSUED;

		if (rank < neededRank)
			return LF_PoliceHeli.REFUSED_NEEDS_RANK;

		if (!holdsPilotLicence)
			return LF_PoliceHeli.REFUSED_NEEDS_PILOT;

		if (helicopterOut)
			return LF_PoliceHeli.REFUSED_OUT;

		return "";
	}
}

//------------------------------------------------------------------------------------------------
//! The police helicopter (#5734, RF-6). At the hangar pad an officer on duty who holds the rank the pack
//! names (lieutenant on Everon) and the pilot license draws the force's one helicopter onto the pad. Both
//! are required: a lieutenant without the license is told to take the flight check, a pilot below the
//! rank is told the rank. The force has one helicopter, so a second draw is refused while it is out, and
//! it goes back to the hangar when its officer's duty ends (clock-out, death): a hull with people aboard
//! waits until they are out. Server only; the helicopter is session state, held out of the world save.
class LF_PoliceHeli
{
	static const string FEATURE = "PoliceHeli";
	static const string REFUSED_OFF_DUTY = "#LF-PoliceHeli_OffDuty";
	static const string REFUSED_NEEDS_RANK = "#LF-PoliceHeli_NeedsRank";
	static const string REFUSED_NEEDS_PILOT = "#LF-PoliceHeli_NeedsPilot";
	static const string REFUSED_OUT = "#LF-PoliceHeli_Out";
	static const string REFUSED_NOT_ISSUED = "#LF-PoliceHeli_NotIssued";
	static const string REFUSED_TOO_FAR = "#LF-PoliceHeli_TooFar";
	static const string REFUSED_PAD_BUSY = "#LF-PoliceHeli_PadBusy";
	static const string DRAWN = "#LF-PoliceHeli_Drawn";
	static const string RETURNED = "#LF-PoliceHeli_Returned";
	//! The officer must stand this close to the hangar prop.
	static const float REACH_METRES = 5; // lf-fixed: the prop's interaction radius plus slack, a geometry bound
	//! A helicopter with people aboard waits this long between looks for it to empty.
	static const int RECALL_TICK_MS = 5000; // lf-fixed: cadence of the empty-hull check, not a server tunable

	protected static ref LF_PoliceHeliConfig s_Config;
	protected static bool s_bConfigLoaded;
	protected static EntityID s_HeliId;
	protected static string s_sOwnerUid;
	protected static bool s_bRecallScheduled;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bRecallScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RecallTick);

		s_bRecallScheduled = false;
		s_Config = null;
		s_bConfigLoaded = false;
		s_HeliId = EntityID.INVALID;
		s_sOwnerUid = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Drops the loaded table so the next read loads the overlays again.
	static void Reload()
	{
		s_Config = null;
		s_bConfigLoaded = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes this prefab and rank id the table until Reload.
	static void UseConfigForTest(ResourceName prefab, string rankId)
	{
		s_Config = new LF_PoliceHeliConfig();
		s_Config.m_sPrefab = prefab;
		s_Config.m_sRankId = rankId;
		s_bConfigLoaded = true;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PoliceHeliConfig Config()
	{
		if (s_bConfigLoaded)
			return s_Config;

		s_bConfigLoaded = true;
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_PoliceHeliConfig, FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_PoliceHeliConfig overlay = LF_PoliceHeliConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay || overlay.m_sPrefab.IsEmpty() || overlay.m_sRankId.IsEmpty())
				continue;

			s_Config = overlay;
			LF_Debug.Info(FEATURE, string.Format("police helicopter: overlay %1 gave %2 for rank %3", names[i], overlay.m_sPrefab, overlay.m_sRankId));
		}

		if (!s_Config)
			LF_Debug.Warn(FEATURE, "police helicopter table is empty: nobody draws a helicopter");

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter prefab, or empty when no pack names one (the row then hides).
	static ResourceName Prefab()
	{
		LF_PoliceHeliConfig config = Config();
		if (!config)
			return ResourceName.Empty;

		return config.m_sPrefab;
	}

	//------------------------------------------------------------------------------------------------
	//! The ladder index of the rank that may draw, or -1 when the table is empty or names a rank that
	//! is not on this ladder.
	static int NeededRank()
	{
		LF_PoliceHeliConfig config = Config();
		if (!config || config.m_sRankId.IsEmpty())
			return -1;

		array<ref LF_PoliceRank> ranks = {};
		LF_PoliceConfig.Ranks(ranks);
		foreach (int index, LF_PoliceRank rank : ranks)
		{
			if (rank.m_sId == config.m_sRankId)
				return index;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter that is out, or null. A wreck is cleared away here and counts as back.
	static IEntity Current()
	{
		if (s_HeliId == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return null;

		IEntity heli = GetGame().GetWorld().FindEntityByID(s_HeliId);
		if (heli)
		{
			DamageManagerComponent damage = DamageManagerComponent.Cast(heli.FindComponent(DamageManagerComponent));
			if (damage && damage.GetState() == EDamageState.DESTROYED && !LF_Garage.HasOccupants(heli))
			{
				LF_Debug.Info(FEATURE, "the police helicopter is a wreck; it is cleared away");
				SCR_EntityHelper.DeleteEntityAndChildren(heli);
				heli = null;
			}
		}

		if (!heli)
			Forget();

		return heli;
	}

	//------------------------------------------------------------------------------------------------
	//! The officer (account id) who drew the helicopter that is out, or empty.
	static string OwnerUid()
	{
		if (!Current())
			return string.Empty;

		return s_sOwnerUid;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Forget()
	{
		s_HeliId = EntityID.INVALID;
		s_sOwnerUid = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: officer `uid` (body `officer`) draws the police helicopter onto the pad of `hangar`.
	//! \param[out] refusalKey Empty on a draw; else the localization key that says why not.
	//! \param[out] refusalArg The key's %1 (the rank the helicopter needs), or empty.
	//! \return The helicopter standing on the pad, or null when refused (logged).
	static IEntity Draw(string uid, IEntity officer, IEntity hangar, out string refusalKey, out string refusalArg)
	{
		refusalKey = string.Empty;
		refusalArg = string.Empty;
		if (!Replication.IsServer() || !officer || !hangar)
			return null;

		LF_HangarPadComponent pad = LF_Component<LF_HangarPadComponent>.Find(hangar);
		if (!pad)
		{
			LF_Debug.Error(FEATURE, "draw refused: the prop has no LF_HangarPadComponent");
			refusalKey = REFUSED_NOT_ISSUED;
			return null;
		}

		LF_PlayerAccount account;
		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();
		if (manager && !uid.IsEmpty())
			account = manager.GetAccount(uid);

		bool onDutyPolice = account && account.GetFaction() == LF_Faction.POLICE && account.IsOnDuty();
		int rank;
		if (account)
			rank = account.GetPoliceRank();

		bool outNow = Current() != null;
		int needed = NeededRank();
		string refusal = LF_PoliceHeliRules.Refusal(onDutyPolice, rank, needed, LF_FlightCheck.HoldsPilotLicence(officer, uid), outNow);
		if (!refusal.IsEmpty())
		{
			refusalKey = refusal;
			if (refusal == REFUSED_NEEDS_RANK)
				refusalArg = "#" + LF_PoliceRanks.TitleKey(needed);

			LF_Debug.Warn(FEATURE, string.Format("draw refused for %1: %2 (rank %3, needs %4, helicopter out %5)", uid, refusal, rank, needed, outNow));
			return null;
		}

		if (vector.Distance(officer.GetOrigin(), hangar.GetOrigin()) > REACH_METRES)
		{
			refusalKey = REFUSED_TOO_FAR;
			LF_Debug.Warn(FEATURE, string.Format("draw refused for %1: %2 m from the hangar", uid, vector.Distance(officer.GetOrigin(), hangar.GetOrigin())));
			return null;
		}

		vector origin;
		vector angles;
		if (!LF_VehicleSpawnPointComponent.FindFreePad(pad.GetLotId(), origin, angles))
		{
			refusalKey = REFUSED_PAD_BUSY;
			LF_Debug.Warn(FEATURE, string.Format("draw refused for %1: the pad at %2 is not clear", uid, pad.GetLotId()));
			return null;
		}

		ResourceName prefab = Prefab();
		IEntity spawned = LF_Utils.SpawnEntityPrefab(prefab, origin, angles);
		if (!spawned)
		{
			LF_Debug.Error(FEATURE, string.Format("draw failed: %1 did not spawn", prefab));
			refusalKey = REFUSED_NOT_ISSUED;
			return null;
		}

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(spawned);
		if (vehicleLock)
		{
			// A service helicopter opens for an officer on duty only; it stands open for the one who drew it.
			vehicleLock.SetServiceVehicle(true);
			vehicleLock.SetLocked(false);
		}
		else
			LF_Debug.Warn(FEATURE, string.Format("%1 has no LF_VehicleLockComponent: the drawn helicopter is not a service vehicle", prefab));

		LF_VehicleWorldSave.Hold(spawned);
		s_HeliId = spawned.GetID();
		s_sOwnerUid = uid;
		LF_Debug.Info(FEATURE, string.Format("%1 (rank %2) drew the police helicopter %3 onto the pad at %4", uid, rank, prefab, origin));
		return spawned;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the hangar row: draws and tells the officer in a toast.
	static void DrawAndNotify(IEntity officer, IEntity hangar)
	{
		string uid = LF_PoliceRanks.ResolveUid(officer);
		if (uid.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "draw refused: player has no account id");
			return;
		}

		string refusalKey;
		string refusalArg;
		IEntity heli = Draw(uid, officer, hangar, refusalKey, refusalArg);
		if (!GetGame().GetPlayerManager())
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(officer);
		if (playerId <= 0)
			return;

		if (heli)
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", DRAWN, 4.0, LF_ENotificationType.INFO);
		else
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", refusalKey, 4.0, LF_ENotificationType.WARNING, refusalArg);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `uid`'s duty ended. The helicopter they drew goes back to the hangar (is deleted) at once
	//! when empty, else as soon as everyone is out.
	//! \return True when the helicopter is gone, or was never this officer's.
	static bool OnDutyEnded(string uid)
	{
		if (!Replication.IsServer() || uid.IsEmpty() || s_sOwnerUid != uid || !Current())
			return true;

		return Recall();
	}

	//------------------------------------------------------------------------------------------------
	//! Deletes the helicopter when nobody sits in it; otherwise looks again every RECALL_TICK_MS.
	protected static bool Recall()
	{
		IEntity heli = Current();
		if (!heli)
			return true;

		if (LF_Garage.HasOccupants(heli))
		{
			LF_Debug.Info(FEATURE, string.Format("%1's duty ended with people aboard the police helicopter: it goes back when they are out", s_sOwnerUid));
			if (!s_bRecallScheduled && GetGame() && GetGame().GetCallqueue())
			{
				s_bRecallScheduled = true;
				GetGame().GetCallqueue().CallLater(RecallTick, RECALL_TICK_MS, true);
			}

			return false;
		}

		LF_Debug.Info(FEATURE, string.Format("%1's duty ended: the police helicopter went back to the hangar", s_sOwnerUid));
		SCR_EntityHelper.DeleteEntityAndChildren(heli);
		Forget();
		StopRecallTick();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RecallTick()
	{
		if (!Current() || Recall())
			StopRecallTick();
	}

	//------------------------------------------------------------------------------------------------
	protected static void StopRecallTick()
	{
		if (s_bRecallScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RecallTick);

		s_bRecallScheduled = false;
	}
}

//------------------------------------------------------------------------------------------------
//! The hangar row (#5734): "Draw the police helicopter". Sits on the hangar prop beside the civil rows.
//! Shown to police on duty only; a rank below the helicopter's greys it with the rank named. The server
//! (`LF_PoliceHeli.Draw`) re-checks everything, the pilot license included, and the reason comes back as a toast.
class LF_PoliceHeliDrawAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police") || !GetOwner() || !LF_Component<LF_HangarPadComponent>.Find(GetOwner()))
			return false;

		if (!LF_AccountStateBits.IsOnDutyPolice(LF_AccountReplication.GetState(user)))
			return false;

		return !LF_PoliceHeli.Prefab().IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		int needed = LF_PoliceHeli.NeededRank();
		int rank = LF_AccountStateBits.GetPoliceRank(LF_AccountReplication.GetState(user));
		if (needed >= 0 && rank < needed)
		{
			SetCannotPerformReason(LF_Terms.Text(LF_PoliceHeli.REFUSED_NEEDS_RANK, WidgetManager.Translate("#" + LF_PoliceRanks.TitleKey(needed))));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PoliceHeliDrawAction"))
			return;

		if (!Replication.IsServer())
			return;

		LF_PoliceHeli.DrawAndNotify(pUserEntity, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = LF_Terms.Text("#LF-PoliceHeli_RowDraw");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The helicopter goes back when its officer's duty ends. Both entry points, as in LF_UnitStatus: a
//! static call inside the base class binds to the base method, so OnDutyChanged does not reach the
//! OnDutyChangedAt override.
modded class LF_PoliceRanks
{
	override static void OnDutyChanged(LF_PlayerAccount account, bool nowOnDuty)
	{
		super.OnDutyChanged(account, nowOnDuty);
		if (!nowOnDuty && account)
			LF_PoliceHeli.OnDutyEnded(account.GetPersistentId());
	}

	override static void OnDutyChangedAt(LF_PlayerAccount account, bool nowOnDuty, int nowMs)
	{
		super.OnDutyChangedAt(account, nowOnDuty, nowMs);
		if (!nowOnDuty && account)
			LF_PoliceHeli.OnDutyEnded(account.GetPersistentId());
	}
}

//------------------------------------------------------------------------------------------------
class LF_PoliceHeliStaticReset : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PoliceHeli";
	}

	override void Apply()
	{
		LF_PoliceHeli.ResetStatics();
	}
}
