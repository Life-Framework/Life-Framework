//------------------------------------------------------------------------------------------------
//! LF_OrgInactivity.c: the gang inactivity lapse (#5683, turf chapter #5645, D17). Every gang keeps the
//! last real time (unix seconds) a member was connected. A server sweep restarts that clock for every
//! gang with a member online; a gang whose clock is LAPSE_DAYS old or older loses every turf pole it
//! holds and every hideout it leases (base and captured). Six quiet days keep everything; a gang that
//! logs in once in the week starts the count again. The lapse is told with a toast to the first members
//! back online (the counts wait in the gang's row until then) and with LF_OnOrgInactivityLapsed.
//! The clocks and the waiting notices are the "org_inactivity" save section (LF_OrgInactivitySavePayload).
//! Times are ints compared as ints: never Math.Max/Min on unix seconds (AGENTS.md, #2787).

//------------------------------------------------------------------------------------------------
//! One gang's inactivity clock, as kept and as saved.
class LF_OrgInactivityRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sOrgId;
	//! Unix seconds a member of the gang was last seen connected.
	int m_iLastSeen;
	//! Poles and leases a lapse took that no member was told of yet; 0 and 0 = no notice waiting.
	int m_iLapsedPoles;
	int m_iLapsedLeases;

	//------------------------------------------------------------------------------------------------
	static LF_OrgInactivityRow Create(string orgId, int lastSeen, int lapsedPoles = 0, int lapsedLeases = 0)
	{
		LF_OrgInactivityRow row = new LF_OrgInactivityRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sOrgId = orgId;
		row.m_iLastSeen = lastSeen;
		row.m_iLapsedPoles = lapsedPoles;
		row.m_iLapsedLeases = lapsedLeases;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	bool HasNotice()
	{
		return m_iLapsedPoles > 0 || m_iLapsedLeases > 0;
	}
}

//------------------------------------------------------------------------------------------------
class LF_OrgInactivity
{
	static const string FEATURE = "OrgInactivity";
	static const int LAPSE_DAYS = 7;	// lf-fixed: D17, poles and leases go after 7 days with no member online
	static const int DAY_SECONDS = 86400;	// lf-fixed: seconds in a day
	static const int LAPSE_SECONDS = 604800;	// lf-fixed: LAPSE_DAYS * DAY_SECONDS
	//! A server that was down let no member connect: after a load every gang has at least this long
	//! before it can lapse, instead of lapsing before anyone could join.
	static const int LOAD_GRACE_SECONDS = 86400;	// lf-fixed: one day of grace after downtime
	//! Short enough that a member who logs in for a minute or two is seen.
	static const int SWEEP_MS = 60000;	// lf-fixed: sweep period, not a balance knob
	//! LF_Hideout.Release reason (LF_OnHideoutReleased.m_sReason) of a lease lost to the lapse.
	static const string REASON = "inactive";
	static const string TITLE = "#LF-OrgInactivity_Title";
	static const string KEY_LAPSED = "#LF-OrgInactivity_Lapsed";
	static const float NOTICE_SECONDS = 12.0;	// lf-fixed: a lapse notice stays long enough to read once

