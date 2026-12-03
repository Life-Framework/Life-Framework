// LF_TownBoardAction.c — "Read: <card title>" over one card of the town board. The prefab has one
// context per card slot, each with this action and its slot number. Local effect only: the cards are
// config, so reading one opens the detail sheet on the reader's client with no RPC. It also reports
// the board as read (sign.read:<board sign id>), which the arrival quest's "read the town board" step
// waits for.

class LF_TownBoardCardAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.EditBox, "Card slot on the board (0 .. 11: left to right, top row first)")]
	protected int m_iSlot;

	//! The cork stands this far above the board root (the `Board` child's `coords 0 1 0` in the prefab).
	static const float CORK_UP_M = 1.0; // lf-fixed: prefab geometry of LF_TownBoard.et
	//! How far from the expected spot the root or the cork is still taken for the other half.
	static const float PAIR_M = 0.5; // lf-fixed: slack for a root placed on a slope

	protected static IEntity s_pHost;

	//------------------------------------------------------------------------------------------------
	//! The card contexts live on the cork of the board prefab, not on its root. The root has no mesh,
	//! so the world flattens its children into separate entities, and the engine's interaction pick
	//! finds an actions manager only on an entity with its own mesh and collider: the twelve contexts on
	//! the mesh-less root were never offered to a player (aim: none, #6227). The action's owner is the
	//! cork; the board proper (sign id, face) is the board root one metre below it.
	static IEntity BoardOf(IEntity owner)
	{
		if (!owner || owner.FindComponent(LF_TownBoardComponent))
			return owner;

		IEntity board = LF_TownBoardComponent.NearestRoot(owner.GetOrigin() - Vector(0, CORK_UP_M, 0), PAIR_M);
		if (board)
			return board;

		return owner;
	}

	//------------------------------------------------------------------------------------------------
	//! The entity that hosts the card actions of a town board root: its cork. The root itself when it is
	//! no board, or when no cork is loaded (a dedicated server flattens it too, so this finds it there).
	//! Harness lookups use it.
	static IEntity HostOf(IEntity board)
	{
		if (!board || !board.FindComponent(LF_TownBoardComponent) || board.FindComponent(BaseActionsManagerComponent))
			return board;

		s_pHost = null;
		GetGame().GetWorld().QueryEntitiesBySphere(board.GetOrigin() + Vector(0, CORK_UP_M, 0), PAIR_M, CollectHost, null, EQueryEntitiesFlags.ALL);
		IEntity host = s_pHost;
		s_pHost = null;
		if (host)
			return host;

		return board;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool CollectHost(IEntity entity)
	{
		if (!entity || !entity.FindComponent(BaseActionsManagerComponent))
			return true;

		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		array<BaseUserAction> actions = {};
		manager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			if (LF_TownBoardCardAction.Cast(action))
			{
				s_pHost = entity;
				return false;
			}
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	int GetSlot()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	//! An empty slot (fewer cards than slots, or no pack text) offers nothing.
	override bool CanBeShownScript(IEntity user)
	{
		return LF_TownBoard.CardAt(m_iSlot) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		LF_TownBoardCard card = LF_TownBoard.CardAt(m_iSlot);
		if (!card)
			return false;

		outName = WidgetManager.Translate(LF_SignCatalog.KEY_READ, LF_SignCatalog.ResolveTitle(card.m_sTitle));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_TownBoard.FEATURE, string.Format("card slot %1 read with no board or no reader", m_iSlot));
			return;
		}

		// Local effect: the sheet opens on the reader's own client. Anywhere else (a server asked to
		// perform it) there is nothing to show.
		if (pUserEntity != LF_Utils.GetLocalCharacter())
		{
			LF_Debug.Warn(LF_TownBoard.FEATURE, string.Format("card slot %1 read off the reader's client; no sheet here", m_iSlot));
			return;
		}

		LF_TownBoardCard card = LF_TownBoard.CardAt(m_iSlot);
		if (!card)
		{
			LF_Debug.Error(LF_TownBoard.FEATURE, string.Format("card slot %1 read with no card; sheet not opened", m_iSlot));
			return;
		}

		IEntity board = BoardOf(pOwnerEntity);
		LF_TownBoardSheet.Open(card, board);
		ReportRead(board, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! The board counts as read for the quests: the server checks the board stands beside the reader.
	protected void ReportRead(IEntity board, IEntity user)
	{
		LF_SignComponent sign = LF_Component<LF_SignComponent>.Find(board);
		if (!sign || sign.GetSignId().IsEmpty())
			return;

		LF_QuestTrackerComponent tracker = LF_QuestTrackerComponent.Cast(user.FindComponent(LF_QuestTrackerComponent));
		if (!tracker)
		{
			LF_Debug.Error(LF_TownBoard.FEATURE, "board read not reported: the reader has no quest tracker");
			return;
		}

		tracker.AskSignRead(sign.GetSignId());
	}
}
