// Harness verb `checkpoint <hour>` (#4825): puts a fresh character at the state the 0.3.0 plan gives that hour of
// the 10-hour arc (docs/roadmap/next-release-0.3.0.md section 1): exact cash and bank, the trade levels, the
// licences, police and medic rank and underworld standing. The X-5 and X-6 full runs start each hour from one,
// so ten hours of play take about five hours of agent time.
//
// One JSON per hour, 0 to 10, in agent-box/checkpoints/hour-<N>.json. The server reads it from its profile:
// `session up --seed agent-box/checkpoints/hour-7.json` copies it to $profile:LifeFramework/hour-7.json (the
// test runner mirrors the folder to $profile:LifeFramework/checkpoints/). Keys: cash, bank (exact amounts),
// policeRank, medicRank (rank indexes), levels {JOB: level}, standing {FACTION: points}, licences ("A,B"), gang, fund, hideout (a base door place id), vehicle, quests (comma list of quest ids turned in, #5612).
// A key that is absent leaves that part alone.
//
// A harness build only: the verb and its RPC are compiled out without -scrDefine LF_HARNESS, so a real server
// has neither, and nothing here touches a real player's save path (the values go in through the same public
// mutators play uses). The statics stay in every build because the suite (built without the define) tests
// them; `Apply` refuses outside a harness build.

//------------------------------------------------------------------------------------------------
class LF_Checkpoint
{
	static const string FEATURE = "Checkpoint";
	static const int MAX_HOUR = 35; // lf-fixed: the 0.5.0 arc runs to hour 40 and rounds start at 25, 30 and 35; a file exists for the hours the playtest rounds start from (agent-box/checkpoints)
	static const string REASON = "checkpoint";
	static const string TRUCK_LICENCE = "TRUCK_LICENCE";

	//------------------------------------------------------------------------------------------------
	//! \return The first path that holds the hour's file ($profile only: the dedicated server reads nothing else),
	//! or empty when neither seed place has it.
	static string FindFile(int hour)
	{
		string folder = "$profile:LifeFramework/checkpoints/hour-" + hour + ".json";
		if (FileIO.FileExists(folder))
			return folder;

		string flat = "$profile:LifeFramework/hour-" + hour + ".json";
		if (FileIO.FileExists(flat))
			return flat;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! \return The text of the hour's file, or empty (and an error line) when it is missing or empty.
	static string ReadHour(int hour)
	{
		if (hour < 0 || hour > MAX_HOUR)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint refused: hour %1 is outside 0 to %2", hour, MAX_HOUR));
			return "";
		}

		string path = FindFile(hour);
		if (path.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint hour %1: no file in $profile:LifeFramework (seed agent-box/checkpoints/hour-%1.json)", hour));
			return "";
		}

		FileHandle handle = FileIO.OpenFile(path, FileMode.READ);
		if (!handle)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint hour %1: %2 would not open", hour, path));
			return "";
		}

		string text;
		string line;
		while (handle.ReadLine(line) >= 0)
		{
			text += line;
		}

