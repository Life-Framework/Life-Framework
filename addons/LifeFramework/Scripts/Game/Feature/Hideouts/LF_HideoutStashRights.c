//------------------------------------------------------------------------------------------------
//! Members' stash per hideout (#5296, HO-3). Each leased hideout has its own stash, saved under its own
//! key (`hideout:<hideout id>`, LF_PersistentStorageComponent), so two hideouts of one gang and the
//! hideouts of two gangs never share contents. Who opens it: LF_Hideout.AllowsStash (a member of the
//! holding organization whose rank has USE_STASH; a prospect is refused with the prospect words, #4546).
//! When a lease ends (given up, lapsed, captured away, organization emptied) the stash of that hideout is
//! emptied and the count of lost items is logged, so the next holder starts empty.
class LF_HideoutStashRights
{
	static const string FEATURE = "Hideout";

	protected static ref LF_HideoutStashReleaseListener s_Listener;
	protected static int s_iLastLost = -1;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_Listener)
			LF_EventBus.Unsubscribe(LF_OnHideoutLeaseChanged, s_Listener);

		s_Listener = null;
		s_iLastLost = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: empty a hideout's stash when its lease ends. Idempotent, also after a bus reset.
	static bool Install()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Listener)
			s_Listener = new LF_HideoutStashReleaseListener();

		if (LF_EventBus.IsSubscribed(LF_OnHideoutLeaseChanged, s_Listener))
			return true;

		return LF_EventBus.Subscribe(LF_OnHideoutLeaseChanged, s_Listener);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether the character opens this hideout's stash (membership, rank right, not a prospect).
	static bool Opens(string characterId, string hideoutId)
	{
		return LF_Hideout.AllowsStash(characterId, hideoutId, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Adds every placed stash of the hideout to result (server only).
	static void StashesOf(string hideoutId, notnull array<IEntity> result)
	{
		if (hideoutId.IsEmpty())
			return;

		array<IEntity> placed = {};
		LF_PersistentStorageComponent.GetPlaced(placed);
		foreach (IEntity entity : placed)
		{
			LF_HideoutStashStorageManagerComponent stash = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(entity);
			if (stash && stash.GetHideoutId() == hideoutId)
				result.Insert(entity);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: empties every stash of the hideout and stores the empty contents, so a restart does not
	//! bring them back. Logs how many items were lost.
	//! \return The number of items lost (nested items count), or -1 when not the server.
	static int EmptyFor(string hideoutId, string organizationId, string reason)
	{
		if (!Replication.IsServer())
			return -1;

		array<IEntity> stashes = {};
		StashesOf(hideoutId, stashes);
		int lost;
		foreach (IEntity stash : stashes)
		{
			LF_PersistentStorageComponent persistent = LF_Component<LF_PersistentStorageComponent>.Find(stash);
			string key = hideoutId;
			if (persistent)
				key = persistent.GetStorageKey();

			LF_StorageSnapshotRecord before = LF_StorageSnapshot.Capture(key, LF_PersistentStorageComponent.SLOT_PLACED, stash);
			if (before)
				lost += before.m_aItems.Count();

			LF_StorageSnapshot.Apply(stash, LF_StorageSnapshotRecord.Create(key, LF_PersistentStorageComponent.SLOT_PLACED));
			if (persistent)
				persistent.Capture();
		}

		s_iLastLost = lost;
		LF_Debug.Info(FEATURE, string.Format("stash emptied hideout=%1 org=%2 stashes=%3 lost=%4 reason=%5", hideoutId, organizationId, stashes.Count(), lost, reason));
		return lost;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Items lost at the last emptied lease, or -1 when none was emptied since the reset.
	static int LastLost()
	{
		return s_iLastLost;
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber: a lost lease empties that hideout's stash. A new lease changes nothing.
class LF_HideoutStashReleaseListener : LF_EventSubscriber
{
	override string GetName()
	{
		return "HideoutStashRelease";
	}

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnHideoutLeaseChanged changed = LF_OnHideoutLeaseChanged.Cast(busEvent);
		if (!changed)
			return false;

		// A gained lease has nothing to empty. True: the bus logs a false return as an error (SCRIPT (E)).
		if (changed.m_bLeased)
			return true;

		LF_HideoutStashRights.EmptyFor(changed.m_sHideoutId, changed.m_sOrgId, "lease ended");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! Installs the stash listener at game start without editing LF_GameModeRoleplay.c.
modded class LF_GameModeRoleplay
{
	protected override void OnGameStart()
	{
		super.OnGameStart();
		if (Replication.IsServer())
			LF_HideoutStashRights.Install();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutStashRights's statics (LF_StaticReset finds it by reflection).
class LF_HideoutStashRights_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutStashRights";
	}

	override void Apply()
	{
		LF_HideoutStashRights.ResetStatics();
	}
}
