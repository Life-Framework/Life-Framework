//------------------------------------------------------------------------------------------------
//! Client <-> server bridge for the player interaction menu, on the PlayerController.
//!   server -> owner : LF_OpenGiveCash, LF_OfferItemInHand, LF_LearnName, LF_PlayInteractionGesture
//!   owner -> server : LF_AskGiveCash, LF_AskGiveItem
//! The server takes the giver from this controller's controlled entity, never from the client,
//! and LF_PlayerInteraction re-checks range, life, and what is really carried.
//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	protected bool LF_IsLocalInteraction()
	{
		return GetGame().GetPlayerController() == this;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: open the amount sheet on this player's machine.
	void LF_OpenGiveCash(RplId target, int carried)
	{
		if (LF_IsLocalInteraction())
			RpcDo_LF_OpenGiveCash(target, carried);
		else
			Rpc(RpcDo_LF_OpenGiveCash, target, carried);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_OpenGiveCash(RplId target, int carried)
	{
		LF_GiveCashSheet.Open(this, target, carried);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: hand amount to the character with RplId target.
	void LF_AskGiveCash(RplId target, int amount)
	{
		if (Replication.IsServer())
			RpcAsk_LF_GiveCash(target, amount);
		else
			Rpc(RpcAsk_LF_GiveCash, target, amount);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_GiveCash(RplId target, int amount)
	{
		if (!LF_RateLimit.Allow(GetPlayerId(), LF_ERequestKind.SPAWN, "give cash"))
			return;

		IEntity receiver = LF_NetworkUtils.FindEntityByRplId(target);
		LF_PlayerInteraction.GiveCash(GetControlledEntity(), receiver, amount, LF_PlayerInteraction.GESTURE_POINT);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: ask this player's machine what it holds, to hand it to target.
	void LF_OfferItemInHand(RplId target)
	{
		if (LF_IsLocalInteraction())
			RpcDo_LF_OfferItemInHand(target);
		else
			Rpc(RpcDo_LF_OfferItemInHand, target);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_OfferItemInHand(RplId target)
	{
		IEntity item = LF_PlayerInteraction.ItemInHand(GetControlledEntity());
		if (!item)
		{
			LF_Debug.Info("Interaction", "give item: nothing in hand");
			LF_Utils.Notify("#LF-Interact_NothingInHand", "#LF-Interact_Title", 3.0);
			return;
		}

		// A gadget in the left hand is let go here first: the owner drives its hands, and the server's move cannot.
		// Moved while still held, the key stayed in the giver's hand on every client and never reached the
		// receiver's client inventory until a rejoin (#5318). The ask waits for the release to reach the server.
		if (LF_PlayerInteraction.ReleaseGadgetFromHand(GetControlledEntity(), item))
		{
			GetGame().GetCallqueue().CallLater(LF_AskGiveItem, LF_PlayerInteraction.RELEASE_BEFORE_GIVE_MS, false, target, LF_NetworkUtils.GetRplId(item));
			return;
		}

		LF_AskGiveItem(target, LF_NetworkUtils.GetRplId(item));
	}

	//------------------------------------------------------------------------------------------------
	//! Client: give the item with RplId item to the character with RplId target.
	void LF_AskGiveItem(RplId target, RplId item)
	{
		if (Replication.IsServer())
			RpcAsk_LF_GiveItem(target, item);
		else
			Rpc(RpcAsk_LF_GiveItem, target, item);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_GiveItem(RplId target, RplId item)
	{
		if (!LF_RateLimit.Allow(GetPlayerId(), LF_ERequestKind.SPAWN, "give item"))
			return;

		IEntity receiver = LF_NetworkUtils.FindEntityByRplId(target);
		IEntity given = LF_NetworkUtils.FindEntityByRplId(item);
		LF_PlayerInteraction.GiveItem(GetControlledEntity(), receiver, given, LF_PlayerInteraction.GESTURE_POINT);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: this player now knows playerId's name.
	void LF_LearnName(int playerId, string name)
	{
		if (LF_IsLocalInteraction())
			RpcDo_LF_LearnName(playerId, name);
		else
			Rpc(RpcDo_LF_LearnName, playerId, name);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_LearnName(int playerId, string name)
	{
		LF_KnownNames.Learn(playerId, name);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: play a base-game gesture on this player's body (the owner animates it).
	void LF_PlayInteractionGesture(int gestureId, int durationMs)
	{
		if (LF_IsLocalInteraction())
			RpcDo_LF_PlayInteractionGesture(gestureId, durationMs);
		else
			Rpc(RpcDo_LF_PlayInteractionGesture, gestureId, durationMs);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_PlayInteractionGesture(int gestureId, int durationMs)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetControlledEntity());
		if (!character)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller)
			return;

		if (!controller.CanPlayItemGesture())
		{
			LF_Debug.Info("Interaction", "gesture skipped: the character cannot gesture right now");
			return;
		}

		if (!controller.TryStartCharacterGesture(gestureId, durationMs))
			LF_Debug.Info("Interaction", "gesture " + gestureId + " did not start");
	}
}

//------------------------------------------------------------------------------------------------
//! Names follow a spawn: the spawning player learns who they know, and those who know them
//! learn their name again (player ids change between sessions; uids do not).
modded class LF_GameModeRoleplay
{
	override void OnPlayerSpawned(int playerId, IEntity controlledEntity)
	{
		super.OnPlayerSpawned(playerId, controlledEntity);
		if (Replication.IsServer())
			LF_PlayerInteraction.SyncNames(playerId);
	}
}