		handle.Close();
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: applies one checkpoint document to a character. Behind the harness gate.
	//! \return How many parts could not be applied; -1 when refused (not a harness build, no uid, bad JSON).
	static int Apply(string uid, IEntity character, string json)
	{
		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "checkpoint refused: not a LF_HARNESS build");
			return -1;
		}

		return ApplyUnchecked(uid, character, json);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: applies one checkpoint document; callers go through Apply, the suite calls this one.
	//! \return How many parts could not be applied (0 is a clean checkpoint); -1 when refused.
	static int ApplyUnchecked(string uid, IEntity character, string json)
	{
		if (Replication.IsRunning() && !Replication.IsServer())
			return -1;

		if (uid.IsEmpty() || !character)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint refused: uid '%1' character %2", uid, character));
			return -1;
		}

		JsonLoadContext ctx = new JsonLoadContext(false);
		if (json.IsEmpty() || !ctx.LoadFromString(json))
		{
			LF_Debug.Error(FEATURE, "checkpoint refused: the file is not valid JSON");
			return -1;
		}

		int failed;
		failed += ApplyCash(ctx, uid, character);
		failed += ApplyBank(ctx, uid);
		failed += ApplyLevels(ctx, uid);
		failed += ApplyStanding(ctx, uid);
		failed += ApplyRanks(ctx, uid);
		failed += ApplyLicences(ctx, uid, character);
		failed += ApplyGang(ctx, uid, character);
		failed += ApplyQuests(ctx, uid, character);
		failed += ApplyHideout(ctx, uid);
		failed += ApplyVehicle(ctx, uid);

		LF_Debug.Info(FEATURE, string.Format("checkpoint applied to %1: cash %2, bank %3, %4 part(s) failed", uid, LF_MoneyUtils.GetCash(character), BankOf(uid), failed));
		return failed;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True and the int at `key` of the open object; false when it is absent or not a number.
	protected static bool ReadInt(notnull JsonLoadContext ctx, string key, out int value)
	{
		if (LF_ConfigReader.KindOf(ctx, key) != LF_EConfigJsonKind.NUMBER)
			return false;

		return ctx.ReadValue(key, value);
	}

	//------------------------------------------------------------------------------------------------
	protected static int BankOf(string uid)
	{
		LF_BankAccount bank = LF_ATMManager.GetOrCreate(uid);
		if (!bank)
			return -1;

		return bank.GetBalance();
	}

	//------------------------------------------------------------------------------------------------
	//! Carried cash to exactly `cash`. The playtest top-up tick leaves it alone from then on.
	protected static int ApplyCash(notnull JsonLoadContext ctx, string uid, IEntity character)
	{
		int cash;
		if (!ReadInt(ctx, "cash", cash) || cash < 0)
			return 0;

		LF_DebugMoneyTopUp.HoldCash(uid);
		int have = LF_MoneyUtils.GetCash(character);
		if (have > cash)
			LF_MoneyUtils.RemoveCash(character, have - cash, REASON);
		else if (have < cash)
			LF_MoneyUtils.AddCash(character, cash - have, REASON);

		if (LF_MoneyUtils.GetCash(character) != cash)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint cash: wanted %1, the body holds %2 (no room for it?)", cash, LF_MoneyUtils.GetCash(character)));
			return 1;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The bank balance to exactly `bank`, through deposit and withdraw so the ledger stays whole.
	protected static int ApplyBank(notnull JsonLoadContext ctx, string uid)
	{
		int bank;
		if (!ReadInt(ctx, "bank", bank) || bank < 0)
			return 0;

		LF_BankAccount account = LF_ATMManager.GetOrCreate(uid);
		if (!account)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint bank: no account for %1", uid));
			return 1;
		}

		int have = account.GetBalance();
		if (have > bank)
			account.Withdraw(have - bank, REASON);
		else if (have < bank)
			account.Deposit(bank - have, REASON);

		if (account.GetBalance() != bank)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint bank: wanted %1, the account holds %2", bank, account.GetBalance()));
			return 1;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Every job in `levels` to its level (the XP that reaches it; the daily cap is skipped and not booked). A job
	//! with no track in this build's jobs config is logged and counted as failed, never a VME.
	protected static int ApplyLevels(notnull JsonLoadContext ctx, string uid)
	{
		array<string> jobs = {};
		if (LF_ConfigReader.KindOf(ctx, "levels") != LF_EConfigJsonKind.OBJECT || !LF_ConfigReader.ListKeys(ctx, "levels", jobs))
			return 0;

		int failed;
		if (!ctx.StartObject("levels"))
			return 1;

		foreach (string job : jobs)
		{
			int level;
			if (!ReadInt(ctx, job, level))
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint levels: '%1' is not a number", job));
				failed++;
				continue;
			}

			if (LF_JobLevels.SetLevelUnchecked(uid, job, level) < 0)
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint levels: %1 level %2 did not apply", job, level));
				failed++;
			}
		}

		ctx.EndObject();
		return failed;
	}

	//------------------------------------------------------------------------------------------------
	//! Standing with each faction in `standing` to exactly that many points (the harness set, not an award).
	protected static int ApplyStanding(notnull JsonLoadContext ctx, string uid)
	{
		array<string> factions = {};
		if (LF_ConfigReader.KindOf(ctx, "standing") != LF_EConfigJsonKind.OBJECT || !LF_ConfigReader.ListKeys(ctx, "standing", factions))
			return 0;

		int failed;
		if (!ctx.StartObject("standing"))
			return 1;

		foreach (string faction : factions)
		{
			int points;
			if (!ReadInt(ctx, faction, points) || !LF_Reputation.FactionDef(faction))
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint standing: '%1' is not a faction with a number", faction));
				failed++;
				continue;
			}

			LF_Reputation.HarnessSet(uid, faction, points);
		}

		ctx.EndObject();
		return failed;
	}

	//------------------------------------------------------------------------------------------------
	//! Police and medic rank indexes, kept inside the shipped ladders. A rank 0 with no account stays as it is.
	protected static int ApplyRanks(notnull JsonLoadContext ctx, string uid)
	{
		int police = -1;
		int medic = -1;
		ReadInt(ctx, "policeRank", police);
		ReadInt(ctx, "medicRank", medic);
		if (police < 0 && medic < 0)
			return 0;

		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account;
		if (manager)
			account = manager.GetAccount(uid);

		if (!account && (police > 0 || medic > 0))
			account = LF_PlayerAccountManager.GetOrCreate(uid);

		if (!account)
			return 0;

		if (police >= 0)
			account.SetPoliceRank(LF_Utils.MinInt(police, LF_PoliceRanks.TopRank()));

		if (medic >= 0)
			account.SetMedicRank(LF_Utils.MinInt(medic, LF_MedicRanks.TopRank()));

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Unlocks every licence named in the comma list that the character does not hold yet; starter licences stay.
	protected static int ApplyLicences(notnull JsonLoadContext ctx, string uid, IEntity character)
	{
		string list;
		if (LF_ConfigReader.KindOf(ctx, "licences") != LF_EConfigJsonKind.STRING || !ctx.ReadValue("licences", list))
			return 0;

		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(character);
		array<string> names = {};
		list.Split(",", names, true);
		if (!licences)
			return names.Count();

		int failed;
		foreach (string name : names)
		{
			string upper = name.Trim();
			upper.ToUpper();
			// The truck licence is a progression flag, not an LF_ELicenseType (LF_DrivingCheck).
			if (upper == TRUCK_LICENCE)
			{
				LF_Progression.NoteFlag(uid, LF_DrivingCheck.LICENCE_FLAG);
				continue;
			}

			LF_ELicenseType licence;
			if (!LF_ItemCatalogue.ParseLicence(upper, licence))
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint licences: '%1' is not a licence name", name));
				failed++;
				continue;
			}

			if (!licences.HasLicense(licence) && !licences.UnlockLicense(licence, true))
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint licences: %1 did not unlock", upper));
				failed++;
			}
		}

		return failed;
	}

	//------------------------------------------------------------------------------------------------
	//! The id the organization register knows the character by: the active character of the account, or the uid
	//! when the account has none (a bare test body; logged).
	protected static string GangCharacterId(string uid)
	{
		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account;
		if (manager)
			account = manager.GetAccount(uid);

		LF_PlayerCharacter persona;
		if (account)
			persona = account.GetActiveCharacter();

		if (persona && !persona.GetId().IsEmpty())
			return persona.GetId();

		LF_Debug.Warn(FEATURE, string.Format("checkpoint gang: %1 has no active character; the gang uses the uid as its member id", uid));
		return uid;
	}

	//------------------------------------------------------------------------------------------------
	//! The gang the file names, founded by the character (rank Leader) when it is not in one yet, and its fund set to
	//! exactly `fund`. No gang in the file, or a fund with no gang, is logged and skipped. A character already in a
