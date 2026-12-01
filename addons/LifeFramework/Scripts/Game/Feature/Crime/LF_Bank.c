//------------------------------------------------------------------------------------------------
//! Bank vault robbery. A configured vault calls LF_Breach.Arm, then puts MoneyStack
//! cash into bags. The haul is physical cash. LF_BankAccount is never deposited
//! and never withdrawn here; the ATM stays the only cash-to-account boundary.
//!
//! GATES. Civilian-only, minimum police on duty, and cooldown use the same
//! comparisons as LF_RobAction. The server config chooses the bag count and the
//! cash in each bag. There is no client request for a larger haul.
//!
//! ON OPEN. Fuse 0 spawns the bags before Rob returns. A positive fuse waits
//! until Advance opens the lock. A second Rob inside the cooldown spawns nothing.
//! When the cooldown has elapsed and the lock can be armed again, the vault refills.
//!
//! BAGS. A spawned bag starts on the ground. CarryBag marks it in hand. DropBag
//! puts it back. The cash stays on the bag either way. Export / Apply restore
//! that ground loot and do not write a bank balance.
//------------------------------------------------------------------------------------------------
class LF_BankBagRecord : Managed
{
	string m_sBagId;
	int m_iCash;
	bool m_bOnGround;
}

//------------------------------------------------------------------------------------------------
class LF_BankRecord : Managed
{
	static const int VERSION = 1;

	string m_sVaultId;
	ref array<ref LF_BankBagRecord> m_aBags;

	//------------------------------------------------------------------------------------------------
	static LF_BankRecord Create(string vaultId)
	{
		LF_BankRecord record();
		record.m_sVaultId = vaultId;
		record.m_aBags = new array<ref LF_BankBagRecord>();
		return record;
	}

	//------------------------------------------------------------------------------------------------
	bool IsValidFor(string vaultId)
	{
		if (m_sVaultId.IsEmpty() || vaultId.IsEmpty())
			return false;

		return m_sVaultId == vaultId;
	}
}

//------------------------------------------------------------------------------------------------
class LF_BankBagState : Managed
{
	string m_sBagId;
	int m_iCash;
	bool m_bOnGround;
	string m_sCarrierUid;
}

//------------------------------------------------------------------------------------------------
class LF_BankVaultState : Managed
{
	string m_sVaultId;
	int m_iBagCount;
	int m_iCashPerBag;
	float m_fCooldownSeconds;
	int m_iMinPolice;
	string m_sTools;
	float m_fJamChance;
	//! Seconds the drill must run, held at the door, before the vault opens (LF_VaultDrill).
	float m_fDrillSeconds = LF_VaultDrill.DEFAULT_SECONDS;
	bool m_bSpawnPending;
	//! Heist (#274, #275): what the open target leaves lying. Empty keeps the bank pattern.
	string m_sLootKind;
	string m_sOffence;
	string m_sLoot;
	//! Kits left in stock (armory, #275). Negative means unlimited.
	int m_iStock = -1;
	int m_iStockMax;
	float m_fRefillSeconds;
	float m_fRefillAdvanced;
	float m_fRefillSampledAt;
	string m_sLooterUid;
	vector m_vLooterAt;
	ref array<EntityID> m_aLooseBags = {};
	bool m_bCooldownRunning;
	float m_fAdvancedSeconds;
	float m_fSampledAt;
	ref array<ref LF_BankBagState> m_aBags;
}

//------------------------------------------------------------------------------------------------
class LF_Bank
{
	//! LF_Places kind of a placed vault or heist target (LF_BankVaultComponent); the id is the vault id.
	static const string PLACE_KIND = "BankVault";
	//! LF_Places kind of a vault's hand-carry money bag (LF_PlaceComponent); the id is the vault id.
	static const string BAG_PLACE_KIND = "BankBag";

	//! The prefab slot (#964) of the vault's hand-carry money bag.
	static const string SLOT_BAG = "money_bag";

	//! The money bag prefab (slot "money_bag"), or empty when no usable prefab resolves (logged).
	static ResourceName BagPrefab()
	{
		return LF_PrefabSlots.Get(SLOT_BAG);
	}

	static const ResourceName DOOR_PREFAB = "{99D61E9EDBDF3CC8}Prefabs/Structures/BuildingParts/Doors/EL_Door_Base.et";
	static const ResourceName SHELL_PREFAB = "{D1859197E1AB4E8A}Prefabs/Structures/Services/EL_Bank.et";
	static const ResourceName CRATE_MESH = "{55991E1823C60AB3}Assets/Props/Crates/Crate_01.xob";
	static const ResourceName DRILL_PREFAB = "{4FF102B4CE9B0ED3}Prefabs/Items/Fence/LF_Drill.et";
	//! How far to the robber's right a left drill rests (metres): the bench drill's base is about 0.8 m long.
	static const float TOOL_REST_SIDE = 1.0;
	static const string TOOL_DRILL = "drill";
	static const string TOOL_CHARGE = "charge";
	static const ResourceName KEYCARD_PREFAB = "{F341AA386FA695E4}Prefabs/Items/Fence/LF_Keycard.et";
	static const string TOOL_KEYCARD = "keycard";

