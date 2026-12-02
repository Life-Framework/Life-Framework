//------------------------------------------------------------------------------------------------
//! Harness verb `hnight <fund|unprospect|give|count|take|state> [...]` (#5320, HO-17, proof `hideout-night`):
//! the stand-ins the two-client still barn night needs where a real step is slow or sits in a screen.
//!   fund <n>      the caller's gang takes n into its fund (the gang's takings; a deposit at the ledger
//!                 is the real route and not what this proof tests)
//!   unprospect    ends the caller's 48 hours as a prospect (LF_OrgProspect.Clear), the wait the proof
//!                 cannot sit out
//!   give <prefab> [n]  n (default 1) of a prefab into the caller's inventory (the pack's dried leaves for the
//!                 press: the core names no pack resource, the proof passes the path)
//!   count <prefab>  how many of the prefab the caller carries
//!   take          the first apple out of the owned stash into the caller's inventory, the move the
//!                 inventory screen asks of the server
//!   held          one line: how many sites the caller's gang holds, its fund, and each site as
//!                 `<id>:perk<NAME>:cap<n>` (the perk and the stash size, #5261 second hideout)
//!   state         one line: org, fund, holder, rent paid time and unpaid days, prospect, stash count,
//!                 and the apples carried (server data)
//! Everything the proof is about (the lease at the board, the stash right, the press perk, the save)
//! goes through the real actions and rules. Server side, behind the harness gate.
//------------------------------------------------------------------------------------------------
class LF_HideoutNightHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "hnight";
	static const string HIDEOUT = "still_barn";
	static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";

	//------------------------------------------------------------------------------------------------
	protected static IEntity StashEntity()
	{
		return LF_HideoutStashStorageManagerComponent.FindOwnedStash();
	}

	//------------------------------------------------------------------------------------------------
	protected static int StashCount()
	{
		IEntity stash = StashEntity();
		if (!stash)
			return -1;

		BaseInventoryStorageComponent storage = LF_Component<LF_HideoutStashStorageComponent>.Find(stash);
		if (!storage)
			return -1;

		array<IEntity> items = {};
		storage.GetAll(items, false);
		return items.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static int Carried(IEntity character, ResourceName prefab)
	{
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(character);
		if (!manager)
			return 0;

		return LF_InventoryUtils.FindItemsByPrefab(manager, prefab).Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: run one action for the character; "ok <detail>" or "error <reason>".
	static string Run(IEntity character, string action, string word, int amount)
	{
		string characterId = LF_Hideout.CharacterIdOf(character);
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);

		if (action == "state")
		{
			string orgId = "none";
			int fund = -1;
			int prospect = 0;
			if (org)
			{
				orgId = org.GetId();
				fund = org.GetFund();
				if (LF_OrgProspect.IsProspect(org, characterId))
					prospect = 1;
			}

			string holder = LF_Hideout.GetOwner(HIDEOUT);
			if (holder.IsEmpty())
				holder = "none";

			int paid = 0;
			int unpaid = 0;
			LF_HideoutRentState rent = LF_HideoutRent.Find(HIDEOUT);
			if (rent)
			{
				paid = rent.m_iPaidUntil;
				unpaid = rent.m_iUnpaidDays;
			}

			return string.Format("ok org=%1 fund=%2 holder=%3 paid=%4 unpaid=%5 prospect=%6 stash=%7 apples=%8", orgId, fund, holder, paid, unpaid, prospect, StashCount(), Carried(character, APPLE));
		}

		if (action == "held")
		{
			// Every site the caller's gang holds: id, perk number, stash capacity. The second hideout proof
			// (`hideout-two`, #5261) reads it after each lease and after the restart.
			if (!org)
				return "error no_gang";

			string sites = "";
			array<string> held = LF_HideoutRegistry.SitesOf(org.GetId());
			foreach (string siteId : held)
			{
				sites += string.Format(" %1:perk%2:cap%3", siteId, typename.EnumToString(LF_EHideoutPerk, LF_HideoutRegistry.PerkOf(siteId)), LF_HideoutStashSize.CapacityOf(siteId));
			}

			return string.Format("ok n=%1 fund=%2 perkbig=%3%4", held.Count(), org.GetFund(), LF_HideoutRegistry.HasPerk(org.GetId(), LF_EHideoutPerk.BIG_STASH), sites);
		}

		if (action == "fund")
		{
			int takings = word.ToInt();
			if (!org || takings <= 0)
				return "error no_gang_or_bad_amount";

			org.SetFund(org.GetFund() + takings);
			LF_Debug.Info(FEATURE, string.Format("hnight fund %1 given to %2 (fund now %3)", takings, org.GetId(), org.GetFund()));
			return "ok fund=" + org.GetFund();
		}

		if (action == "unprospect")
		{
			if (!org)
				return "error no_gang";

			LF_OrgProspect.Clear(characterId, "harness");
			LF_Debug.Info(FEATURE, string.Format("hnight prospect ended for %1", characterId));
			return "ok prospect=0";
		}

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(character);
		if (!manager)
			return "error no_inventory";

		if (action == "give" || action == "count")
		{
			if (word.IsEmpty())
				return "error need_prefab";

			if (action == "count")
				return "ok count=" + Carried(character, word);

			int want = amount;
			if (want <= 0)
				want = 1;

			int added = LF_InventoryUtils.AddAmount(manager, word, want);
			return "ok given=" + added;
		}

		if (action == "take")
		{
			IEntity stash = StashEntity();
			if (!stash)
				return "error no_stash";

			BaseInventoryStorageComponent storage = LF_Component<LF_HideoutStashStorageComponent>.Find(stash);
			if (!storage)
				return "error no_stash";

			LF_HideoutStashStorageManagerComponent stashManager = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(stash);
			if (!stashManager)
				return "error no_stash";

			array<IEntity> apples = LF_InventoryUtils.FindItemsByPrefab(stashManager, APPLE);
			if (apples.IsEmpty())
				return "ok took=0 stash=" + StashCount();

			IEntity apple = apples[0];

			BaseInventoryStorageComponent target = manager.FindStorageForItem(apple, EStoragePurpose.PURPOSE_DEPOSIT);
			if (!target)
				return "error no_room";

			if (manager.TryMoveItemToStorage(apple, target))
				return "ok took=1 stash=" + StashCount();

			return "ok took=0 stash=" + StashCount();
		}

		return "error unknown_action";
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_HideoutNightHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessHideoutNight(cmd.Id, cmd.Arg1, cmd.Arg2, cmd.Arg3.ToInt());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessHideoutNight(int commandId, string action, string word, int amount)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessHideoutNight(commandId, action, word, amount, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessHideoutNight, commandId, action, word, amount);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessHideoutNight(int commandId, string action, string word, int amount)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "hnight");
		LF_ApplyHarnessHideoutNight(commandId, action, word, amount, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessHideoutNight(int commandId, string action, string word, int amount, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_HideoutNightHarness.Run(this, action, word, amount);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}