//! gang (another one, or this one as a member) skips the part with a warning and is not counted as failed.
	protected static int ApplyGang(notnull JsonLoadContext ctx, string uid, IEntity character)
	{
		string name;
		bool hasName = LF_ConfigReader.KindOf(ctx, "gang") == LF_EConfigJsonKind.STRING && ctx.ReadValue("gang", name) && !name.Trim().IsEmpty();
		int fund;
		bool hasFund = ReadInt(ctx, "fund", fund) && fund >= 0;
		if (!hasName)
		{
			if (hasFund)
			{
				LF_Debug.Warn(FEATURE, "checkpoint gang: the file has a fund but no gang name; both skipped");
				return 1;
			}

			LF_Debug.Info(FEATURE, "checkpoint gang: the file names no gang; skipped");
			return 0;
		}

		string characterId = GangCharacterId(uid);
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
		{
			// A second checkpoint character (client 2) joins the crew the first one founded (#5612). It is a member,
			// not the leader, so the fund stays the leader's figure.
			LF_Organization existing = LF_OrganizationManager.FindByName(name);
			if (existing)
			{
				if (!LF_OrganizationManager.JoinDirect(existing.GetId(), characterId, LF_OrganizationManager.RANK_MEMBER))
				{
					LF_Debug.Error(FEATURE, string.Format("checkpoint gang: '%1' exists but the character could not join it", name));
					return 1;
				}

				LF_Debug.Info(FEATURE, string.Format("checkpoint gang: joined the existing '%1' as a member; its fund is left to its leader", existing.GetName()));
				return 0;
			}

			org = LF_OrganizationManager.Create(characterId, name);
			if (!org)
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint gang: '%1' could not be founded (name taken or refused)", name));
				return 1;
			}
		}
		else if (LF_OrgRules.NameKey(org.GetName()) != LF_OrgRules.NameKey(name))
		{
			// Skipped, not failed: the character is in a gang already, so there is nothing to found or join. A real
			// failure (a gang that could not be founded or joined) stays an error and counts.
			LF_Debug.Warn(FEATURE, string.Format("checkpoint gang: the character already belongs to '%1', not '%2'; the gang and its fund are left alone", org.GetName(), name));
			return 0;
		}

		if (org.GetRankId(characterId) != LF_OrganizationConfig.RANK_FOUNDER)
		{
			LF_Debug.Warn(FEATURE, string.Format("checkpoint gang: the character is in '%1' but does not lead it; the fund is left alone", org.GetName()));
			return 0;
		}

		if (!hasFund)
		{
			LF_Debug.Info(FEATURE, "checkpoint gang: the file has no fund; the fund is left alone");
			return 0;
		}

		org.SetFund(fund);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The quests a player at that hour has turned in (#5612): `quests` is a comma list of quest ids (the pack's
	//! arrival chain). Each is marked turned in the way a real turn-in saves it (LF_Progression) and on the
	//! character's log; a quest that hands over the ID card also puts the card in the pockets, so the clerk's papers
	//! are done and F2 "What to do next" lists its rows. No reward is paid twice: cash and levels are the file's own.
	//! A quest id no giver in this world defines is logged and kept (not a failed part).
	protected static int ApplyQuests(notnull JsonLoadContext ctx, string uid, IEntity character)
	{
		string list;
		if (LF_ConfigReader.KindOf(ctx, "quests") != LF_EConfigJsonKind.STRING || !ctx.ReadValue("quests", list))
			return 0;

		LF_QuestManager manager = LF_QuestManager.GetInstance();
		if (!manager)
		{
			LF_Debug.Error(FEATURE, "checkpoint quests: no quest manager in this world");
			return 1;
		}

		array<string> names = {};
		list.Split(",", names, true);
		array<string> turnedIn = {};
		bool wantsCard;
		int failed;
		foreach (string name : names)
		{
			string questId = name.Trim();
			if (questId.IsEmpty())
				continue;

			// A world whose givers lack one of the ids (the core clerk has no apples step) keeps the turn-in, as a
			// loaded save does for a giver that may come back (LF_QuestTrackerComponent.RestoreTurnedIn).
			LF_QuestDefinition def = manager.GetDefinition(questId);
			if (!def)
				LF_Debug.Warn(FEATURE, string.Format("checkpoint quests: no giver in this world defines '%1'; the turn-in is kept anyway", questId));

			LF_Progression.NoteTurnedIn(uid, questId);
			turnedIn.Insert(questId);
			if (def && def.m_bRewardIdCard)
				wantsCard = true;
		}

		LF_QuestTrackerComponent tracker = LF_Component<LF_QuestTrackerComponent>.Find(character);
		if (tracker)
			tracker.RestoreTurnedIn(turnedIn);
		else
			LF_Debug.Warn(FEATURE, "checkpoint quests: the character has no quest tracker; the turn-ins are saved but not on its log");

		if (wantsCard)
		{
			LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
			LF_PlayerAccount account;
			if (accounts)
				account = accounts.GetAccount(uid);

			if (!account || !account.GetActiveCharacter())
			{
				LF_Debug.Error(FEATURE, string.Format("checkpoint quests: %1 has no registered character to print an ID card for", uid));
				failed++;
			}
			else
			{
				// False when the card is already carried: the same card, no second one.
				LF_QuestRewards.HandIdCard(character, account);
			}
		}

		string cardNote;
		if (wantsCard)
			cardNote = ", ID card issued";

		LF_Debug.Info(FEATURE, string.Format("checkpoint quests: %1 turned in %2 quest(s)%3", uid, turnedIn.Count(), cardNote));
		return failed;
	}

	//------------------------------------------------------------------------------------------------
	//! The base site the file's `hideout` names (a place id, #5239) leased to the character's gang through the
	//! public lease call, rent paid for today, the fund left at the figure the file set. A site the gang already
	//! holds has its rent paid up to today again; a site another gang holds is a failure. A world that places no
	//! base door with that id (the still barn before its town pass) is logged and skipped, not failed.
	protected static int ApplyHideout(notnull JsonLoadContext ctx, string uid)
	{
		string hideoutId;
		if (LF_ConfigReader.KindOf(ctx, "hideout") != LF_EConfigJsonKind.STRING || !ctx.ReadValue("hideout", hideoutId) || hideoutId.Trim().IsEmpty())
			return 0;

		hideoutId = hideoutId.Trim();
		if (!LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, hideoutId))
		{
			LF_Debug.Warn(FEATURE, string.Format("checkpoint hideout: this world places no base door '%1'; the lease is skipped", hideoutId));
			return 0;
		}

		string characterId = GangCharacterId(uid);
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint hideout: %1 is in no gang, so '%2' cannot be leased (the file needs a gang)", uid, hideoutId));
			return 1;
		}

		int now = System.GetUnixTime();
		string holder = LF_HideoutRegistry.HolderOf(hideoutId);
		if (holder == org.GetId())
		{
			// Already ours: the rent is paid for today again, no charge and no unpaid days.
			LF_HideoutRent.Start(hideoutId, org.GetId(), now);
			LF_Debug.Info(FEATURE, string.Format("checkpoint hideout: %1 already holds %2; rent paid for today", org.GetName(), hideoutId));
			return 0;
		}

		if (!holder.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint hideout: %1 is held by %2, not %3", hideoutId, holder, org.GetName()));
			return 1;
		}

		// The lease takes the first day from the fund; the checkpoint's fund is the figure after it.
		int fund = org.GetFund();
		int cost = LF_HideoutRent.LeaseCost(org.GetId());
		if (fund < cost)
			org.SetFund(cost);

		if (!LF_OrgHideoutLease.Lease(characterId, hideoutId, now))
		{
			org.SetFund(fund);
			LF_Debug.Error(FEATURE, string.Format("checkpoint hideout: the lease of %1 was refused (%2)", hideoutId, LF_HideoutRegistry.GetLastRefusal()));
			return 1;
		}

		org.SetFund(fund);
		LF_Debug.Info(FEATURE, string.Format("checkpoint hideout: %1 leases %2, rent paid for today, fund %3", org.GetName(), hideoutId, fund));
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the file's vehicle (a short catalogue name: S105, UAZ469, UAZ452, S1203) in the character's garage as a
	//! stored record, once: a second apply with the same vehicle already parked adds nothing.
	protected static int ApplyVehicle(notnull JsonLoadContext ctx, string uid)
	{
		string wanted;
		if (LF_ConfigReader.KindOf(ctx, "vehicle") != LF_EConfigJsonKind.STRING || !ctx.ReadValue("vehicle", wanted) || wanted.Trim().IsEmpty())
		{
			LF_Debug.Info(FEATURE, "checkpoint vehicle: the file names no vehicle; skipped");
			return 0;
		}

		ResourceName prefab = CatalogPrefab(wanted.Trim());
		if (prefab.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint vehicle: '%1' is not a vehicle name (S105, UAZ469, UAZ452, S1203, UH1H)", wanted));
			return 1;
		}

		// The hangar's helicopter counts as parked too (the town garage list leaves it out).
		foreach (LF_VehicleRecord parked : LF_VehicleOwnership.StoredFor(uid, true))
		{
			if (parked && LF_Utils.SamePrefab(parked.m_sPrefab, prefab))
				return 0;
		}

		string shopId;
		string spawnPrefab = prefab;
		string nameKey;
		LF_VehicleOffer offer = LF_VehicleLotComponent.FindOfferOnAnyLot(prefab, shopId);
		if (offer)
		{
			spawnPrefab = offer.GetSpawnPrefab();
			nameKey = offer.GetNameKey();
		}
		else
		{
			// The hangar's helicopter has no lot in a world with no hangar pad (DebugWorld): the config row still names it.
			LF_VehicleOffer hangarOffer = LF_HangarPad.OfferFor(LF_HangarPad.DEFAULT_LOT_ID);
			if (hangarOffer && LF_Utils.SamePrefab(hangarOffer.GetPrefab(), prefab))
			{
				offer = hangarOffer;
				shopId = LF_HangarPad.DEFAULT_LOT_ID;
				spawnPrefab = offer.GetSpawnPrefab();
				nameKey = offer.GetNameKey();
			}
			else
			{
				LF_Debug.Warn(FEATURE, string.Format("checkpoint vehicle: no lot in this world offers %1; parked by prefab alone", wanted));
			}
		}

		// A hangar helicopter takes no town garage slot.
		if (shopId != LF_HangarPad.DEFAULT_LOT_ID && LF_GarageSlots.UsedBy(uid) >= LF_GarageSlots.CapOf(uid))
		{
			LF_Debug.Error(FEATURE, string.Format("checkpoint vehicle: %1 has no free garage slot for %2", uid, wanted));
			return 1;
		}

		string vehicleId = PersistenceIdUtils.Generate();
		string plate = LF_LicensePlateRegistry.Issue(new LF_LicensePlateGeneratorGeneric(), vehicleId);
		if (!LF_VehicleOwnership.Register(vehicleId, uid, vehicleId, prefab, spawnPrefab, shopId, plate, nameKey, true))
			return 1;

		// Stored, as a loaded save would have it; the garage hands out a fresh key to the owner.
		LF_VehicleRecord record = LF_VehicleOwnership.Export(vehicleId);
		if (!record)
			return 1;

		record.m_bStored = true;
		LF_VehicleOwnership.Apply(record);
		LF_Debug.Info(FEATURE, string.Format("checkpoint vehicle: %1 plate=%2 parked in the garage of %3", wanted, plate, uid));
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName CatalogPrefab(string name)
	{
		string upper = name;
		upper.ToUpper();
		if (upper == "S105")
			return LF_VehicleCatalog.S105;
		if (upper == "UAZ469")
			return LF_VehicleCatalog.UAZ469;
		if (upper == "UAZ452")
			return LF_VehicleCatalog.UAZ452;
		if (upper == "S1203")
			return LF_VehicleCatalog.S1203;
		// The civil UH-1H the pack's hangar sells (LF_Hangar_Everon1989.conf m_Prefab); the offer lookup gives its lot.
		if (upper == "UH1H")
			return "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";

		return "";
	}
}