	protected static ref map<string, ref LF_BankVaultState> s_mVaults;
	//! How far from the vault a placed money bag may lie and still be filled: the vault room (#5505).
	//! The island bag lies about 3 m from the vault room door, the annex bag 5 m from its vault.
	static const float VAULT_ROOM_M = 6.0;
	//! How far a bag may have been nudged from where it was placed and still be filled.
	static const float BAG_HOME_M = 2.5;
	//! Vault id -> where its placed bag lay when a haul first found it in the room; a fresh bag goes there.
	protected static ref map<string, vector> s_mBagHome;

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	//! Drops every vault. The world-end hook (LF_Bank_StaticResetHook) calls it so a world reload in
	//! the same process does not inherit the last world's vaults, stock or looter.
	static void ResetStatics()
	{
		s_mVaults = null;
		s_mBagHome = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Configured vaults in this world.
	static int VaultCount()
	{
		if (!s_mVaults)
			return 0;

		return s_mVaults.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: puts vaults in as the table and returns the old one, so a test can run the
	//! reset hook and give the world's vaults back.
	static map<string, ref LF_BankVaultState> SwapVaults(map<string, ref LF_BankVaultState> vaults)
	{
		map<string, ref LF_BankVaultState> old = s_mVaults;
		s_mVaults = vaults;
		return old;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_BankVaultState> Vaults()
	{
		if (!s_mVaults)
			s_mVaults = new map<string, ref LF_BankVaultState>();

		return s_mVaults;
	}

	//------------------------------------------------------------------------------------------------
	//! A request above the configured bag count is cut down to that count.
	//! A negative request or a negative config contributes nothing.
	static int CappedBagCount(int configured, int requested)
	{
		if (configured < 0)
			configured = 0;

		if (requested < 0)
			requested = 0;

		if (requested > configured)
			return configured;

		return requested;
	}

	//------------------------------------------------------------------------------------------------
	//! True while elapsedSeconds is still short of cooldownSeconds.
	//! A cooldown of 0 does not block. Matches LF_RobAction's elapsed < cooldown check.
	static bool CooldownBlocks(float cooldownSeconds, float elapsedSeconds)
	{
		if (cooldownSeconds <= 0)
			return false;

		return elapsedSeconds < cooldownSeconds;
	}

	//------------------------------------------------------------------------------------------------
	//! LF_RobAction allows the action when the account is missing, and refuses
	//! every faction other than civilian.
	static bool CivilianAllowed(LF_PlayerAccount account)
	{
		if (!account)
			return true;

		return account.GetFaction() == LF_Faction.CIVILIAN;
	}

	//------------------------------------------------------------------------------------------------
	//! True when policeOnDuty meets minPolice. A minimum of 0 is open with nobody on duty.
	static bool PoliceOnDutyAllows(int policeOnDuty, int minPolice)
	{
		return policeOnDuty >= minPolice;
	}

	//------------------------------------------------------------------------------------------------
	//! Registers a vault and its breach target. The vault's money bag is the LF_Places entry of kind
	//! BAG_PLACE_KIND under the vault id; with none placed the bags stay in this record only.
	static void Configure(string vaultId, int bagCount, int cashPerBag, float cooldownSeconds, int minPolice, float fuseSeconds)
	{
		if (vaultId.IsEmpty())
		{
			LF_Debug.Error("Bank", "configure refused: empty vault id");
			return;
		}

		if (bagCount <= 0 || cashPerBag <= 0)
			LF_Debug.Error("Bank", string.Format("configure degraded: vault %1 bag count %2 cash %3", vaultId, bagCount, cashPerBag));

		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			vault = new LF_BankVaultState();
			vault.m_sVaultId = vaultId;
			vault.m_aBags = new array<ref LF_BankBagState>();
			Vaults().Set(vaultId, vault);
		}

		vault.m_iBagCount = bagCount;
		vault.m_iCashPerBag = cashPerBag;
		vault.m_fCooldownSeconds = cooldownSeconds;
		vault.m_iMinPolice = minPolice;
		LF_Breach.Configure(vaultId, fuseSeconds, "");
		// The bag may register after the vault in the same frame: note its home on the next one.
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(LF_Bank.RememberBagHome, 0, false, vaultId);

		LF_Debug.Log("Bank", string.Format("configured %1 bags=%2 cash=%3 cooldown=%4 police=%5", vaultId, bagCount, cashPerBag, cooldownSeconds, minPolice));
	}

	//------------------------------------------------------------------------------------------------
	//! The alarm this vault sounds when it is broken or its drill jams (an LF_AlarmKind id; empty: by offence).
	static void ConfigureAlarmKind(string vaultId, string alarmKind)
	{
		if (!Vaults().Get(vaultId))
		{
			LF_Debug.Error("Bank", string.Format("alarm kind refused: vault %1 is not configured", vaultId));
			return;
		}

		LF_Breach.SetAlarmKind(vaultId, alarmKind);
	}

	//------------------------------------------------------------------------------------------------
	//! Sets the fence tools this vault needs (#273): a comma list of "drill" and "charge", any one
	//! opens it. Empty means no tool is required. jamChance is the drill's chance (0..1) to jam.
	static void ConfigureTools(string vaultId, string tools, float jamChance)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("tools refused: vault %1 is not configured", vaultId));
			return;
		}

