// Server-side stand, use, and state for the agent harness. The client names an
// entity that already exists in the loaded world; the server moves only the
// requesting player's character to just beside it. That is how a play session
// reaches a DebugWorld layer without injecting movement keys. The interaction
// that follows still goes through the normal action checks. Every RPC here
// passes LF_DevGate first: the debug game mode opts in, otherwise
// administrators only. On a dedicated server the result goes back to the
// asking client over an owner RPC, so a refusal is never a silent timeout.

// A body posed 18 m up lands in about 2 s; the last pose of a shot is
// reapplied 0.7 s after the first.
// lf-fixed: agent harness only, never a player-facing value
const int LF_HARNESS_POSE_SAFE_MS = 8000;
// A stand across the island waits this long for the target to stream in to the client: about 11 s
// on a lowspec client after a 2.7 km jump. Under the harness's 25 s stand timeout (STAND_TIMEOUT_MS in
// agent-box/harness.mjs), so a miss comes back as target_not_streamed, not a timeout.
const int LF_HARNESS_STREAM_TICK_MS = 100; // lf-fixed: harness poll step, not a game value
const int LF_HARNESS_STREAM_WAIT_MS = 20000; // lf-fixed: under the harness 25 s stand timeout

modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! \param commandId Result id the harness is waiting on.
	//! \param entityName World entity to stand beside. Resolved on the server.
	//! param side e (default), w, n or s: which side of the entity to stand on, facing it.
	void LF_AskHarnessStand(int commandId, string entityName, string side = "e")
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessStand(commandId, entityName, true, side);
			return;
		}

		Rpc(RpcAsk_LF_HarnessStand, commandId, entityName, side);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessStand(int commandId, string entityName, string side)
	{
		// A client could otherwise teleport itself or fire an action out of reach.
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "stand");
		LF_ApplyHarnessStand(commandId, entityName, gateOpen, side);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessStand(int commandId, string entityName, bool gateOpen, string side)
	{
		vector destination;
		string error = LF_AgentHarness.ServerStand(this, entityName, gateOpen, destination, side);
		if (!error.IsEmpty())
		{
			LF_HarnessReply(commandId, "error", error);
			return;
		}

		// A remote client owns its character's movement and overwrites a server-side move on
		// its next update, so the owner moves (vanilla SCR_PlayersManagerEditorComponent does
		// the same). The listen host's own character is local.
		if (LF_Utils.GetLocalCharacter() == this)
		{
			LF_MoveHarnessBody(destination, LF_AgentHarness.LastStandYaw());
			LF_HarnessReply(commandId, "ok", entityName);
			return;
		}

		Rpc(RpcDo_LF_HarnessStand, commandId, entityName, destination, LF_AgentHarness.LastStandYaw(), LF_AgentHarness.LastStandTarget());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_HarnessStand(int commandId, string entityName, vector destination, float yaw, RplId target)
	{
		LF_MoveHarnessBody(destination, yaw);
		LF_AwaitHarnessStandTarget(commandId, entityName, target, System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: a stand far from where the body was lands before the server has streamed the target to
	//! this client. A player walking up always sees the NPC; a teleported one does not for a second or
	//! more, and a `use` in that gap finds no action here (#4611). Stand answers once the target exists
	//! on this client, so the next command acts on what a player standing there would see.
	protected void LF_AwaitHarnessStandTarget(int commandId, string entityName, RplId target, int sinceMs)
	{
		// Wall-clock: a loaded client runs the call queue late, so counting ticks overran the harness timeout.
		int waitedMs = System.GetTickCount() - sinceMs;
		if (!target.IsValid() || LF_NetworkUtils.FindEntityByRplId(target))
		{
			if (waitedMs > 0)
				LF_Debug.Log("AgentHarness", string.Format("stand: %1 streamed in after %2 ms", entityName, waitedMs));

			LF_AgentHarness.Reply(commandId, "ok", entityName);
			return;
		}

		if (waitedMs >= LF_HARNESS_STREAM_WAIT_MS)
		{
			LF_Debug.Warn("AgentHarness", string.Format("stand: %1 did not stream in to this client within %2 ms", entityName, LF_HARNESS_STREAM_WAIT_MS));
			// The body was teleported before the wait: the reply must not read as "did not move" (#5578).
			LF_AgentHarness.Reply(commandId, "error", "target_not_streamed (the body already moved to the spot; wait and ask again)");
			return;
		}

		GetGame().GetCallqueue().CallLater(LF_AwaitHarnessStandTarget, LF_HARNESS_STREAM_TICK_MS, false, commandId, entityName, target, sinceMs);
	}

	//------------------------------------------------------------------------------------------------
	//! Stand at destination facing the entity (LF_AgentHarness.StandYaw), the way a player walks up
	//! to a counter, so the interaction key aims at it. A body still waking in its hospital bed stops
	//! waking, or the step down beside the bed would carry it back there (#4611).
	protected void LF_MoveHarnessBody(vector destination, float yaw)
	{
		LF_HospitalWake.End(this);
		vector transform[4];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), transform);
		transform[3] = destination;
		Teleport(transform);
		LF_Debug.Log("AgentHarness", string.Format("stood at %1 facing %2", destination, yaw));
	}

	//------------------------------------------------------------------------------------------------
	//! Move this character to a world shot. The player camera follows the body,
	//! which SetCamera on a CameraBase does not.
	void LF_AskHarnessPose(float x, float y, float z, float yaw, float pitch)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessPose(x, y, z, yaw, pitch);
			return;
		}

		Rpc(RpcAsk_LF_HarnessPose, x, y, z, yaw, pitch);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessPose(float x, float y, float z, float yaw, float pitch)
	{
		// A client could otherwise teleport itself or fire an action out of reach.
		if (!LF_DevGate.CheckHarnessRequest(this, "pose"))
			return;

		LF_ApplyHarnessPose(x, y, z, yaw, pitch);

		// A remote client owns its character's movement and overwrites the server
		// pose on its next update (the same reason stand moves on the owner).
		if (LF_Utils.GetLocalCharacter() != this)
			Rpc(RpcDo_LF_HarnessPose, x, y, z, yaw);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_HarnessPose(float x, float y, float z, float yaw)
	{
		vector transform[4];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), transform);
		transform[3] = Vector(x, y, z);
		Teleport(transform);
		LF_Debug.Log("AgentHarness", string.Format("owner posed %1 %2 %3 facing %4", x, y, z, yaw));
	}

	//------------------------------------------------------------------------------------------------
	void LF_ApplyHarnessPose(float x, float y, float z, float yaw, float pitch)
	{
		// A shot pose lifts the body to the camera height (4 m by default, 18 m
		// for a roadmap row). It falls during the settle, and the landing killed
		// the character, which ended every later shot on the death screen.
		// Damage is off while posed and comes back once the body has landed.
		DamageManagerComponent damage = GetDamageManager();
		if (damage)
		{
			damage.EnableDamageHandling(false);
			GetGame().GetCallqueue().Remove(LF_EndHarnessPose);
			GetGame().GetCallqueue().CallLater(LF_EndHarnessPose, LF_HARNESS_POSE_SAFE_MS, false);
		}

		SetOrigin(Vector(x, y, z));
		SetYawPitchRoll(Vector(yaw, pitch, 0));
		LF_Debug.Log("AgentHarness", string.Format("posed %1 %2 %3 facing %4 %5", x, y, z, yaw, pitch));
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_EndHarnessPose()
	{
		DamageManagerComponent damage = GetDamageManager();
		if (!damage)
			return;

		damage.EnableDamageHandling(true);
		LF_Debug.Log("AgentHarness", "pose ended; damage handling restored");
	}

	//------------------------------------------------------------------------------------------------
	//! Perform a named action on the server. Client-side PerformAction no-ops
	//! when this peer does not own the prop, which dropped gathers on the floor.
	//! \param commandId Result id the harness is waiting on.
	//! \param className Action class, for example LF_GatherAction.
	//! \param entityName World entity that hosts the action. Empty searches nearby.
	void LF_AskHarnessUse(int commandId, string className, string entityName)
	{
		if (Replication.IsServer())
		{
			LF_AgentHarness.ApplyUse(this, commandId, className, entityName);
			return;
		}

		Rpc(RpcAsk_LF_HarnessUse, commandId, className, entityName);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessUse(int commandId, string className, string entityName)
	{
		// A client could otherwise teleport itself or fire an action out of reach.
		if (!LF_DevGate.CheckHarnessRequest(this, "use"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_AgentHarness.ApplyUse(this, commandId, className, entityName);
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `die`: the server kills this character, behind the dev gate.
	void LF_AskHarnessDie(int commandId)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessDie(commandId, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessDie, commandId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessDie(int commandId)
	{
		// A client could otherwise end its own life outside the game's damage path.
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "die");
		LF_ApplyHarnessDie(commandId, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessDie(int commandId, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(FindComponent(SCR_CharacterDamageManagerComponent));
		if (!damage)
		{
			LF_HarnessReply(commandId, "error", "no_damage_manager");
			return;
		}

		// Reply before the kill: the owner RPC needs a live controlled body to land on.
		LF_HarnessReply(commandId, "ok", "died");
		// A real death, not the downed state a lethal hit would now cause (LF_Downed.Finish).
		damage.EnableDamageHandling(true);
		LF_Downed.Finish(this, Instigator.CreateInstigator(this));
		LF_Debug.Info("AgentHarness", "character killed by the harness");
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `resetcrime`: the server clears this player's wanted level and the crime stores an
	//! earlier proof filled, behind the dev gate (#867).
	void LF_AskHarnessResetCrime(int commandId)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessResetCrime(commandId, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessResetCrime, commandId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessResetCrime(int commandId)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "resetcrime");
		LF_ApplyHarnessResetCrime(commandId, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessResetCrime(int commandId, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		// The same service the respawn and the menu use, limited to the crime-state steps: the wanted
		// levels (and so the posters), reports, dispatch log, cooldowns, vaults, evidence, loose loot,
		// spike strips and calls. A proof's reset never moves a car or regrows a rock.
		string result = LF_WorldReset.RunAll("harness resetcrime", true);
		LF_HarnessReply(commandId, "ok", "cleared " + result);
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `resetplayer` (#496): the server puts this player back to a plain free civilian off duty:
	//! cuffs off, any sentence ended, duty and faction cleared, wanted and the crime stores cleared. Cash
	//! is trimmed to `cash` when it is 0 or more (-1 leaves it). The inventory is emptied and the civilian
	//! kit issued unless `keepInventory` (the cash carried before stays). Behind the dev gate, so a
	//! production server refuses it.
	void LF_AskHarnessResetPlayer(int commandId, int cash, bool keepInventory = false)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessResetPlayer(commandId, true, cash, keepInventory);
			return;
		}

		Rpc(RpcAsk_LF_HarnessResetPlayer, commandId, cash, keepInventory);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessResetPlayer(int commandId, int cash, bool keepInventory)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "resetplayer");
		LF_ApplyHarnessResetPlayer(commandId, gateOpen, cash, keepInventory);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessResetPlayer(int commandId, bool gateOpen, int cash, bool keepInventory)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string uid = LF_Utils.GetPlayerUid(this);
		int cuffs = LF_Restraint.ReleasePlayer(uid);
		int sentence = 0;
		if (LF_Jail.IsServing(uid))
		{
			LF_Jail.Advance(uid, LF_Jail.GetRemaining(uid) + 1);
			sentence = 1;
		}

		int duty = 0;
		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account;
		if (manager && !uid.IsEmpty())
			account = manager.GetAccount(uid);
		if (account)
		{
			if (account.IsOnDuty())
			{
				// The real clock-out hands the civilian inventory back (the duty radio and kit go with the shift).
				if (LF_DutyLocker.ClockOut(account, this, account.GetFaction()).IsEmpty())
				{
					duty = 1;
				}
				else
				{
					account.StopDutyClock();
					account.SetOnDuty(false);
					duty = 2;
				}
			}
			account.SetFaction(LF_Faction.CIVILIAN);
		}

		int bills = LF_TreatmentBills.ForgetFor(uid);
		// The paper bills in the pockets go too (the state line counts them).
		SCR_InventoryStorageManagerComponent inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(this);
		if (inventory)
		{
			array<IEntity> carried = {};
			inventory.GetItems(carried);
			array<IEntity> paper = {};
			foreach (IEntity item : carried)
			{
				if (item && paper.Find(item) < 0 && item.FindComponent(LF_HospitalBillComponent))
					paper.Insert(item);
			}

			foreach (IEntity bill : paper)
			{
				if (inventory.TryDeleteItem(bill))
					bills++;
			}
		}

		// The inventory goes last of the carried things: the bills above were counted from it. Cash is
		// inventory too, so what was carried comes back unless the caller named an amount.
		int cleared = -1;
		if (!keepInventory)
		{
			int carriedCash = LF_MoneyUtils.GetCash(this);
			cleared = LF_DutyLocker.ResetToCivilianKit(account, this);
			if (cash < 0 && carriedCash > 0)
				LF_MoneyUtils.AddCash(this, carriedCash, "debug-reset");
		}

		string crime = LF_WorldReset.RunAll("harness resetplayer", true);
		// A named amount holds: the playtest top-up tick would otherwise refill it to its target
		// mid-proof (#1855). A reset without an amount hands the cash back to the top-up.
		if (cash >= 0)
			LF_DebugMoneyTopUp.HoldCash(uid);
		else
			LF_DebugMoneyTopUp.ReleaseCash(uid);

		if (cash >= 0)
		{
			int have = LF_MoneyUtils.GetCash(this);
			if (have > cash)
				LF_MoneyUtils.RemoveCash(this, have - cash, "debug-reset");
			else if (have < cash)
				LF_MoneyUtils.AddCash(this, cash - have, "debug-reset");
		}

		LF_Debug.Info("AgentHarness", string.Format("resetplayer %1 cuffs=%2 sentence=%3 duty=%4 bills=%5 items=%6", uid, cuffs, sentence, duty, bills, cleared));
		LF_HarnessReply(commandId, "ok", string.Format("cuffs=%1 sentence=%2 duty=%3 bills=%4 items=%5 cleared %6", cuffs, sentence, duty, bills, cleared, crime));
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `scanner`: the server puts a police scanner in this character's inventory, behind the
	//! dev gate (the fence path needs a crime record and cash; the proof is about hearing).
	void LF_AskHarnessScanner(int commandId, string tool = "scanner")
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessScanner(commandId, true, tool);
			return;
		}

		Rpc(RpcAsk_LF_HarnessScanner, commandId, tool);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessScanner(int commandId, string tool)
	{
		// The playtest town has no debug menu, so the harness build's own gate (-scrDefine LF_HARNESS, session
		// builds only) lets every stand-in through: the trailer (#571) films the drill heists on the playtest
		// mission. Any other build still needs an administrator or dev tools.
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, tool);

		LF_ApplyHarnessScanner(commandId, gateOpen, tool);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessScanner(int commandId, bool gateOpen, string tool)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		if (LF_AssetStatesHarness.IsItemVerb(tool))
		{
			// The asset states proof's stand-ins: give or drop one item of a prefab.
			string itemResult = LF_AssetStatesHarness.Run(this, tool);
			if (itemResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", itemResult.Substring(3, itemResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", itemResult);
			return;
		}

		if (LF_HarnessStaff.IsVerb(tool))
		{
			// The staff approve of a police application: the staff API decides (an administrator or staff.txt only).
			string staffResult = LF_HarnessStaff.Run(this, tool);
			if (staffResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", staffResult.Substring(3, staffResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", staffResult.Substring(6, staffResult.Length() - 6));
			return;
		}

		if (LF_ParkAtHarness.IsVerb(tool))
		{
			// A car set ahead of a placed entity, for a proof that cannot drive (#4425).
			string parkResult = LF_ParkAtHarness.Run(this, tool);
			if (parkResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", parkResult.Substring(3, parkResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", parkResult.Substring(6, parkResult.Length() - 6));
			return;
		}

		if (LF_BookChargeHarness.IsVerb(tool))
		{
			// A fineable charge filed against the sender, for the booking desk proof (#4699).
			string chargeResult = LF_BookChargeHarness.Run(this, tool);
			if (chargeResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", chargeResult.Substring(3, chargeResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", chargeResult.Substring(6, chargeResult.Length() - 6));
			return;
		}

		if (LF_TruckCheckHarness.IsVerb(tool))
		{
			// The lent check truck driven through the gates in short steps, for a proof that cannot drive (#4697).
			string truckResult = LF_TruckCheckHarness.Run(this, tool);
			if (truckResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", truckResult.Substring(3, truckResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", truckResult.Substring(6, truckResult.Length() - 6));
			return;
		}

		if (LF_QuizHarness.IsVerb(tool))
		{
			// Forget this account's rules-quiz pass (#1567); the verb refuses outside a LF_HARNESS build.
			string quizResult = LF_QuizHarness.Run(this, tool);
			if (quizResult.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", quizResult.Substring(3, quizResult.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", quizResult.Substring(6, quizResult.Length() - 6));
			return;
		}

		if (tool == "apples")
		{
			// Raw goods for the chain stations (#417): eight apples, two loads of the example chain.
			int apples = LF_InventoryUtils.AddAmount(this, "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et", 8);
			LF_HarnessReply(commandId, "ok", string.Format("apples added=%1", apples));
			return;
		}

		if (tool == "nuggets")
		{
			// Four iron nuggets in the pack: the smelter proof (#598) picks no nuggets off the ground.
			int nuggets = LF_InventoryUtils.AddAmount(this, "{6853E2E2AE878611}Prefabs/Resources/Mining/IronNugget.et", 4);
			LF_HarnessReply(commandId, "ok", string.Format("nuggets added=%1", nuggets));
			return;
		}

		if (tool == "stash")
		{
			// Stands in for dragging an apple into the stash on the inventory screen (#348): the same
			// move the screen asks of the server, so the member check in CanStoreItem decides.
			IEntity stash = LF_HideoutStashStorageManagerComponent.FindOwnedStash(LF_Hideout.CharacterIdOf(this));
			BaseInventoryStorageComponent target;
			if (stash)
				target = LF_Component<LF_HideoutStashStorageComponent>.Find(stash);

			InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(this);
			if (!target || !manager)
			{
				LF_HarnessReply(commandId, "error", "no_stash");
				return;
			}

			array<IEntity> apples = LF_InventoryUtils.FindItemsByPrefab(manager, "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et");
			if (apples.IsEmpty())
			{
				LF_HarnessReply(commandId, "error", "no_apple");
				return;
			}

			if (manager.TryMoveItemToStorage(apples[0], target))
				LF_HarnessReply(commandId, "ok", "stash moved=1");
			else
				LF_HarnessReply(commandId, "ok", "stash moved=0");

			return;
		}

		if (tool == "animhold" || tool == "animoff")
		{
			// The asset animation proof's stand-ins (LF_AssetAnimHarness, #340).
			string held;
			if (tool == "animhold")
				held = LF_AssetAnimHarness.Hold(this);
			else
				held = LF_AssetAnimHarness.Off();

			if (held.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", held.Substring(3, held.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", held);
			return;
		}

		if (tool == "slopecar" || tool == "slopecheck" || tool == "slopedrive")
		{
			// The park brake proof's stand-ins (LF_ParkBrakeHarness, #979).
			string slope;
			if (tool == "slopecar")
				slope = LF_ParkBrakeHarness.Spawn();
			else if (tool == "slopedrive")
				slope = LF_ParkBrakeHarness.Drive();
			else
				slope = LF_ParkBrakeHarness.Check();

			if (slope.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", slope.Substring(3, slope.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", slope);
			return;
		}

		if (tool == "spikedrop" || tool == "spikecar" || tool == "spikecheck")
		{
			// The spike strip proof's stand-ins (LF_SpikeStripHarness, #646).
			string spike;
			if (tool == "spikedrop")
				spike = LF_SpikeStripHarness.Drop(this);
			else if (tool == "spikecar")
				spike = LF_SpikeStripHarness.LaunchCar(this);
			else
				spike = LF_SpikeStripHarness.Check();

			if (spike.StartsWith("ok "))
				LF_HarnessReply(commandId, "ok", spike.Substring(3, spike.Length() - 3));
			else
				LF_HarnessReply(commandId, "error", spike);
			return;
		}

		if (tool == "park")
		{
			// Stands in for driving the bought car to the garage (#348): the owner's car in the world
			// is set down beside the nearest placed garage, where Store takes it.
			string vehicleId = LF_VehicleOwnership.LatestInWorld(LF_Utils.GetPlayerUid(this));
			IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
			// The garage nearest this character: a world may place more than one.
			IEntity garage = null;
			float nearest = 1000000;
			foreach (LF_VehicleGarageComponent candidate : LF_VehicleGarageComponent.GetAll())
			{
				if (!candidate || !candidate.GetOwner())
					continue;

				float dist = vector.Distance(candidate.GetOwner().GetOrigin(), GetOrigin());
				if (dist < nearest)
				{
					nearest = dist;
					garage = candidate.GetOwner();
				}
			}

			if (!vehicle || !garage)
			{
				LF_HarnessReply(commandId, "error", "no_vehicle");
				return;
			}

			vector spot = garage.GetOrigin() + "8 0 0";
			spot[1] = GetGame().GetWorld().GetSurfaceY(spot[0], spot[2]) + 0.5;
			vehicle.SetOrigin(spot);
			vehicle.Update();
			Physics physics = vehicle.GetPhysics();
			if (physics)
			{
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}

			LF_HarnessReply(commandId, "ok", "park " + LF_VehicleOwnership.GetPlate(vehicleId));
			return;
		}

		if (tool == "moonshine")
		{
			// Raw goods for one mash of the moonshine chain (#420): four plums and two cabbages.
			int plums = LF_InventoryUtils.AddAmount(this, "{C3E35D690317B5BE}Prefabs/Items/Food/Plum.et", 4);
			int cabbages = LF_InventoryUtils.AddAmount(this, "{9FEBBF75B1D525EE}Prefabs/Items/Food/Cabbage.et", 2);
			LF_HarnessReply(commandId, "ok", string.Format("moonshine plums=%1 cabbages=%2", plums, cabbages));
			return;
		}

		if (tool == "keys")
		{
			// Gives a house key and a vehicle key, and sets one of each on the ground ahead, to look
			// at the key models (#613).
			int houseKeys = LF_InventoryUtils.AddAmount(this, "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et", 1);
			int carKeys = LF_InventoryUtils.AddAmount(this, "{9D94B834AF514B4A}Prefabs/Items/Roleplay/VehicleKey.et", 1);
			vector xform[4];
			GetWorldTransform(xform);
			vector ahead = GetOrigin() + xform[2] * 0.8;
			ahead[1] = GetGame().GetWorld().GetSurfaceY(ahead[0], ahead[2]) + 0.05;
			LF_Utils.SpawnEntityPrefab("{3735389521255DBE}Prefabs/Items/HouseKeyItem.et", ahead - xform[0] * 0.1);
			LF_Utils.SpawnEntityPrefab("{9D94B834AF514B4A}Prefabs/Items/Roleplay/VehicleKey.et", ahead + xform[0] * 0.1);
			LF_HarnessReply(commandId, "ok", string.Format("keys house=%1 vehicle=%2", houseKeys, carKeys));
			return;
		}

		if (tool == "pistol")
		{
			// A sidearm in a weapon slot, so a proof can draw it (`hold weapon`) for a robbery (#936).
			IEntity pistol = LF_Utils.SpawnEntityPrefab("{1353C6EAD1DCFE43}Prefabs/Weapons/Handguns/M9/Handgun_M9.et", GetOrigin());
			InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(FindComponent(InventoryStorageManagerComponent));
			EquipedWeaponStorageComponent weaponSlots = EquipedWeaponStorageComponent.Cast(FindComponent(EquipedWeaponStorageComponent));
			bool slotted = pistol && manager && weaponSlots && manager.TryInsertItemInStorage(pistol, weaponSlots, -1);
			if (!slotted && pistol)
				SCR_EntityHelper.DeleteEntityAndChildren(pistol);

			LF_HarnessReply(commandId, "ok", string.Format("pistol added=%1", slotted));
			return;
		}

		if (tool == "shelf")
		{
			// A shopper taking the shelf item nearest them in the physical store (#202, #1143), through the
			// same inventory insert a pickup uses. The server tags it unpaid on its next look.
			LF_HarnessReply(commandId, "ok", LF_Stores.HarnessTakeFromShelf(this));
			return;
		}

		if (tool == "parceldrop")
		{
			// The carried courier parcel leaves the hands on purpose: the marker and the toast follow (#920).
			InventoryStorageManagerComponent parcelStorage = LF_InventoryUtils.GetResponsibleStorageManager(this);
			array<IEntity> parcels;
			if (parcelStorage)
				parcels = LF_InventoryUtils.FindItemsByPrefab(parcelStorage, LF_CivilianJob.ParcelPrefab());
			if (!parcels || parcels.IsEmpty())
			{
				LF_HarnessReply(commandId, "error", "no parcel carried");
				return;
			}

			// The parcel is a hand tool (#1846): it sits in a pocket or the pack, not in a slot of the
			// character itself, so it leaves the storage it is in, as the inventory's drop does.
			bool dropped = LF_InventoryUtils.DropItem(this, parcels[0]);
			InventoryItemComponent parcelItem = LF_Component<InventoryItemComponent>.Find(parcels[0]);
			if (!dropped && parcelItem && parcelItem.GetParentSlot() && parcelItem.GetParentSlot().GetStorage())
				dropped = parcelStorage.TryRemoveItemFromStorage(parcels[0], parcelItem.GetParentSlot().GetStorage());

			LF_HarnessReply(commandId, "ok", string.Format("parcel dropped=%1 at=%2", dropped, GetOrigin().ToString(false)));
			return;
		}

		if (tool == "crate")
		{
			// Chain goods (#419): one contraband crate, what the moonshine still makes.
			int crates = LF_InventoryUtils.AddAmount(this, LF_Contraband.ITEM, 1);
			LF_HarnessReply(commandId, "ok", string.Format("crate added=%1", crates));
			return;
		}

		if (tool == "drill" || tool == "keycard" || tool == "charge")
		{
			// Stands in for a fence sale: the drill or keycard is stamped and booked to this account.
			ResourceName toolPrefab = LF_Bank.DRILL_PREFAB;
			if (tool == "keycard")
				toolPrefab = LF_Bank.KEYCARD_PREFAB;
			if (tool == "charge")
				toolPrefab = LF_Breach.FENCE_CHARGE_PREFAB;

			int drills = LF_InventoryUtils.AddAmount(this, toolPrefab, 1);
			InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(this);
			string serial = "";
			if (drills > 0 && storage)
			{
				array<IEntity> found = LF_InventoryUtils.FindItemsByPrefab(storage, toolPrefab);
				LF_SerialComponent stamp;
				if (!found.IsEmpty())
					stamp = LF_SerialComponent.Cast(found[0].FindComponent(LF_SerialComponent));

				if (stamp)
				{
					serial = LF_FenceSerials.Issue(LF_Utils.GetPlayerUid(this), toolPrefab);
					stamp.SetSerial(serial);
				}
			}

			LF_HarnessReply(commandId, "ok", string.Format("%1 added=%2 serial=%3", tool, drills, serial));
			return;
		}

		if (tool == "lockpick")
		{
			// Stands in for a fence sale: five uses of pick, no record needed.
			int picks = LF_InventoryUtils.AddAmount(this, LF_Lockpick.PICK_PREFAB, 5);
			LF_HarnessReply(commandId, "ok", string.Format("lockpick added=%1", picks));
			return;
		}

		int added = LF_InventoryUtils.AddAmount(this, LF_Scanner.PREFAB, 1);
		LF_HarnessReply(commandId, "ok", string.Format("scanner added=%1", added));
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `shoot`: this character deals one lethal hit to a player, behind the dev gate.
	void LF_AskHarnessShoot(int commandId, int targetPlayerId)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessShoot(commandId, targetPlayerId, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessShoot, commandId, targetPlayerId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessShoot(int commandId, int targetPlayerId)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "shoot");
		LF_ApplyHarnessShoot(commandId, targetPlayerId, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a KINETIC hit of 1000 on the target's head through HandleDamage, with this
	//! character as the instigator. Replies with whether the zone refused it and whether the
	//! target still lives.
	protected void LF_ApplyHarnessShoot(int commandId, int targetPlayerId, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity target = GetGame().GetPlayerManager().GetPlayerControlledEntity(targetPlayerId);
		if (!target || target == this)
		{
			LF_HarnessReply(commandId, "error", "no_target");
			return;
		}

		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!damage)
		{
			LF_HarnessReply(commandId, "error", "no_damage_manager");
			return;
		}

		HitZone head = damage.GetHeadHitZone();
		if (!head)
			head = damage.GetDefaultHitZone();

		vector hitPosDirNorm[3];
		hitPosDirNorm[0] = target.GetOrigin() + Vector(0, 1.6, 0);
		hitPosDirNorm[1] = vector.Direction(GetOrigin(), target.GetOrigin()).Normalized();
		hitPosDirNorm[2] = vector.Up;
		SCR_DamageContext context = new SCR_DamageContext(EDamageType.KINETIC, 1000, hitPosDirNorm, target, head, Instigator.CreateInstigator(this), null, -1, -1);
		context.damageSource = this;

		int refusedBefore = LF_Zones.GetRefusedCount();
		damage.HandleDamage(context);
		int refused = LF_Zones.GetRefusedCount() - refusedBefore;
		int alive = 1;
		if (damage.GetState() == EDamageState.DESTROYED)
			alive = 0;

		int downed = 0;
		if (LF_Downed.IsDowned(target))
			downed = 1;

		LF_Debug.Info("AgentHarness", string.Format("shot player %1: refused=%2 alive=%3 downed=%4", targetPlayerId, refused, alive, downed));
		LF_HarnessReply(commandId, "ok", string.Format("shot player=%1 refused=%2 alive=%3 downed=%4", targetPlayerId, refused, alive, downed));
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `shootnpc`: this character deals one lethal hit to a placed town NPC, behind the dev gate.
	void LF_AskHarnessShootNpc(int commandId, string entityName)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessShootNpc(commandId, entityName, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessShootNpc, commandId, entityName);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessShootNpc(int commandId, string entityName)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "shootnpc");
		LF_ApplyHarnessShootNpc(commandId, entityName, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessShootNpc(int commandId, string entityName, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity target = GetGame().GetWorld().FindEntityByName(entityName);
		if (!target)
		{
			LF_HarnessReply(commandId, "error", "no_target");
			return;
		}

		// A stun weapon in hand: the shot is a dart (LF_NpcStun), not a lethal hit.
		if (LF_Stun.HeldStunWeapon(this))
		{
			int stunned = 0;
			if (LF_NpcStun.HarnessShot(this, target))
				stunned = 1;

			LF_HarnessReply(commandId, "ok", string.Format("shotnpc dart=1 stunned=%1", stunned));
			return;
		}

		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.Cast(target.FindComponent(SCR_DamageManagerComponent));
		if (!damage || !damage.GetDefaultHitZone())
		{
			LF_Debug.Info("AgentHarness", string.Format("shot npc %1: protected (no hit zone)", entityName));
			LF_HarnessReply(commandId, "ok", "shotnpc protected=1 killed=0");
			return;
		}

		HitZone zone = damage.GetDefaultHitZone();
		vector hitPosDirNorm[3];
		hitPosDirNorm[0] = target.GetOrigin() + Vector(0, 1.2, 0);
		hitPosDirNorm[1] = vector.Direction(GetOrigin(), target.GetOrigin()).Normalized();
		hitPosDirNorm[2] = vector.Up;
		SCR_DamageContext context = new SCR_DamageContext(EDamageType.KINETIC, 1000, hitPosDirNorm, target, zone, Instigator.CreateInstigator(this), null, -1, -1);
		context.damageSource = this;
		damage.HandleDamage(context);

		int killed = 0;
		if (LF_NpcDamage.IsDying(target))
			killed = 1;

		LF_Debug.Info("AgentHarness", string.Format("shot npc %1: killed=%2", entityName, killed));
		LF_HarnessReply(commandId, "ok", string.Format("shotnpc protected=0 killed=%1", killed));
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `siren`: set a vehicle's siren mode by entity name, behind the dev gate.
	void LF_AskHarnessSiren(int commandId, string entityName, int mode)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessSiren(commandId, entityName, mode, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessSiren, commandId, entityName, mode);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessSiren(int commandId, string entityName, int mode)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "siren");
		LF_ApplyHarnessSiren(commandId, entityName, mode, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessSiren(int commandId, string entityName, int mode, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity vehicle = GetGame().GetWorld().FindEntityByName(entityName);
		LF_SirenManagerComponent siren;
		if (vehicle)
			siren = LF_SirenManagerComponent.Cast(vehicle.FindComponent(LF_SirenManagerComponent));

		if (!siren)
		{
			LF_HarnessReply(commandId, "error", "no_siren");
			return;
		}

		// This character stands in for the driver, so the on-duty rule of the driver's key applies (#464).
		bool changed = siren.RequestBy(this, mode, GetGame().GetWorld().GetWorldTime());
		int on = 0;
		if (siren.IsOn())
			on = 1;

		LF_HarnessReply(commandId, "ok", string.Format("siren changed=%1 on=%2 broadcasts=%3", changed, on, siren.GetBroadcastCount()));
	}

	//------------------------------------------------------------------------------------------------
	//! Read this character's account, money, job, and organization on the server.
	//! Read-only, so it does not pass the dev gate: it reports what the player
	//! could already see in their own menus.
	void LF_AskHarnessState(int commandId)
	{
		if (Replication.IsServer())
		{
			LF_HarnessReply(commandId, "ok", LF_AgentHarness.StateLine(this));
			return;
		}

		Rpc(RpcAsk_LF_HarnessState, commandId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessState(int commandId)
	{
		// The state line holds wanted level, cash, bank balance and job: harness eyes only (#693b).
		if (!LF_DevGate.CheckHarnessRequest(this, "state"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessReply(commandId, "ok", LF_AgentHarness.StateLine(this));
	}

	//------------------------------------------------------------------------------------------------
	//! Harness `time <hour> [WeatherState]`: the server sets the world clock so the LOCAL hour (game clock plus the
	//! world's longitude offset) is `hour`, and forces the weather (default Clear). A clock set on a client is
	//! overridden by the server, so this is an authority-side request, behind the dev gate.
	void LF_AskHarnessTime(int commandId, float hour, string weather)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessTime(commandId, hour, weather);
			return;
		}

		Rpc(RpcAsk_LF_HarnessTime, commandId, hour, weather);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessTime(int commandId, float hour, string weather)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "time"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_ApplyHarnessTime(commandId, hour, weather);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessTime(int commandId, float hour, string weather)
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity clock;
		if (world)
			clock = world.GetTimeAndWeatherManager();

		if (!clock)
		{
			LF_Debug.Error("AgentHarness", "time: the world has no time and weather manager");
			LF_HarnessReply(commandId, "error", "no_clock");
			return;
		}

		// The sun follows the world's longitude: local solar time is the game clock plus longitude / 15 h.
		float offset = clock.GetTimeZoneOffset() + clock.GetCurrentLongitude() / 15;
		float game = hour - offset;
		while (game < 0)
			game += 24;
		while (game >= 24)
			game -= 24;

		clock.SetTimeOfTheDay(game, true);
		if (weather.IsEmpty())
			weather = "Clear";
		// Keep the world's looping flag: DebugWorld pins Clear (#602), and a harness shot must not unpin it.
		clock.ForceWeatherTo(clock.IsWeatherLooping(), weather, 0, 3600);
		string text = string.Format("local=%1 game=%2 offset=%3 now=%4 day_s=%5", hour, game, offset, clock.GetTimeOfTheDay(), clock.GetDayDuration());
		LF_Debug.Info("AgentHarness", "clock set: " + text);
		LF_HarnessReply(commandId, "ok", text);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: hand a harness result to the client that asked. The listen host's
	//! own character writes it directly (an RPC never runs on the sender).
	void LF_HarnessReply(int commandId, string status, string detail)
	{
		if (commandId <= 0)
			return;

		if (LF_Utils.GetLocalCharacter() == this)
		{
			LF_AgentHarness.Reply(commandId, status, detail);
			return;
		}

		Rpc(RpcDo_LF_HarnessResult, commandId, status, detail);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_HarnessResult(int commandId, string status, string detail)
	{
		LF_AgentHarness.Reply(commandId, status, detail);
	}

	//------------------------------------------------------------------------------------------------
	//! Harness melee swing at the current aim. The owning client has already raised
	//! its own melee flag (animation); the server raises it on its copy of the input
	//! context with the client's aim, so the hit is traced and applied where damage is
	//! authoritative. Behind the dev gate.
	void LF_AskHarnessMelee(float aimYaw, float aimPitch)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessMelee(aimYaw, aimPitch);
			return;
		}

		Rpc(RpcAsk_LF_HarnessMelee, aimYaw, aimPitch);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessMelee(float aimYaw, float aimPitch)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "melee"))
			return;

		LF_ApplyHarnessMelee(aimYaw, aimPitch);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessMelee(float aimYaw, float aimPitch)
	{
		CharacterControllerComponent controller = GetCharacterController();
		if (!controller || !controller.GetInputContext())
			return;

		CharacterInputContext context = controller.GetInputContext();
		context.SetAimingAngles(Vector(aimYaw, aimPitch, 0));
		context.SetMeleeAttack(true);
		LF_Debug.Log("AgentHarness", string.Format("melee swing on the server, pitch %1", aimPitch * Math.RAD2DEG));
	}
}