#ifdef LF_HARNESS
//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "checkpoint")
			return super.Handle(cmd);

		if (cmd.Arg1.IsEmpty() || (cmd.Arg1.ToInt() == 0 && cmd.Arg1 != "0"))
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "checkpoint <hour 0-" + LF_Checkpoint.MAX_HOUR + ">");
			return true;
		}

		int hour = cmd.Arg1.ToInt();
		if (hour < 0 || hour > LF_Checkpoint.MAX_HOUR)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "checkpoint hour " + hour + " is outside 0 to " + LF_Checkpoint.MAX_HOUR);
			return true;
		}

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no player controller");
			return true;
		}

		controller.LF_AskCheckpoint(hour);
		LF_AgentHarness.Answer(cmd.Id, "ok", "asked for the hour " + hour + " checkpoint (the verdict is the [LFDebug:Checkpoint] line)");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void LF_AskCheckpoint(int hour)
	{
		if (Replication.IsServer())
			RpcAsk_LF_Checkpoint(hour);
		else
			Rpc(RpcAsk_LF_Checkpoint, hour);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_Checkpoint(int hour)
	{
		// Compiled only in a LF_HARNESS build, where this check is open; the dev gate stays the one door.
		IEntity character = GetControlledEntity();
		if (!LF_DevGate.CheckHarnessRequest(character, "checkpoint"))
			return;

		string json = LF_Checkpoint.ReadHour(hour);
		if (json.IsEmpty())
			return;

		string uid = LF_Utils.GetPlayerUID(GetPlayerId());
		LF_Checkpoint.Apply(uid, character, json);
	}
}
#endif