		vault.m_sTools = tools;
		vault.m_fJamChance = jamChance;
		LF_Debug.Log("Bank", string.Format("tools %1 tools=[%2] jam=%3", vaultId, tools, jamChance));
	}

	//------------------------------------------------------------------------------------------------
	//! Makes the vault a heist target (#274 cash van, #275 police armory). kind is "bags" (money bags
	//! spill behind it) or "weapons" (the comma list of prefabs, serial-stamped, lies in front).
	//! offence is the dispatch key, loud forces the loud alarm. stock is how many hauls the target
	//! holds (negative: unlimited); one is restored each refillSeconds.
	static void ConfigureHeist(string vaultId, string kind, string loot, string offence, bool loud, int stock, float refillSeconds)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("heist refused: vault %1 is not configured", vaultId));
			return;
		}

		vault.m_sLootKind = kind;
		vault.m_sLoot = loot;
		vault.m_sOffence = offence;
		vault.m_iStock = stock;
		vault.m_iStockMax = stock;
		vault.m_fRefillSeconds = refillSeconds;
		vault.m_fRefillAdvanced = 0;
		vault.m_fRefillSampledAt = NowSeconds();
		LF_Breach.SetAlarm(vaultId, offence, loud);
		LF_Debug.Log("Bank", string.Format("heist %1 kind=%2 stock=%3 refill=%4 loud=%5", vaultId, kind, stock, refillSeconds, loud));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: stocks the target afresh and locks it (the van reached its next stop). Loose bags the
	//! last robbery left lying are removed; carried ones are in a pocket and stay.
	static void Restock(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return;

		for (int i = 0; i < vault.m_aLooseBags.Count(); i++)
		{
			IEntity bag = GetGame().GetWorld().FindEntityByID(vault.m_aLooseBags[i]);
			if (bag && !bag.GetParent())
				SCR_EntityHelper.DeleteEntityAndChildren(bag);
		}

		vault.m_aLooseBags.Clear();
		vault.m_aBags.Clear();
		vault.m_bCooldownRunning = false;
		vault.m_bSpawnPending = false;
		LF_Breach.Reset(vaultId);
		LF_Debug.Info("Bank", string.Format("restocked %1", vaultId));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: restocks every registered target (the harness's per-proof reset, #867), which ends
	//! the robbery cooldown a finished heist left running.
	//! @return How many targets were restocked.
	static int RestockAll()
	{
		array<string> ids = {};
		for (int i = 0; i < Vaults().Count(); i++)
			ids.Insert(Vaults().GetKey(i));

		foreach (string id : ids)
			Restock(id);

		return ids.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Hauls left in stock; negative when the target is not limited.
	static int GetStock(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return -1;

		RefillStock(vault, 0);
		return vault.m_iStock;
	}

	//------------------------------------------------------------------------------------------------
	//! Money bags this vault left lying on the ground that nobody has picked up.
	static int GetLooseBagCount(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return 0;

		int count = 0;
		for (int i = 0; i < vault.m_aLooseBags.Count(); i++)
		{
			IEntity bag = GetGame().GetWorld().FindEntityByID(vault.m_aLooseBags[i]);
			if (bag && !bag.GetParent())
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! The loose bag at index, for tests; null when it is gone.
	static IEntity GetLooseBag(string vaultId, int index)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault || index < 0 || index >= vault.m_aLooseBags.Count())
			return null;

		return GetGame().GetWorld().FindEntityByID(vault.m_aLooseBags[index]);
	}

	//------------------------------------------------------------------------------------------------
	//! Restores kits to stock, one per refill interval. extraSeconds is test time.
	protected static void RefillStock(LF_BankVaultState vault, float extraSeconds)
	{
		if (vault.m_iStock < 0 || vault.m_fRefillSeconds <= 0)
			return;

		float now = NowSeconds();
		float elapsed = vault.m_fRefillAdvanced + extraSeconds;
		if (now >= vault.m_fRefillSampledAt)
			elapsed = elapsed + (now - vault.m_fRefillSampledAt);

		int steps = (int)(elapsed / vault.m_fRefillSeconds);
		vault.m_fRefillSampledAt = now;
		vault.m_fRefillAdvanced = elapsed - steps * vault.m_fRefillSeconds;
		if (steps <= 0 || vault.m_iStock >= vault.m_iStockMax)
			return;

		vault.m_iStock = Math.Min(vault.m_iStockMax, vault.m_iStock + steps);
		LF_Debug.Info("Bank", string.Format("%1 refilled to %2 of %3", vault.m_sVaultId, vault.m_iStock, vault.m_iStockMax));
	}

	//------------------------------------------------------------------------------------------------
	//! Money bag fill shared with the heist spill.
	static bool FillBag(IEntity bag, int cash)
	{
		return WriteWorldBagCash(bag, cash);
	}

	//------------------------------------------------------------------------------------------------
	//! A roll in [0,1) jams the drill when it falls under the chance.
	static bool Jams(float chance, float roll)
	{
		return roll < chance;
	}

	//------------------------------------------------------------------------------------------------
	//! The tool the robber would use on this vault: "drill", "charge", or "" for none. A drill held in
	//! the hands wins over a charge so the charge is kept; a drill only in the pack comes last (it
	//! is the "hold it" hint when nothing else works). toolItem is the drill or fence charge found, if any.
	static string PickTool(LF_BankVaultState vault, IEntity robber, out IEntity toolItem)
	{
		toolItem = null;
		if (!vault)
			return "";

		return PickToolFrom(vault.m_sTools, robber, toolItem);
	}

	//------------------------------------------------------------------------------------------------
	//! PickTool over a comma list of tools. A client reads the list from the vault's tuning
	//! (LF_BankVaultComponent.GetTuning), where the server's vault table is not there.
	static string PickToolFrom(string toolList, IEntity robber, out IEntity toolItem)
	{
		toolItem = null;
		if (!robber)
			return "";

		array<string> tools = {};
		toolList.Split(",", tools, true);
		InventoryStorageManagerComponent inventory = LF_InventoryUtils.GetResponsibleStorageManager(robber);
		if (!inventory)
			return "";

		// The drill in the hands is the one that works; a spare in the pack is not it, so it does not
		// beat a keycard or charge the robber can use. A pack drill is the answer only when nothing
		// else is usable, so the gate can still say "hold the drill".
		bool wantsDrill = tools.Find(TOOL_DRILL) != -1;
		if (wantsDrill)
		{
			IEntity held = LF_HandTool.HeldTool(robber, LF_VaultDrill.TOOL_ID);
			if (held)
			{
				toolItem = held;
				return TOOL_DRILL;
			}
		}

		if (tools.Find(TOOL_KEYCARD) != -1)
		{
			array<IEntity> cards = LF_InventoryUtils.FindItemsByPrefab(inventory, KEYCARD_PREFAB);
			if (!cards.IsEmpty())
			{
				toolItem = cards[0];
				return TOOL_KEYCARD;
			}
		}

		if (tools.Find(TOOL_CHARGE) != -1 && LF_Breach.HasCharge(robber))
		{
			array<IEntity> charges = LF_InventoryUtils.FindItemsByPrefab(inventory, LF_Breach.FENCE_CHARGE_PREFAB);
			if (!charges.IsEmpty())
				toolItem = charges[0];

			return TOOL_CHARGE;
		}

		if (wantsDrill)
		{
			array<IEntity> spares = LF_InventoryUtils.FindItemsByPrefab(inventory, DRILL_PREFAB);
			if (!spares.IsEmpty())
			{
				toolItem = spares[0];
				return TOOL_DRILL;
			}
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Offer check: true when the robber holds a tool this vault accepts (or none is required).
	static bool HasTool(string vaultId, IEntity robber)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault || vault.m_sTools.IsEmpty())
			return true;

		IEntity item;
		return !PickTool(vault, robber, item).IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected static string SerialOf(IEntity item)
	{
		if (!item)
			return "";

		LF_SerialComponent serial = LF_SerialComponent.Cast(item.FindComponent(LF_SerialComponent));
		if (!serial)
			return "";

		return serial.GetSerial();
	}

	//------------------------------------------------------------------------------------------------
	protected static vector VaultOrigin(string vaultId)
	{
		vector origin = vector.Zero;
		LF_Places.FindOrigin(PLACE_KIND, vaultId, origin);
		return origin;
	}

	//------------------------------------------------------------------------------------------------
	//! Where a left tool rests: TOOL_REST_SIDE m to the robber's right, level with their feet. It used to be the
	//! robber's own origin, so the bench drill spawned under them and they stood inside it while they worked.
	static vector ToolRestSpot(vector robberOrigin, vector robberRight)
	{
		vector side = Vector(robberRight[0], 0, robberRight[2]);
		if (side.LengthSq() < 0.0001)
			side = "1 0 0";
		return robberOrigin + side.Normalized() * TOOL_REST_SIDE;
	}

	//------------------------------------------------------------------------------------------------
	//! The drill stays at the vault. It leaves the robber's inventory, lies by the door, and the
	//! scene evidence hook marks it for the officer to bag; its serial still names the buyer.
	//! \return The tool where it lies (a scaled tool is set down as a copy), or null when it was not left.
	protected static IEntity LeaveTool(string vaultId, IEntity robber, IEntity tool)
	{
		if (!tool || !robber)
			return null;

		InventoryItemComponent itemComponent = InventoryItemComponent.Cast(tool.FindComponent(InventoryItemComponent));
		InventoryStorageManagerComponent inventory = LF_InventoryUtils.GetResponsibleStorageManager(robber);
		if (itemComponent && itemComponent.GetParentSlot() && inventory)
		{
			if (!inventory.TryRemoveItemFromStorage(tool, itemComponent.GetParentSlot().GetStorage()))
			{
				LF_Debug.Error("Bank", string.Format("tool not left at %1: it would not leave the inventory", vaultId));
				return null;
			}
		}

		vector robberTransform[4];
		robber.GetWorldTransform(robberTransform);
		vector origin = ToolRestSpot(robber.GetOrigin(), robberTransform[0]);

		// On the surface there (the verge, the plinth by the vault), not 10 cm up to drop and tip over; upright.
		vector rest = LF_Dispatch.RestingSpot(origin + "0 0.3 0", tool);
		IEntity left = SetDown(tool, rest, robber.GetAngles()[1]);
		LF_Evidence.OnDropped(left, System.GetTickCount());
		return left;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a tool that just left an inventory down at a spot, upright, at its prefab's size. An item out of an
	//! inventory is back at scale 1 (the inventory keeps no root scale), so the 0.4 drill stood there as a 1.2 m
	//! bench drill: a scaled tool is set down as a fresh copy carrying the same serial instead.
	//! \return The tool lying at the spot (the copy, or the same entity for an unscaled prefab).
	static IEntity SetDown(notnull IEntity tool, vector at, float yaw)
	{
		ResourceName prefab = LF_Utils.GetPrefabName(tool);
		float scale = LF_Utils.PrefabScale(Resource.Load(prefab));
		if (Math.AbsFloat(scale - 1) < 0.001)
		{
			tool.SetOrigin(at);
			tool.SetAngles(Vector(0, yaw, 0));
			return tool;
		}

		IEntity copy = LF_Utils.SpawnEntityPrefab(prefab, at, Vector(yaw, 0, 0));
		if (!copy)
		{
			LF_Debug.Error("Bank", string.Format("tool copy did not spawn (%1); the tool lies at scale 1", prefab));
			tool.SetOrigin(at);
			tool.SetAngles(Vector(0, yaw, 0));
			return tool;
		}

		LF_SerialComponent from = LF_SerialComponent.Cast(tool.FindComponent(LF_SerialComponent));
		LF_SerialComponent to = LF_SerialComponent.Cast(copy.FindComponent(LF_SerialComponent));
		if (from && to && !from.GetSerial().IsEmpty() && !to.SetSerial(from.GetSerial()))
			LF_Debug.Error("Bank", string.Format("left tool lost its serial %1", from.GetSerial()));

		SCR_EntityHelper.DeleteEntityAndChildren(tool);
		return copy;
	}

	//------------------------------------------------------------------------------------------------
	static int GetConfiguredBagCount(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return 0;

		return vault.m_iBagCount;
	}

	//------------------------------------------------------------------------------------------------
	static int GetCashPerBag(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return 0;

		return vault.m_iCashPerBag;
	}

	//------------------------------------------------------------------------------------------------
	static int GetSpawnedBagCount(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault || !vault.m_aBags)
			return 0;

		return vault.m_aBags.Count();
	}

	//------------------------------------------------------------------------------------------------
	static int GetBagCash(string vaultId, int index)
	{
		LF_BankBagState bag = BagAt(vaultId, index);
		if (!bag)
			return 0;

		return bag.m_iCash;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsBagOnGround(string vaultId, int index)
	{
		LF_BankBagState bag = BagAt(vaultId, index);
		if (!bag)
			return false;

		return bag.m_bOnGround;
	}

	//------------------------------------------------------------------------------------------------
	//! Marks a spawned bag as in the player's hands. The cash stays on the bag.
	static bool CarryBag(string vaultId, int index, string playerUid)
	{
		if (playerUid.IsEmpty())
		{
			LF_Debug.Error("Bank", "carry refused: empty player uid");
			return false;
		}

		LF_BankBagState bag = BagAt(vaultId, index);
		if (!bag)
		{
			LF_Debug.Error("Bank", string.Format("carry refused: vault %1 has no bag %2", vaultId, index));
			return false;
		}

		bag.m_bOnGround = false;
		bag.m_sCarrierUid = playerUid;
		LF_Debug.Log("Bank", string.Format("bag %1 carried by %2 cash=%3", bag.m_sBagId, playerUid, bag.m_iCash));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a carried bag back on the ground. The cash stays in the world.
	static bool DropBag(string vaultId, int index)
	{
		LF_BankBagState bag = BagAt(vaultId, index);
		if (!bag)
		{
			LF_Debug.Error("Bank", string.Format("drop refused: vault %1 has no bag %2", vaultId, index));
			return false;
		}

		bag.m_bOnGround = true;
		bag.m_sCarrierUid = "";
		LF_Debug.Log("Bank", string.Format("bag %1 dropped cash=%2", bag.m_sBagId, bag.m_iCash));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Arms the vault for playerUid when the robbery gates pass, then spawns the
	//! configured bags once the lock is open. Returns false when a gate refuses,
	//! the breach does not arm, or the vault is not configured.
	static bool Rob(string vaultId, string playerUid, IEntity robber = null, float jamRoll = -1)
	{
		if (LF_CuffEnforcement.Refuse(robber, "vault robbery"))
			return false;

		if (vaultId.IsEmpty() || playerUid.IsEmpty())
		{
			LF_Debug.Error("Bank", "rob refused: vault id or player uid is empty");
			return false;
		}

		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("rob refused: vault %1 is not configured", vaultId));
			return false;
		}

		if (LF_Systems.Refuses(LF_RobAction.SYSTEM, "vault robbery of " + vaultId))
			return false;

		// A character in its grace may not rob (LF_Grace): no drill starts, no charge is set.
		if (LF_Grace.Refuses(playerUid, "vault robbery of " + vaultId))
		{
			LF_Grace.Notify(robber);
			return false;
		}

		string refusal = GateRefusal(vault, playerUid);
		if (!refusal.IsEmpty())
		{
			LF_Utils.NotifyEntity(robber, refusal, "#EL-Bank_Rob", 4.0);
			return false;
		}

		// The reserve depot's vault (RV-5): breach phase only, and only behind the open outer door. Asked
		// here so a drill never starts out of phase; FinishDrill's Arm asks it again.
		string reserveRefusal = LF_ReserveVault.ArmRefusal(vaultId);
		if (!reserveRefusal.IsEmpty())
		{
			LF_Utils.NotifyEntity(robber, reserveRefusal, "#EL-Bank_Rob", 4.0);
			return false;
		}

		// A heist job's vault with a crew minimum (#5504), started with no run underway: the crew is
		// counted here, once. Not in GateRefusal: FinishDrill re-reads those, and a crew member stepping
		// away mid-drill must not cancel the job.
		string crewWhy;
		string crewRefusal = LF_HeistRun.VaultCrewRefusal(vaultId, robber, crewWhy);
		if (!crewRefusal.IsEmpty())
		{
			LF_Debug.Info("Bank", string.Format("rob of %1 refused for %2: %3", vaultId, playerUid, crewWhy));
			LF_Utils.NotifyEntity(robber, crewRefusal, "#EL-Bank_Rob", 4.0);
			return false;
		}

		vault.m_sLooterUid = playerUid;
		if (robber)
			vault.m_vLooterAt = robber.GetOrigin();

		// A player-driven rob needs one of the vault's fence tools. A script-driven rob (no robber
		// entity: tests, events) skips the check, as Arm skips the charge.
		string tool = "";
		IEntity toolItem = null;
		if (robber && !vault.m_sTools.IsEmpty())
		{
			tool = PickTool(vault, robber, toolItem);
			if (tool.IsEmpty())
			{
				LF_Debug.Warn("Bank", string.Format("rob refused: %1 carries none of the tools [%2] for %3", playerUid, vault.m_sTools, vaultId));
				LF_Utils.NotifyEntity(robber, "#LF-Bank_NeedTool", "#EL-Bank_Rob", 4.0);
				LF_EventBus.Publish(LF_OnVaultBreach.Create(playerUid, vaultId, "", "", "refused"));
				return false;
			}
		}

		string serial = SerialOf(toolItem);
		IEntity charger = robber;
		if (tool == TOOL_KEYCARD)
			charger = null;

		if (tool == TOOL_DRILL)
		{
			// The drill works from the hands (LF_HandTool), timed by LF_VaultDrill; nothing opens or
			// pays here. A drill only carried in the pack is refused with a hint.
			if (!LF_HandTool.Holds(robber, LF_VaultDrill.TOOL_ID))
			{
				LF_Debug.Info("Bank", string.Format("rob refused: %1 carries a drill but does not hold it (%2)", playerUid, vaultId));
				LF_Utils.NotifyEntity(robber, "#LF-Bank_HoldDrill", "#EL-Bank_Rob", 4.0);
				return false;
			}

			if (!LF_Breach.CanArm(vaultId) || LF_VaultDrill.IsDrilling(vaultId))
			{
				LF_Debug.Info("Bank", string.Format("drill refused: %1 is open, armed or already being drilled", vaultId));
				if (LF_VaultDrill.IsDrilling(vaultId))
					LF_Utils.NotifyEntity(robber, "#LF-Bank_DrillBusy", "#EL-Bank_Rob", 4.0);
				else
					LF_Utils.NotifyEntity(robber, "#EL-Breach_AlreadyOpen", "#EL-Bank_Rob", 4.0);
				return false;
			}

			charger = null;
			float roll = jamRoll;
			if (roll < 0)
				roll = Math.RandomFloat01();

			if (Jams(vault.m_fJamChance, roll))
			{
				// The bit snaps: the noise is reported and the drill stays in the wall.
				string jamOffence = vault.m_sOffence;
				if (jamOffence.IsEmpty())
					jamOffence = LF_WantedReports.OFFENCE_BREAK_IN;

				LF_Dispatch.Report(playerUid, robber, jamOffence, VaultOrigin(vaultId), -1, LF_Breach.IsLoud(vaultId), LF_Breach.AlarmKind(vaultId));
				LeaveTool(vaultId, robber, toolItem);
				LF_Debug.Info("Bank", string.Format("drill jammed on %1 (serial %2)", vaultId, serial));
				LF_EventBus.Publish(LF_OnVaultBreach.Create(playerUid, vaultId, tool, serial, "jammed"));
				return false;
			}
		}

		if (tool == TOOL_DRILL)
			return LF_VaultDrill.Begin(vaultId, playerUid, robber, toolItem, VaultOrigin(vaultId), vault.m_fDrillSeconds);

		if (!LF_Breach.Arm(vaultId, playerUid, charger, robber))
		{
			LF_Debug.Log("Bank", string.Format("rob refused: breach did not arm %1", vaultId));
			// Grace tells the robber itself; an open or armed door is the refusal a client's prompt cannot see.
			if (!LF_Breach.CanArm(vaultId))
				LF_Utils.NotifyEntity(robber, "#EL-Breach_AlreadyOpen", "#EL-Bank_Rob", 4.0);
			return false;
		}

		if (!tool.IsEmpty())
		{
			LF_Debug.Info("Bank", string.Format("%1 breached %2 with a %3 (serial %4)", playerUid, vaultId, tool, serial));
			LF_EventBus.Publish(LF_OnVaultBreach.Create(playerUid, vaultId, tool, serial, "opened"));
		}


		if (LF_Breach.IsLocked(vaultId))
		{
			vault.m_bSpawnPending = true;
			LF_Debug.Log("Bank", string.Format("breach armed; bags wait for the fuse on %1", vaultId));
			return true;
		}

		vault.m_bSpawnPending = false;
		SpawnWave(vault);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: LF_VaultDrill calls this once, when the drill ran its full time held at the door. The
	//! gates are read again (another robber may have opened it meanwhile; Arm refuses an open or armed
	//! vault), then the vault opens, the drill is left at the door as evidence and the haul spawns.
	static bool FinishDrill(string vaultId, string playerUid, IEntity robber, IEntity drill)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("drill finish refused: vault %1 is not configured", vaultId));
			return false;
		}

		if (LF_Systems.Refuses(LF_RobAction.SYSTEM, "vault drill of " + vaultId))
			return false;

		if (!GatesPass(vault, playerUid))
			return false;

		if (!LF_Breach.Arm(vaultId, playerUid, null, robber))
		{
			LF_Debug.Info("Bank", string.Format("drill finish refused: breach did not arm %1", vaultId));
			return false;
		}

		vault.m_sLooterUid = playerUid;
		if (robber)
			vault.m_vLooterAt = robber.GetOrigin();

		string serial = SerialOf(drill);
		if (robber && drill)
			LeaveTool(vaultId, robber, drill);

		LF_Debug.Info("Bank", string.Format("%1 breached %2 with a %3 (serial %4)", playerUid, vaultId, TOOL_DRILL, serial));
		LF_EventBus.Publish(LF_OnVaultBreach.Create(playerUid, vaultId, TOOL_DRILL, serial, "opened"));
		if (LF_Breach.IsLocked(vaultId))
		{
			vault.m_bSpawnPending = true;
			return true;
		}

		vault.m_bSpawnPending = false;
		SpawnWave(vault);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the drill must run on this vault (LF_BankVaultComponent.m_fDrillSeconds).
	static void ConfigureDrillSeconds(string vaultId, float seconds)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("drill seconds refused: vault %1 is not configured", vaultId));
			return;
		}

		if (seconds <= 0)
		{
			LF_Debug.Error("Bank", string.Format("drill seconds %1 on %2 is not positive; keeping %3", seconds, vaultId, vault.m_fDrillSeconds));
			return;
		}

		vault.m_fDrillSeconds = seconds;
	}

	//------------------------------------------------------------------------------------------------
	static float GetDrillSeconds(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return 0;

		return vault.m_fDrillSeconds;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the cooldown clock and, when a fuse is still running, the breach fuse.
	//! Spawns the pending bags once the lock opens.
	//! \return True when the vault lock is open after the step.
	static bool Advance(string vaultId, float elapsedSeconds)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return false;

		if (vault.m_bCooldownRunning)
			vault.m_fAdvancedSeconds = vault.m_fAdvancedSeconds + elapsedSeconds;

		RefillStock(vault, elapsedSeconds);
		return AdvanceFuse(vault, elapsedSeconds);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a charge's fuse timer fired on this vault (LF_BreachTargetComponent.FireFuse). Moves the
	//! breach fuse on by the seconds it was set for and pays the pending haul once the lock opens. The
	//! cooldown and stock clocks are not moved: they run on world time.
	//! \return False when vaultId is not a bank vault (the caller advances the plain breach target).
	static bool FuseFired(string vaultId, float fuseSeconds)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return false;

		bool open = AdvanceFuse(vault, fuseSeconds);
		LF_Debug.Info("Bank", string.Format("fuse fired on %1 open=%2", vaultId, open));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The breach step shared by Advance and FuseFired: the pending bags spawn once, the first time the
	//! lock is seen open (m_bSpawnPending is cleared before SpawnWave).
	protected static bool AdvanceFuse(LF_BankVaultState vault, float elapsedSeconds)
	{
		bool open = LF_Breach.Advance(vault.m_sVaultId, elapsedSeconds);
		if (vault.m_bSpawnPending && open)
		{
			vault.m_bSpawnPending = false;
			SpawnWave(vault);
		}

		return open;
	}

	//------------------------------------------------------------------------------------------------
	static LF_BankRecord Export(string vaultId)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("export refused: vault %1 is not configured", vaultId));
			return null;
		}

		LF_BankRecord record = LF_BankRecord.Create(vaultId);
		if (!vault.m_aBags)
			return record;

		foreach (LF_BankBagState bag : vault.m_aBags)
		{
			if (!bag)
				continue;

			LF_BankBagRecord saved();
			saved.m_sBagId = bag.m_sBagId;
			saved.m_iCash = bag.m_iCash;
			saved.m_bOnGround = bag.m_bOnGround;
			record.m_aBags.Insert(saved);
		}

		return record;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes saved bags back onto the vault. Idempotent. Does not deposit or
	//! withdraw. A record for another id is rejected.
	static bool Apply(LF_BankRecord record)
	{
		if (!record)
		{
			LF_Debug.Error("Bank", "apply refused: record is null");
			return false;
		}

		LF_BankVaultState vault = Vaults().Get(record.m_sVaultId);
		if (!vault || !record.IsValidFor(vault.m_sVaultId))
		{
			LF_Debug.Error("Bank", "apply refused: record does not match a configured vault");
			return false;
		}

		vault.m_aBags.Clear();
		if (record.m_aBags)
		{
			foreach (LF_BankBagRecord saved : record.m_aBags)
			{
				if (!saved)
					continue;

				LF_BankBagState bag();
				bag.m_sBagId = saved.m_sBagId;
				bag.m_iCash = saved.m_iCash;
				bag.m_bOnGround = saved.m_bOnGround;
				vault.m_aBags.Insert(bag);
			}
		}

		if (vault.m_aBags.Count() > 0)
			FillVaultBag(vault.m_sVaultId, vault.m_aBags[0].m_iCash);

		LF_Debug.Log("Bank", string.Format("apply-save %1 bags=%2", vault.m_sVaultId, vault.m_aBags.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Offer check. Does not arm, does not spawn, and does not raise wanted.
	//! Empty when the player may rob. Otherwise a localization key.
	static string GateReason(string vaultId, string playerUid, IEntity robber = null)
	{
		if (vaultId.IsEmpty() || playerUid.IsEmpty())
			return "#EL-Bank_NotReady";

		// The vault table is filled on the server only; a dedicated client reads what replicates (#2418).
		if (!Replication.IsServer())
			return ClientGateReason(vaultId, robber);

		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault)
			return "#EL-Bank_NotReady";

		LF_PlayerAccount account = null;
		LF_PlayerAccountManager accountManager = LF_PlayerAccountManager.GetInstance();
		if (accountManager)
			account = accountManager.GetAccount(playerUid);

		if (!CivilianAllowed(account))
			return "#EL-Bank_CiviliansOnly";

		if (!PoliceOnDutyAllows(GetPoliceOnDutyCount(), vault.m_iMinPolice))
			return "#EL-Bank_NeedPolice";

		if (vault.m_bCooldownRunning && CooldownBlocks(vault.m_fCooldownSeconds, ElapsedSeconds(vault)))
			return "#EL-Bank_Cooldown";

		RefillStock(vault, 0);
		if (vault.m_iStock == 0)
			return "#LF-Heist_Empty";

		if (!LF_Breach.CanArm(vaultId))
			return "#EL-Breach_AlreadyOpen";

		if (robber && !HasTool(vaultId, robber))
			return "#LF-Bank_NeedTool";

		// The drill works only from the hands (LF_HandTool); a pack drill points the robber there.
		IEntity toolItem;
		if (robber && PickTool(vault, robber, toolItem) == TOOL_DRILL && !LF_HandTool.Holds(robber, LF_VaultDrill.TOOL_ID))
			return "#LF-Bank_HoldDrill";

		if (LF_VaultDrill.IsDrilling(vaultId))
			return "#LF-Bank_DrillBusy";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Client offer check: the gates a remote client can read. The faction and the police count are
	//! the replicated copies (LF_AccountReplication), open or armed is the door's replicated flag, the
	//! tools and the police minimum come from the vault's own tuning, the driller from its RplProp.
	//! Cooldown, stock and grace live on the server only: Rob refuses those and tells the robber.
	static string ClientGateReason(string vaultId, IEntity robber)
	{
		IEntity entity = LF_Places.Find(PLACE_KIND, vaultId);
		LF_BankVaultComponent vault;
		if (entity)
			vault = LF_Component<LF_BankVaultComponent>.Find(entity);
		if (!vault || !vault.GetTuning())
			return "#EL-Bank_NotReady";

		LF_SafeTuning tuning = vault.GetTuning();
		bool civilian = !robber || LF_AccountStateBits.IsCivilian(LF_AccountReplication.GetState(robber));
		bool breachBusy = false;
		LF_BreachTargetComponent breach = LF_Component<LF_BreachTargetComponent>.Find(entity);
		if (breach)
			breachBusy = breach.IsReplicatedOpen() || breach.IsReplicatedArmed();

		bool toolsRequired = robber && !tuning.m_sRequiredTools.IsEmpty();
		string tool = "";
		bool holdsDrill = false;
		if (toolsRequired)
		{
			IEntity toolItem;
			tool = PickToolFrom(tuning.m_sRequiredTools, robber, toolItem);
			holdsDrill = LF_HandTool.Holds(robber, LF_VaultDrill.TOOL_ID);
		}

		return ClientReason(civilian, LF_AccountReplication.GetPoliceOnDutyCount(), tuning.m_iMinPoliceOnDuty, breachBusy, toolsRequired, tool, holdsDrill, vault.GetDrillerId() != 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the client offer's answer, in the server's order. Empty when the prompt may be used.
	static string ClientReason(bool civilian, int policeOnDuty, int minPolice, bool breachBusy, bool toolsRequired, string tool, bool holdsDrill, bool drillBusy)
	{
		if (!civilian)
			return "#EL-Bank_CiviliansOnly";

		if (!PoliceOnDutyAllows(policeOnDuty, minPolice))
			return "#EL-Bank_NeedPolice";

		if (breachBusy)
			return "#EL-Breach_AlreadyOpen";

		if (toolsRequired && tool.IsEmpty())
			return "#LF-Bank_NeedTool";

		if (toolsRequired && tool == TOOL_DRILL && !holdsDrill)
			return "#LF-Bank_HoldDrill";

		if (drillBusy)
			return "#LF-Bank_DrillBusy";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static int GetPoliceOnDutyCount()
	{
		return CountPoliceOnDuty();
	}

	//------------------------------------------------------------------------------------------------
	//! MoneyStack quantity carried by the named bag entity. Storage cash wins
	//! when the bag has an inventory manager; otherwise the child stack counts.
	static int ReadWorldBagCash(IEntity bag)
	{
		if (!bag)
			return -1;

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(bag);
		if (manager)
		{
			int stored = LF_MoneyUtils.GetCash(manager);
			if (stored > 0)
				return stored;
		}

		IEntity cash = FindCashChild(bag);
		if (!cash)
			return 0;

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(cash);
		if (!quantity)
			return 0;

		return quantity.GetQuantity();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool GatesPass(LF_BankVaultState vault, string playerUid)
	{
		return GateRefusal(vault, playerUid).IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! The server's gates for a rob. Empty when they pass, else the localization key the robber is
	//! told: a dedicated client's prompt cannot see the cooldown or the stock (#2418).
	protected static string GateRefusal(LF_BankVaultState vault, string playerUid)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(playerUid);
		if (!CivilianAllowed(account))
		{
			LF_Debug.Log("Bank", string.Format("rob refused: %1 is not a civilian", playerUid));
			return "#EL-Bank_CiviliansOnly";
		}

		int police = CountPoliceOnDuty();
		if (!PoliceOnDutyAllows(police, vault.m_iMinPolice))
		{
			LF_Debug.Log("Bank", string.Format("rob refused: %1 police on duty, need %2", police, vault.m_iMinPolice));
			return "#EL-Bank_NeedPolice";
		}

		if (vault.m_bCooldownRunning && CooldownBlocks(vault.m_fCooldownSeconds, ElapsedSeconds(vault)))
		{
			LF_Debug.Log("Bank", string.Format("rob refused: vault %1 is on cooldown", vault.m_sVaultId));
			return "#EL-Bank_Cooldown";
		}

		RefillStock(vault, 0);
		if (vault.m_iStock == 0)
		{
			LF_Debug.Log("Bank", string.Format("rob refused: %1 is out of stock", vault.m_sVaultId));
			return "#LF-Heist_Empty";
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void SpawnWave(LF_BankVaultState vault)
	{
		// A drill or fuse that finishes after Robbery went off ends without loot (#1073).
		if (LF_Systems.Refuses(LF_RobAction.SYSTEM, "vault loot at " + vault.m_sVaultId))
			return;

		int count = CappedBagCount(vault.m_iBagCount, vault.m_iBagCount);
		if (count <= 0 || vault.m_iCashPerBag <= 0)
		{
			LF_Debug.Error("Bank", string.Format("spawn refused: vault %1 has no bag config", vault.m_sVaultId));
			return;
		}

		for (int i = 0; i < count; i++)
		{
			LF_BankBagState bag();
			bag.m_sBagId = string.Format("%1:%2", vault.m_sVaultId, vault.m_aBags.Count());
			bag.m_iCash = vault.m_iCashPerBag;
			bag.m_bOnGround = true;
			vault.m_aBags.Insert(bag);
		}

		FillVaultBag(vault.m_sVaultId, vault.m_iCashPerBag);

		PayHeist(vault, count);

		vault.m_bCooldownRunning = true;
		vault.m_fAdvancedSeconds = 0;
		vault.m_fSampledAt = NowSeconds();
		LF_Debug.Log("Bank", string.Format("spawned %1 bags of %2 at %3", count, vault.m_iCashPerBag, vault.m_sVaultId));
	}

	//------------------------------------------------------------------------------------------------
	//! The heist haul (#274, #275): physical bags or serial-stamped weapons at the target, one stock
	//! kit used, one LF_OnHeistLoot on the bus.
	protected static void PayHeist(LF_BankVaultState vault, int bagCount)
	{
		if (vault.m_sLootKind.IsEmpty())
			return;

		IEntity target = LF_Places.Find(PLACE_KIND, vault.m_sVaultId);
		int amount = 0;
		string serials = "";
		if (vault.m_sLootKind == LF_BankLoot.KIND_BAGS)
		{
			array<IEntity> bags = LF_BankLoot.SpillBags(target, vault.m_vLooterAt, bagCount, vault.m_iCashPerBag);
			foreach (IEntity bag : bags)
			{
				vault.m_aLooseBags.Insert(bag.GetID());
				amount = amount + vault.m_iCashPerBag;
			}
		}
		else if (vault.m_sLootKind == LF_BankLoot.KIND_WEAPONS)
		{
			array<IEntity> weapons = LF_BankLoot.IssueWeapons(target, vault.m_vLooterAt, vault.m_sLoot, vault.m_sLooterUid, serials);
			foreach (IEntity weapon : weapons)
				vault.m_aLooseBags.Insert(weapon.GetID());

			amount = weapons.Count();
		}

		if (vault.m_iStock > 0)
			vault.m_iStock = vault.m_iStock - 1;

		LF_Debug.Info("Bank", string.Format("heist %1 paid %2 %3 to %4 serials=[%5] stock=%6", vault.m_sVaultId, amount, vault.m_sLootKind, vault.m_sLooterUid, serials, vault.m_iStock));
		LF_EventBus.Publish(LF_OnHeistLoot.Create(vault.m_sLooterUid, vault.m_sVaultId, vault.m_sLootKind, amount, serials));
	}

	//------------------------------------------------------------------------------------------------
	//! Fills the vault's placed money bag (LF_Places kind BAG_PLACE_KIND under the vault id), but only
	//! while it lies in the vault room: within VAULT_ROOM_M of the vault (#5505). A bag carried out is
	//! left as it is and a fresh bag is put where the placed one first lay, so a crew cannot keep the
	//! empty bag and have the next haul land in it anywhere. A vault whose bag is gone (a world reset
	//! deletes a fresh bag) gets a fresh one too. A vault that never had a bag placed has none to fill
	//! and that is fine: the haul spills as loose bags.
	static void FillVaultBag(string vaultId, int cash)
	{
		IEntity bag = LF_Places.Find(BAG_PLACE_KIND, vaultId);
		if (!s_mBagHome)
			s_mBagHome = new map<string, vector>();

		if (!bag && !s_mBagHome.Contains(vaultId))
			return;

		IEntity vault = LF_Places.Find(PLACE_KIND, vaultId);
		if (!vault)
		{
			LF_Debug.Error("Bank", string.Format("money bag fill refused: vault %1 is not placed, so its room is unknown", vaultId));
			return;
		}

		if (bag)
		{
			float distance = vector.Distance(WorldPos(bag), WorldPos(vault));
			bool inRoom = distance <= VAULT_ROOM_M;
			vector known;
			// Once the bag's home is known it must also lie near it: the 6 m sphere reaches the lobby
			// and past the outer wall, a car parked there must not take the haul.
			if (inRoom && s_mBagHome.Find(vaultId, known))
				inRoom = vector.Distance(WorldPos(bag), known) <= BAG_HOME_M;

			if (inRoom)
			{
				if (!s_mBagHome.Contains(vaultId))
					s_mBagHome.Set(vaultId, WorldPos(bag));

				if (!WriteWorldBagCash(bag, cash))
					LF_Debug.Error("Bank", string.Format("money bag fill failed for %1", vaultId));

				return;
			}

			LF_Debug.Warn("Bank", string.Format("money bag of %1 is %2 m from the vault, out of its room: not filled, a fresh bag goes in the vault", vaultId, distance));
			LF_Places.Unregister(BAG_PLACE_KIND, vaultId);
		}

		vector home;
		if (!s_mBagHome.Find(vaultId, home))
		{
			// The placed bag was carried out before any haul: it never lay where the vault fills it.
			home = LF_BankLoot.Spot(vault, WorldPos(vault), 0, LF_BankLoot.BAG_FIRST_RIGHT, 0);
			s_mBagHome.Set(vaultId, home);
		}

		IEntity fresh = SpawnVaultBag(vaultId, vault, home);
		if (!fresh)
		{
			LF_Debug.Error("Bank", string.Format("money bag fill failed for %1: no bag in the vault and a fresh one did not spawn", vaultId));
			return;
		}

		if (!WriteWorldBagCash(fresh, cash))
		{
			LF_Places.Unregister(BAG_PLACE_KIND, vaultId);
			SCR_EntityHelper.DeleteEntityAndChildren(fresh);
			LF_Debug.Error("Bank", string.Format("money bag fill failed for %1: the fresh bag would not fill", vaultId));
			return;
		}

		LF_Debug.Info("Bank", string.Format("fresh money bag of %1 placed in the vault with %2", vaultId, cash));
	}

	//------------------------------------------------------------------------------------------------
	//! Notes where the vault's placed bag lies when the world starts (queued by Configure), so a bag
	//! carried off or deleted before the first haul still has a home a fresh bag goes to (#5505).
	static void RememberBagHome(string vaultId)
	{
		if (!s_mBagHome)
			s_mBagHome = new map<string, vector>();

		if (s_mBagHome.Contains(vaultId))
			return;

		IEntity bag = LF_Places.Find(BAG_PLACE_KIND, vaultId);
		IEntity vault = LF_Places.Find(PLACE_KIND, vaultId);
		if (!bag || !vault)
			return;

		if (vector.Distance(WorldPos(bag), WorldPos(vault)) > VAULT_ROOM_M)
		{
			LF_Debug.Error("Bank", string.Format("money bag of %1 is placed out of the vault room (over %2 m)", vaultId, VAULT_ROOM_M));
			return;
		}

		s_mBagHome.Set(vaultId, WorldPos(bag));
		LF_Debug.Log("Bank", string.Format("money bag home of %1 noted", vaultId));
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity SpawnVaultBag(string vaultId, IEntity vault, vector home)
	{
		vector at = home;
		if (GetGame() && GetGame().GetWorld())
			at = LF_Dispatch.RestingSpot(home + "0 0.3 0");

		IEntity bag = LF_Utils.SpawnEntityPrefab(BagPrefab(), at, Vector(vault.GetYawPitchRoll()[0], 0, 0));
		if (!bag)
			return null;

		if (!LF_Places.Register(BAG_PLACE_KIND, vaultId, bag))
		{
			SCR_EntityHelper.DeleteEntityAndChildren(bag);
			return null;
		}

		return bag;
	}

	//------------------------------------------------------------------------------------------------
	//! World position, also for a bag carried as a child of a character or a kit.
	protected static vector WorldPos(IEntity entity)
	{
		vector transform[4];
		entity.GetWorldTransform(transform);
		return transform[3];
	}

	//------------------------------------------------------------------------------------------------
	protected static bool WriteWorldBagCash(IEntity bag, int cash)
	{
		if (!bag || cash <= 0)
		{
			LF_Debug.Error("Bank", "money bag fill refused: bag missing or cash is empty");
			return false;
		}

		// Dirty money (#2851): with the server's switch on the vault's bags hold marked notes.
		if (LF_LaunderConfig.CrimePaysMarked())
			return WriteWorldBagMarked(bag, cash);

		Resource money = Resource.Load(LF_MoneyUtils.CashPrefab());
		if (!money || !money.IsValid())
		{
			LF_Debug.Error("Bank", "money bag fill refused: MoneyStack prefab missing");
			return false;
		}

		int paid = LF_MoneyUtils.AddCash(bag, cash);
		if (paid == cash)
			return true;

		if (paid > 0)
			LF_MoneyUtils.RemoveCash(bag, paid);

		IEntity cashEntity = FindCashChild(bag);
		if (!cashEntity)
		{
			cashEntity = LF_Utils.SpawnEntityPrefab(LF_MoneyUtils.CashPrefab(), bag.GetOrigin());
			if (!cashEntity)
			{
				LF_Debug.Error("Bank", "money bag fill refused: MoneyStack did not spawn");
				return false;
			}

			bag.AddChild(cashEntity, -1, EAddChildFlags.AUTO_TRANSFORM);
		}

		if (cashEntity.GetParent() != bag)
			bag.AddChild(cashEntity, -1, EAddChildFlags.AUTO_TRANSFORM);

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(cashEntity);
		if (!quantity)
		{
			LF_Debug.Error("Bank", "money bag fill refused: stack has no quantity");
			return false;
		}

		if (!quantity.SetQuantity(cash))
		{
			LF_Debug.Error("Bank", string.Format("money bag fill refused: quantity did not become %1", cash));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The bag fill as marked notes: the bag's storage when it has one, else a marked-notes stack
	//! hung on the bag with its quantity set, the same two ways the cash fill uses.
	protected static bool WriteWorldBagMarked(IEntity bag, int amount)
	{
		ResourceName prefab = LF_MarkedCash.Prefab();
		if (prefab.IsEmpty())
		{
			LF_Debug.Error("Bank", "money bag fill refused: the marked-notes slot has no prefab");
			return false;
		}

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(bag);
		if (manager)
		{
			int added = LF_MarkedCash.Add(manager, amount, "robbery");
			if (added == amount)
				return true;

			if (added > 0)
				LF_MarkedCash.Take(manager, added, "robbery-rollback");
		}

		IEntity notes = FindNotesChild(bag, prefab);
		if (!notes)
		{
			notes = LF_Utils.SpawnEntityPrefab(prefab, bag.GetOrigin());
			if (!notes)
			{
				LF_Debug.Error("Bank", "money bag fill refused: marked notes did not spawn");
				return false;
			}

			bag.AddChild(notes, -1, EAddChildFlags.AUTO_TRANSFORM);
		}

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(notes);
		if (!quantity || !quantity.SetQuantity(amount))
		{
			LF_Debug.Error("Bank", string.Format("money bag fill refused: marked notes did not become %1", amount));
			return false;
		}

		LF_Debug.Info("Bank", string.Format("money bag filled with %1 marked notes (robbery)", amount));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The marked notes a vault bag holds (storage first, then a hung stack), or -1 with no bag.
	static int ReadWorldBagMarked(IEntity bag)
	{
		if (!bag)
			return -1;

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(bag);
		if (manager)
		{
			int stored = LF_MarkedCash.Count(manager);
			if (stored > 0)
				return stored;
		}

		IEntity notes = FindNotesChild(bag, LF_MarkedCash.Prefab());
		if (!notes)
			return 0;

		LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(notes);
		if (!quantity)
			return 0;

		return quantity.GetQuantity();
	}

	//------------------------------------------------------------------------------------------------
	//! The bag's cash stack: any quantity child that is not marked notes (#2851), so a marked bag
	//! never reads as cash.
	protected static IEntity FindCashChild(IEntity bag)
	{
		if (!bag)
			return null;

		ResourceName marked = LF_MarkedCash.Prefab();
		IEntity child = bag.GetChildren();
		while (child)
		{
			LF_QuantityComponent quantity = LF_Component<LF_QuantityComponent>.Find(child);
			if (quantity && !LF_Utils.SamePrefab(LF_Utils.GetPrefabName(child), marked))
				return child;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity FindNotesChild(IEntity bag, ResourceName prefab)
	{
		if (!bag || prefab.IsEmpty())
			return null;

		IEntity child = bag.GetChildren();
		while (child)
		{
			if (LF_Utils.SamePrefab(LF_Utils.GetPrefabName(child), prefab))
				return child;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static float ElapsedSeconds(LF_BankVaultState vault)
	{
		float worldDelta = 0;
		float now = NowSeconds();
		if (now >= vault.m_fSampledAt)
			worldDelta = now - vault.m_fSampledAt;

		return vault.m_fAdvancedSeconds + worldDelta;
	}

	//------------------------------------------------------------------------------------------------
	protected static float NowSeconds()
	{
		if (!GetGame() || !GetGame().GetWorld())
			return 0;

		return GetGame().GetWorld().GetWorldTime() / 1000.0;
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountPoliceOnDuty()
	{
		int count = 0;
		LF_PlayerControllerManagerCompat playerManager = LF_PlayerControllerManagerCompat.GetInstance();
		if (!playerManager)
			return 0;

		array<int> playerIds = {};
		playerManager.GetAllPlayerIds(playerIds);
		LF_PlayerAccountManager accountManager = LF_PlayerAccountManager.GetInstance();
		if (!accountManager)
			return 0;

		foreach (int playerId : playerIds)
		{
			PlayerController playerController = playerManager.GetPlayerController(playerId);
			if (!playerController)
				continue;

			IEntity controlled = playerController.GetControlledEntity();
			if (!controlled)
				continue;

			string playerUid = LF_Utils.GetPlayerUid(controlled);
			LF_PlayerAccount account = accountManager.GetAccount(playerUid);
			if (account && account.GetFaction() == LF_Faction.POLICE && account.IsOnDuty())
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_BankBagState BagAt(string vaultId, int index)
	{
		LF_BankVaultState vault = Vaults().Get(vaultId);
		if (!vault || !vault.m_aBags)
			return null;

		if (index < 0 || index >= vault.m_aBags.Count())
			return null;

		return vault.m_aBags[index];
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Bank's statics (LF_StaticReset finds it by reflection).
class LF_Bank_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Bank";
	}

	override void Apply()
	{
		LF_Bank.ResetStatics();
	}
}
