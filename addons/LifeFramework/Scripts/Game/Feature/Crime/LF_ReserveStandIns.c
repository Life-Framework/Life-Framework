// LF_ReserveStandIns.c - harness actors for the reserve run (#5900). A full run needs four robbers of one gang and police
// weight 3 online at once; a two-client proof session cannot be seven people. The harness verb
//   addactors crew <n>            n stand-in robbers beside the asker, in the asker's gang
//   addactors police <n> [rank]   n stand-in officers on duty (rank index, default 0) beside the asker
//   addactors truck               the getaway truck beside the asker (spawned once, unowned, on the capacity ladder;
//                                 asked again it stays where it is: a truck set down among people knocks them down)
//   addactors truckaway <m>       sets that truck m meters east: the stand-in for the drive out of the depot
//   addactors truckhere           sets that truck beside the asker: the stand-in for the drive to the safe place
//   addactors unbox               takes one cash box out of that truck's trunk (the asker in reach) and sets it down
//                                 at the asker's feet: the stand-in for the inventory screen (#5900 follow-up)
//   addactors clear               deletes every stand-in and the truck
// spawns plain characters on the server in a LF_HARNESS build only, behind the dev gate (LF_DevGate.CheckHarnessRequest).
// LF_ReserveJob counts a
// stand-in robber near the starter as a crew member (as armed) and a stand-in officer in the police weight; the run
// watches the stand-in robbers like the players. Nothing else sees them. A live server (no LF_HARNESS define) never
// fills this registry, administrators included: the only writer is the verb.

//------------------------------------------------------------------------------------------------
class LF_ReserveStandIns
{
	static const string FEATURE = "Reserve";
	static const string VERB = "addactors";
	static const ResourceName CHARACTER_PREFAB = "{9B5BB216CC7FF18E}Prefabs/Characters/Core/Character_Roleplay.et";
	static const int MAX_PER_ASK = 8; // lf-fixed: harness guard, not a gameplay number
	static const float RING_M = 8; // lf-fixed: how far from the asker the stand-ins stand: inside the 15 m crew radius, clear of the truck
	//! The getaway truck `addactors truck` sets beside the asker: the core M923A1 transport, the truck rung of the capacity
	//! ladder with the "Load into the trunk" row (the pack's ladder Ural is pack data the core cannot name).
	static const ResourceName TRUCK_PREFAB = "{E1A923BE1A000001}Prefabs/Vehicles/Wheeled/M923A1/EL_M923A1_transport.et";
	static const float TRUCK_BESIDE_M = 3; // lf-fixed: the truck's side well inside the 3 m load reach

	protected static ref array<EntityID> s_aCrew;
	protected static ref array<string> s_aCrewGang;
	protected static ref array<EntityID> s_aPolice;
	protected static ref array<int> s_aPoliceRank;
	protected static EntityID s_TruckId;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_TruckId = EntityID.INVALID;
		s_aCrew = null;
		s_aCrewGang = null;
		s_aPolice = null;
		s_aPoliceRank = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the lists on first use (no static initializer).
	protected static void Ensure()
	{
		if (s_aCrew)
			return;

		s_aCrew = {};
		s_aCrewGang = {};
		s_aPolice = {};
		s_aPoliceRank = {};
	}

	//------------------------------------------------------------------------------------------------
	//! Registers \p body as a stand-in robber of \p gangId. Server; the harness verb and tests.
	static void AddCrew(IEntity body, string gangId)
	{
		Ensure();
		if (!body || gangId.IsEmpty())
			return;

		s_aCrew.Insert(body.GetID());
		s_aCrewGang.Insert(gangId);
	}