	protected static ref map<string, ref LF_OrgInactivityRow> s_mRows;
	protected static bool s_bScheduled;
	protected static int s_iNoticesTold;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		Stop();
		ClearState();
	}

	//------------------------------------------------------------------------------------------------
	//! Forgets every clock but keeps the sweep running (tests).
	static void ClearState()
	{
		s_mRows = null;
		s_iNoticesTold = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: starts the sweep (idempotent); the game mode calls it.
	static void Start()
	{
		if (s_bScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(Tick, SWEEP_MS, true);
		LF_Debug.Info(FEATURE, string.Format("inactivity sweep every %1 ms, lapse at %2 days", SWEEP_MS, LAPSE_DAYS));
	}

	//------------------------------------------------------------------------------------------------
	protected static void Stop()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bScheduled = false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		Sweep(System.GetUnixTime(), null);
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_OrgInactivityRow> Rows()
	{
		if (!s_mRows)
			s_mRows = new map<string, ref LF_OrgInactivityRow>();

		return s_mRows;
	}

	//------------------------------------------------------------------------------------------------
	//! Unix seconds a member of the gang was last seen; 0 when the gang has no clock yet.
	static int LastSeenOf(string orgId)
	{
		if (!s_mRows)
			return 0;

		LF_OrgInactivityRow row = s_mRows.Get(orgId);
		if (!row)
			return 0;

		return row.m_iLastSeen;
	}

	//------------------------------------------------------------------------------------------------
	//! Sets a gang's clock (server): the seam tests use. False for an unknown gang or a bad time.
	static bool SetLastSeen(string orgId, int lastSeen)
	{
		if (!Replication.IsServer() || orgId.IsEmpty() || lastSeen <= 0 || !LF_OrganizationManager.Get(orgId))
			return false;

		LF_OrgInactivityRow row = Rows().Get(orgId);
		if (!row)
		{
			Rows().Set(orgId, LF_OrgInactivityRow.Create(orgId, lastSeen));
			return true;
		}

		row.m_iLastSeen = lastSeen;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the gang has a lapse notice no member was told of yet.
	static bool HasNotice(string orgId)
	{
		if (!s_mRows)
			return false;

		LF_OrgInactivityRow row = s_mRows.Get(orgId);
		return row && row.HasNotice();
	}

	//------------------------------------------------------------------------------------------------
	//! Lapse notices delivered to online members since the reset.
	static int NoticesTold()
	{
		return s_iNoticesTold;
	}

	//------------------------------------------------------------------------------------------------
	//! True when `lastSeen` is LAPSE_DAYS or more before `now`; int arithmetic only.
	static bool IsLapsed(int lastSeen, int now)
	{
		if (lastSeen <= 0 || now <= 0)
			return false;

		return now - lastSeen >= LAPSE_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass at unix second `now`. A gang with a member in `online` restarts its clock (and
	//! hears any waiting notice); a gang with no clock starts one at `now`; a gang whose clock is
	//! LAPSE_DAYS old or older loses its poles and its hideout leases. A clock of a gang no longer on
	//! the register is dropped.
	//! \param online Character ids counted as connected; null reads the connected players.
	//! \return How many gangs lapsed on this pass (gangs with nothing to lose are not counted).
	static int Sweep(int now, array<string> online)
	{
		if (!Replication.IsServer() || now <= 0)
			return 0;

		array<string> connected = online;
		ref array<string> read;
		if (!connected)
		{
			read = new array<string>();
			CollectOnline(read);
			connected = read;
		}

		array<string> orgIds = {};
		LF_OrganizationManager.LF_OrgInactivityIds(orgIds);

		// Drop the clocks of gangs no longer on the register.
		array<string> gone = {};
		foreach (string rowId, LF_OrgInactivityRow kept : Rows())
		{
			if (!orgIds.Contains(rowId))
				gone.Insert(rowId);
		}

		foreach (string goneId : gone)
			Rows().Remove(goneId);

		int lapsedGangs;
		foreach (string orgId : orgIds)
		{
			LF_Organization org = LF_OrganizationManager.Get(orgId);
			if (!org)
				continue;

			LF_OrgInactivityRow row = Rows().Get(orgId);
			if (!row)
			{
				row = LF_OrgInactivityRow.Create(orgId, now);
				Rows().Set(orgId, row);
			}

			if (AnyMemberOnline(org, connected))
			{
				row.m_iLastSeen = now;
				if (row.HasNotice())
					Tell(org, row);

				continue;
			}

			if (!IsLapsed(row.m_iLastSeen, now))
				continue;

			if (Lapse(org, row, now))
				lapsedGangs++;
		}

		return lapsedGangs;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes every pole and hideout lease of a gang whose clock ran out. The counts wait in the row for
	//! the first member back online. \return True when the gang lost anything.
	protected static bool Lapse(notnull LF_Organization org, notnull LF_OrgInactivityRow row, int now)
	{
		string orgId = org.GetId();
		int days = (now - row.m_iLastSeen) / DAY_SECONDS;
		int poles = DropPoles(orgId);
		int leases = DropLeases(orgId, days);
		if (poles <= 0 && leases <= 0)
			return false;

		row.m_iLapsedPoles = row.m_iLapsedPoles + poles;
		row.m_iLapsedLeases = row.m_iLapsedLeases + leases;
		LF_Debug.Info(FEATURE, string.Format("gang %1 lapsed after %2 days with no member online: %3 pole(s), %4 hideout lease(s) lost", orgId, days, poles, leases));
		LF_EventBus.Publish(LF_OnOrgInactivityLapsed.Create(orgId, days, poles, leases));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Leaves every pole the gang holds unheld. \return Poles dropped.
	protected static int DropPoles(string orgId)
	{
		array<string> poleIds = {};
		array<string> holders = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, holders, holdSeconds);
		int dropped;
		foreach (int i, string poleId : poleIds)
		{
			if (holders[i] != orgId)
				continue;

			LF_SiteHoldState state = LF_TurfPoles.StateOf(poleId);
			if (!state)
				continue;

			state.m_sHolderOrgId = "";
			state.m_fHoldSeconds = 0;
			state.m_fHoldPoints = 0;
			dropped++;
			LF_Debug.Info(FEATURE, string.Format("turf pole %1 unheld: gang %2 inactive", poleId, orgId));
		}

		return dropped;
	}

	//------------------------------------------------------------------------------------------------
	//! Releases every hideout the gang leases, base and captured. A server that switched hideouts off
	//! keeps its leases as saved (#1075). \return Leases released.
	protected static int DropLeases(string orgId, int days)
	{
		if (!LF_Systems.IsEnabled(LF_Hideout.SYSTEM))
			return 0;

		array<string> sites = LF_Hideout.SitesOf(orgId);
		if (!sites)
			return 0;

		int released;
		foreach (string hideoutId : sites)
		{
			if (LF_Hideout.Release(hideoutId, string.Format("%1 %2 days", REASON, days)))
				released++;
		}

		return released;
	}

	//------------------------------------------------------------------------------------------------
	//! Toasts the waiting lapse notice to every online member, then clears it.
	protected static void Tell(notnull LF_Organization org, notnull LF_OrgInactivityRow row)
	{
		string sep = LF_JobPayParts.PACKED_SEP;
		string arg = LF_JobPayParts.PACKED_MARK + LAPSE_DAYS.ToString() + sep + row.m_iLapsedPoles.ToString() + sep + row.m_iLapsedLeases.ToString() + sep;
		int told;
		if (GetGame() && GetGame().GetPlayerManager())
		{
			PlayerManager players = GetGame().GetPlayerManager();
			array<int> playerIds = {};
			players.GetPlayers(playerIds);
			foreach (int playerId : playerIds)
			{
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(players.GetPlayerControlledEntity(playerId));
				if (!character || !org.IsMember(LF_Hideout.CharacterIdOf(character)))
					continue;

				LF_NotificationManagerComponent.NotifyPlayer(playerId, TITLE, KEY_LAPSED, NOTICE_SECONDS, LF_ENotificationType.WARNING, arg);
				character.LF_RefreshOrganizationLedger();
				told++;
			}
		}

		LF_Debug.Info(FEATURE, string.Format("gang %1 told of its lapse (%2 pole(s), %3 lease(s)) members=%4", org.GetId(), row.m_iLapsedPoles, row.m_iLapsedLeases, told));
		row.m_iLapsedPoles = 0;
		row.m_iLapsedLeases = 0;
		s_iNoticesTold++;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AnyMemberOnline(notnull LF_Organization org, notnull array<string> online)
	{
		foreach (string characterId : online)
		{
			if (!characterId.IsEmpty() && org.IsMember(characterId))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the active character id of every connected player.
	protected static void CollectOnline(notnull array<string> online)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		PlayerManager players = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			string characterId = LF_Hideout.CharacterIdOf(players.GetPlayerControlledEntity(playerId));
			if (!characterId.IsEmpty())
				online.Insert(characterId);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every clock as save rows.
	static array<ref LF_OrgInactivityRow> ExportRows()
	{
		array<ref LF_OrgInactivityRow> rows = new array<ref LF_OrgInactivityRow>();
		if (!s_mRows)
			return rows;

		foreach (string orgId, LF_OrgInactivityRow row : s_mRows)
		{
			if (row)
				rows.Insert(LF_OrgInactivityRow.Create(orgId, row.m_iLastSeen, row.m_iLapsedPoles, row.m_iLapsedLeases));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces every clock with the saved rows (a second load ends in the same state). A row with no
	//! gang, a gang twice or (checked) a gang no longer on the register is dropped with an Error. A clock
	//! already at the limit at `now` (the server was down) is set back so the gang has
	//! LOAD_GRACE_SECONDS more. \return Rows applied.
	static int ApplyAll(notnull array<ref LF_OrgInactivityRow> rows, int now, bool checkOrganizations)
	{
		s_mRows = new map<string, ref LF_OrgInactivityRow>();
		foreach (LF_OrgInactivityRow row : rows)
		{
			if (!row || row.m_sOrgId.IsEmpty() || row.m_iLastSeen <= 0)
			{
				LF_Debug.Error(FEATURE, "saved inactivity clock dropped: empty gang id or time");
				continue;
			}

			if (s_mRows.Contains(row.m_sOrgId))
			{
				LF_Debug.Error(FEATURE, string.Format("saved inactivity clock dropped: gang=%1 saved twice", row.m_sOrgId));
				continue;
			}

			if (checkOrganizations && !LF_OrganizationManager.Get(row.m_sOrgId))
			{
				LF_Debug.Error(FEATURE, string.Format("saved inactivity clock dropped: gang=%1 no longer exists", row.m_sOrgId));
				continue;
			}

			// Every gang has at least LOAD_GRACE_SECONDS after a load, also one that was close to the
			// limit when the server went down (MaxInt: unix seconds are past float precision).
			int lastSeen = row.m_iLastSeen;
			if (now > 0)
				lastSeen = LF_Utils.MaxInt(lastSeen, now - LAPSE_SECONDS + LOAD_GRACE_SECONDS);

			int poles = LF_Utils.MaxInt(row.m_iLapsedPoles, 0);
			int leases = LF_Utils.MaxInt(row.m_iLapsedLeases, 0);
			s_mRows.Set(row.m_sOrgId, LF_OrgInactivityRow.Create(row.m_sOrgId, lastSeen, poles, leases));
		}

		LF_Debug.Info(FEATURE, string.Format("restored %1 of %2 gang inactivity clock(s)", s_mRows.Count(), rows.Count()));
		return s_mRows.Count();
	}
}

//------------------------------------------------------------------------------------------------
//! The register's gang ids, for the inactivity sweep.
modded class LF_OrganizationManager
{
	//------------------------------------------------------------------------------------------------
	static void LF_OrgInactivityIds(notnull array<string> ids)
	{
		if (!s_Instance)
			return;

		foreach (string orgId, LF_Organization org : s_Instance.m_mOrganizations)
		{
			if (org)
				ids.Insert(orgId);
		}
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_OrgInactivity's statics (LF_StaticReset finds it by reflection).
class LF_OrgInactivity_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_OrgInactivity";
	}

	override void Apply()
	{
		LF_OrgInactivity.ResetStatics();
	}
}