	//------------------------------------------------------------------------------------------------
	//! Registers \p body as a stand-in officer on duty at \p rank. Server; the harness verb and tests.
	static void AddPolice(IEntity body, int rank)
	{
		Ensure();
		if (!body)
			return;

		s_aPolice.Insert(body.GetID());
		s_aPoliceRank.Insert(LF_Utils.MaxInt(0, rank));
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity Find(EntityID id)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(id);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Able(IEntity body)
	{
		return body && LF_Utils.IsAliveState(body) && !LF_Restraint.IsRestrained(body);
	}

	//------------------------------------------------------------------------------------------------
	//! The able stand-in robbers of \p gangId within \p radius of \p origin; their ids go to \p outIds.
	static int CrewNear(string gangId, vector origin, float radius, notnull array<EntityID> outIds)
	{
		Ensure();
		int count;
		foreach (int i, EntityID id : s_aCrew)
		{
			if (s_aCrewGang[i] != gangId)
				continue;

			IEntity body = Find(id);
			if (!Able(body) || vector.Distance(body.GetOrigin(), origin) > radius)
				continue;

			outIds.Insert(id);
			count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Appends the ranks of the able stand-in officers to \p ranks.
	static void PoliceRanks(notnull array<int> ranks)
	{
		Ensure();
		foreach (int i, EntityID id : s_aPolice)
		{
			if (Able(Find(id)))
				ranks.Insert(s_aPoliceRank[i]);
		}
	}

	//------------------------------------------------------------------------------------------------
	static int CrewCount()
	{
		Ensure();
		return s_aCrew.Count();
	}

	//------------------------------------------------------------------------------------------------
	static int PoliceCount()
	{
		Ensure();
		return s_aPolice.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: spawns one plain character \p index of a ring around \p asker. Null (logged) on a failure.
	protected static IEntity SpawnBeside(IEntity asker, int index, int ringSize)
	{
		Resource res = Resource.Load(CHARACTER_PREFAB);
		if (!res || !res.IsValid())
		{
			LF_Debug.Error(FEATURE, "stand-in character prefab does not load: " + CHARACTER_PREFAB);
			return null;
		}

		float angle = Math.PI2 * index / LF_Utils.MaxInt(1, ringSize); // lf-float: an angle
		vector pos = asker.GetOrigin() + Vector(Math.Cos(angle) * RING_M, 0.1, Math.Sin(angle) * RING_M);
		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = pos;
		IEntity body = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!body)
			LF_Debug.Error(FEATURE, "stand-in character did not spawn");

		return body;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, behind the dev gate: the verb's work. \return "ok ..." or "error <reason>".
	static string Apply(IEntity asker, string kind, int count, int rank)
	{
		if (!asker)
			return "error no_character";

		// Harness builds only: an administrator on a live server cannot fake a crew, the police or a truck.
		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "addactors refused: not a LF_HARNESS build");
			return "error not_harness_build";
		}

		if (kind == "clear")
		{
			int removed = Clear();
			return "ok cleared " + removed;
		}

		if (kind == "truck")
			return SpawnTruck(asker);

		if (kind == "truckaway")
			return MoveTruck(count);

		if (kind == "truckhere")
			return TruckHere(asker);

		if (kind == "unbox")
			return Unbox(asker);

		if (count < 1 || count > MAX_PER_ASK)
			return "error bad_count";

		string gangId;
		if (kind == "crew")
		{
			gangId = LF_OrgWarKills.OrgIdOfUid(LF_Utils.GetPlayerUid(asker));
			if (gangId.IsEmpty())
				return "error no_gang";
		}
		else if (kind != "police")
		{
			return "error bad_kind";
		}

		int made;
		for (int i = 0; i < count; i++)
		{
			IEntity body = SpawnBeside(asker, CrewCount() + PoliceCount() + i, MAX_PER_ASK);
			if (!body)
				continue;

			if (kind == "crew")
				AddCrew(body, gangId);
			else
				AddPolice(body, rank);

			made++;
		}

		LF_Debug.Info(FEATURE, string.Format("stand-ins added: %1 %2 (gang '%3', rank %4); crew %5, police %6", made, kind, gangId, rank, CrewCount(), PoliceCount()));
		if (made < count)
			return "error spawned " + made + " of " + count;

		return string.Format("ok %1 %2 (crew %3, police %4)", made, kind, CrewCount(), PoliceCount());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a getaway truck (the Ural, on the capacity ladder) beside \p asker, unlocked and unowned.
	protected static string SpawnTruck(IEntity asker)
	{
		// One truck, never moved among people: a truck set down on top of a crowd knocks them down.
		IEntity existing = Find(s_TruckId);
		if (existing)
			return "ok truck at " + existing.GetOrigin().ToString();

		Resource res = Resource.Load(TRUCK_PREFAB);
		if (!res || !res.IsValid())
		{
			LF_Debug.Error(FEATURE, "stand-in truck prefab does not load: " + TRUCK_PREFAB);
			return "error no_prefab";
		}

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		LF_ParkAtHarness.BesideTransform(asker, TRUCK_BESIDE_M, params.Transform);
		IEntity truck = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!truck)
		{
			LF_Debug.Error(FEATURE, "stand-in truck did not spawn");
			return "error not_spawned";
		}

		s_TruckId = truck.GetID();
		LF_Debug.Info(FEATURE, string.Format("stand-in truck at %1", truck.GetOrigin()));
		return "ok truck at " + truck.GetOrigin().ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the stand-in for the drive away: the truck is set \p metres east of where it stands.
	protected static string MoveTruck(int metres)
	{
		IEntity truck = Find(s_TruckId);
		if (!truck)
			return "error no_truck";

		if (metres < 1 || metres > 5000)
			return "error bad_metres";

		vector transform[4];
		truck.GetWorldTransform(transform);
		vector to = transform[3] + Vector(metres, 0, 0);
		to[1] = GetGame().GetWorld().GetSurfaceY(to[0], to[2]) + 0.5;
		transform[3] = to;
		LF_ParkAtHarness.SetCar(truck, transform);
		LF_Debug.Info(FEATURE, string.Format("stand-in truck driven %1 m to %2", metres, to));
		return "ok truck at " + to.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the stand-in for driving the truck to where \p asker stands (the safe place): the truck is set beside
	//! them, as `addactors truck` first set it.
	protected static string TruckHere(IEntity asker)
	{
		IEntity truck = Find(s_TruckId);
		if (!truck)
			return "error no_truck";

		vector transform[4];
		LF_ParkAtHarness.BesideTransform(asker, TRUCK_BESIDE_M, transform);
		LF_ParkAtHarness.SetCar(truck, transform);
		LF_Debug.Info(FEATURE, string.Format("stand-in truck driven to %1", transform[3]));
		return "ok truck at " + transform[3].ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the stand-in for a player taking a cash box out of the truck's trunk in the inventory screen: one box
	//! leaves the trunk and is set down at \p asker's feet. The asker must stand within the trunk's reach.
	protected static string Unbox(IEntity asker)
	{
		IEntity truck = Find(s_TruckId);
		if (!truck)
			return "error no_truck";

		if (!LF_VehicleLoad.InReach(asker, truck))
			return "error out_of_reach";

		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(truck);
		if (!trunk)
			return "error no_trunk";

		array<IEntity> items = {};
		trunk.GetItems(items);
		IEntity box;
		foreach (IEntity item : items)
		{
			if (LF_ReserveCashBox.IsBox(item))
			{
				box = item;
				break;
			}
		}

		if (!box)
			return "error no_box";

		InventoryItemComponent inventoryItem = LF_Component<InventoryItemComponent>.Find(box);
		InventoryStorageSlot slot;
		if (inventoryItem)
			slot = inventoryItem.GetParentSlot();

		if (!slot || !trunk.TryRemoveItemFromStorage(box, slot.GetStorage()))
		{
			LF_Debug.Warn(FEATURE, "stand-in unbox refused: the trunk did not let the box go");
			return "error not_removed";
		}

		// At the asker's own height (a barn floor is above the terrain), and the move told to the clients, whose
		// "Open the cash box" row looks for the box where they see it.
		vector previous = box.GetOrigin();
		vector transform[4];
		LF_ParkAtHarness.BesideTransform(asker, 1, transform);
		vector at = transform[3];
		at[1] = asker.GetOrigin()[1] + 0.3;
		box.SetOrigin(at);
		box.Update();
		RplComponent rpl = RplComponent.Cast(box.FindComponent(RplComponent));
		if (rpl)
			rpl.ForceNodeMovement(previous);
		LF_Debug.Info(FEATURE, string.Format("stand-in unbox: a cash box of the run of day %1 taken out of the truck, set down at %2", LF_ReserveCashBox.RunOf(box), at));
		return "ok box at " + at.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: deletes every stand-in. \return How many were deleted.
	static int Clear()
	{
		Ensure();
		int removed;
		array<EntityID> all = {};
		all.InsertAll(s_aCrew);
		all.InsertAll(s_aPolice);
		all.Insert(s_TruckId);
		foreach (EntityID id : all)
		{
			IEntity body = Find(id);
			if (!body)
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(body);
			removed++;
		}

		ResetStatics();
		LF_Debug.Info(FEATURE, string.Format("stand-ins cleared: %1", removed));
		return removed;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveStandIns' statics (LF_StaticReset finds it by reflection).
class LF_ReserveStandIns_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveStandIns";
	}

	override void Apply()
	{
		LF_ReserveStandIns.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_ReserveStandIns.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		int rank = 0;
		if (!cmd.Arg3.IsEmpty())
			rank = cmd.Arg3.ToInt();

		local.LF_AskReserveActors(cmd.Id, cmd.Arg1, cmd.Arg2.ToInt(), rank);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `addactors`: this character asks the server for reserve stand-ins, behind the dev gate.
	void LF_AskReserveActors(int commandId, string kind, int count, int rank)
	{
		if (Replication.IsServer())
		{
			LF_ApplyReserveActors(commandId, kind, count, rank, LF_DevGate.CheckHarnessRequest(this, LF_ReserveStandIns.VERB));
			return;
		}

		Rpc(RpcAsk_LF_ReserveActors, commandId, kind, count, rank);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_ReserveActors(int commandId, string kind, int count, int rank)
	{
		LF_ApplyReserveActors(commandId, kind, count, rank, LF_DevGate.CheckHarnessRequest(this, LF_ReserveStandIns.VERB));
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyReserveActors(int commandId, string kind, int count, int rank, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_ReserveStandIns.Apply(this, kind, count, rank);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}
