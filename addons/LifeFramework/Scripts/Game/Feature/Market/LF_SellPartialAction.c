// LF_SellPartialAction.c: the buyer's in-world rows that sell part of a carried crate (#5728 split, D19). Look at a
// buyer while carrying a goods crate (or an ore or coal sack) it buys and scroll: "Sell 1 Wood Plank from the crate: $7"
// and "Sell half the crate (4 of 8): $28" sit beside the whole-load row. No window opens. The client names the load,
// the trader and which row (one piece or half); the server counts the pieces itself, prices and pays through
// LF_SellPartial.Sell (LF_TraderSale.Sell: reach, carried, purse, perk, rollback). The row prices are the server's
// (LF_SellPartialQuoteLive), asked the way the trader's own sell rows ask theirs.

//------------------------------------------------------------------------------------------------
//! Which part of the load a row sells.
enum LF_ESellPartMode
{
	ONE,	//!< One piece
	HALF	//!< Half the pieces, rounded down
}

//------------------------------------------------------------------------------------------------
//! Pure rules and the load lookup shared by the rows (client) and the request (server).
class LF_SellPartialRows
{
	protected static IEntity s_CachedOwner;
	protected static IEntity s_CachedUser;
	protected static float s_fCachedAt;
	protected static IEntity s_CachedLoad;

	//------------------------------------------------------------------------------------------------
	//! Pure: \return the pieces a row of \p mode takes off a load of \p pieces, 0 when that row sells nothing there:
	//! an unknown mode, a load of one piece (the whole-load row sells it), or a half that is no more than the one-piece
	//! row (a load of 2 or 3), so two rows never offer the same sale.
	static int UnitsFor(int mode, int pieces)
	{
		int wanted;
		if (mode == LF_ESellPartMode.ONE)
			wanted = 1;
		else if (mode == LF_ESellPartMode.HALF)
		{
			wanted = pieces / 2;
			if (wanted <= 1)
				return 0;
		}
		else
			return 0;

		return LF_SellPartial.PartUnits(pieces, wanted);
	}

	//------------------------------------------------------------------------------------------------
	//! Either side: the first sack or crate \p user carries whose pieces the trader on \p traderOwner buys and that
	//! holds more than one piece, or null.
	static IEntity LoadFor(IEntity traderOwner, IEntity user)
	{
		if (!traderOwner || !user)
			return null;

		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		if (!trader)
			return null;

		foreach (IEntity item : LF_TraderSale.CarriedItems(user))
		{
			if (!item || LF_HaulSack.PiecesOf(item) <= 1)
				continue;

			if (LF_TraderManagerComponent.GetUnitValue(trader.m_aTradableItems, LF_HaulSack.GoodOf(item)) > 0)
				return item;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: LoadFor, looked up at most once a frame for the rows on one buyer.
	static IEntity CachedLoadFor(IEntity traderOwner, IEntity user)
	{
		float now = Now();
		if (traderOwner == s_CachedOwner && user == s_CachedUser && now == s_fCachedAt)
			return s_CachedLoad;

		s_CachedOwner = traderOwner;
		s_CachedUser = user;
		s_fCachedAt = now;
		s_CachedLoad = LoadFor(traderOwner, user);
		return s_CachedLoad;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the prices of the two rows for the load \p seller carries at the trader on \p traderOwner, priced like
	//! the whole-load row (LF_TraderSale.LoadPrice: the pieces' own price, perk applied). A row that sells nothing there
	//! is priced 0. \return false when there is nothing to quote (out of reach, down, no such load).
	static bool Quote(IEntity seller, IEntity traderOwner, out IEntity load, out int pieces, out int onePrice, out int halfPrice)
	{
		load = null;
		pieces = 0;
		onePrice = 0;
		halfPrice = 0;
		if (!seller || !traderOwner || !LF_Utils.IsAliveState(seller) || !LF_TraderSale.InReach(seller.GetOrigin(), traderOwner.GetOrigin()))
			return false;

		LF_TraderManagerComponent trader = LF_Component<LF_TraderManagerComponent>.Find(traderOwner);
		load = LoadFor(traderOwner, seller);
		if (!trader || !load)
			return false;

		pieces = LF_HaulSack.PiecesOf(load);
		ResourceName good = LF_HaulSack.GoodOf(load);
		int nowUnix = System.GetUnixTime();
		onePrice = PriceOf(seller, trader, good, UnitsFor(LF_ESellPartMode.ONE, pieces), nowUnix);
		halfPrice = PriceOf(seller, trader, good, UnitsFor(LF_ESellPartMode.HALF, pieces), nowUnix);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static int PriceOf(IEntity seller, LF_TraderManagerComponent trader, ResourceName good, int units, int nowUnix)
	{
		if (units <= 0)
			return 0;

		return LF_PerkPrice.AdjustFor(seller, good, LF_TraderSale.QuoteUnits(trader, good, units, nowUnix));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a row's request. Nothing in it is trusted: the seller is the requesting controller's character, the
	//! count comes from \p mode and the load's pieces as the server sees them, and LF_SellPartial.Sell checks that the
	//! load is carried, the seller is in reach and alive, and prices and pays.
	static LF_ETraderSale ServerSell(IEntity seller, IEntity load, IEntity traderOwner, int mode)
	{
		if (!Replication.IsServer())
			return LF_ETraderSale.NOT_SERVER;

		int units = UnitsFor(mode, LF_HaulSack.PiecesOf(load));
		if (units <= 0)
		{
			LF_Debug.Warn(LF_SellPartial.FEATURE, string.Format("part sale row %1 refused: no part of a %2-piece load", mode, LF_HaulSack.PiecesOf(load)));
			if (seller)
				LF_Utils.NotifyEntity(seller, "#LF-Trader_SaleRefused", "#LF-Trader_SaleRefused_Title", 3.0);
			return LF_ETraderSale.NO_ITEM;
		}

		return LF_SellPartial.Sell(seller, load, traderOwner, units);
	}

	//------------------------------------------------------------------------------------------------
	static float Now()
	{
		World world = GetGame().GetWorld();
		if (!world)
			return 0;

		return world.GetWorldTime();
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_CachedOwner = null;
		s_CachedUser = null;
		s_fCachedAt = -1;
		s_CachedLoad = null;
	}
}

//------------------------------------------------------------------------------------------------
//! Client only: the server's prices for the part rows of the load the player carries at one buyer. Asked when the
//! buyer, the load or its pieces change, and every few seconds while the rows show (the market moves). Nothing here
//! is authority: the sale is priced again on the server.
class LF_SellPartialQuoteLive
{
	static const int ASK_GAP_MS = 1000;		// lf-fixed: at most one quote ask a second, like the trader's sell rows
	static const int REFRESH_MS = 8000;		// lf-fixed: refresh of an unchanged quote while the rows show (market drift)

	// No static initializers (the engine budget, validate-static-init-budget): the flags say whether the ids are set.
	protected static bool s_bAsked;
	protected static RplId s_AskedTraderId;
	protected static RplId s_AskedLoadId;
	protected static int s_iAskedPieces;
	protected static float s_fAskedAt;

	protected static bool s_bReplied;
	protected static RplId s_ReplyTraderId;
	protected static RplId s_ReplyLoadId;
	protected static int s_iReplyPieces;
	protected static int s_iOnePrice;
	protected static int s_iHalfPrice;

	//------------------------------------------------------------------------------------------------
	//! Client: asks for prices when the buyer or the load changed, or the quote is old.
	static void Near(IEntity owner, IEntity load)
	{
		RplId traderId = LF_NetworkUtils.GetRplId(owner);
		RplId loadId = LF_NetworkUtils.GetRplId(load);
		if (!traderId.IsValid() || !loadId.IsValid())
			return;

		float now = LF_SellPartialRows.Now();
		float since = now - s_fAskedAt;
		if (s_bAsked && since < ASK_GAP_MS)
			return;

		int pieces = LF_HaulSack.PiecesOf(load);
		bool same = s_bAsked && traderId == s_AskedTraderId && loadId == s_AskedLoadId && pieces == s_iAskedPieces;
		if (same && since < REFRESH_MS)
			return;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
			return;

		s_bAsked = true;
		s_AskedTraderId = traderId;
		s_AskedLoadId = loadId;
		s_iAskedPieces = pieces;
		s_fAskedAt = now;
		controller.LF_RequestSellPartQuote(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the server's prices arrived.
	static void OnReply(RplId traderId, RplId loadId, int pieces, int onePrice, int halfPrice)
	{
		s_bReplied = true;
		s_ReplyTraderId = traderId;
		s_ReplyLoadId = loadId;
		s_iReplyPieces = pieces;
		s_iOnePrice = onePrice;
		s_iHalfPrice = halfPrice;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The server's price for the \p mode row on \p load at the buyer on \p owner, or
	//! LF_TraderSellRows.UNKNOWN when no answer for this buyer, load and piece count came yet.
	static int Price(IEntity owner, IEntity load, int mode)
	{
		RplId traderId = LF_NetworkUtils.GetRplId(owner);
		RplId loadId = LF_NetworkUtils.GetRplId(load);
		if (!s_bReplied || !traderId.IsValid() || traderId != s_ReplyTraderId || loadId != s_ReplyLoadId || LF_HaulSack.PiecesOf(load) != s_iReplyPieces)
			return LF_TraderSellRows.UNKNOWN;

		if (mode == LF_ESellPartMode.HALF)
			return s_iHalfPrice;
		return s_iOnePrice;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_bAsked = false;
		s_bReplied = false;
		s_AskedTraderId = RplId.Invalid();
		s_AskedLoadId = RplId.Invalid();
		s_iAskedPieces = 0;
		s_fAskedAt = 0;
		s_ReplyTraderId = RplId.Invalid();
		s_ReplyLoadId = RplId.Invalid();
		s_iReplyPieces = 0;
		s_iOnePrice = 0;
		s_iHalfPrice = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of the part rows' statics (LF_StaticReset finds it by reflection).
class LF_SellPartialRows_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_SellPartialRows";
	}

	override void Apply()
	{
		LF_SellPartialRows.ResetStatics();
		LF_SellPartialQuoteLive.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! One part row of a buyer's in-world sell list: "Sell 1 <piece> from the crate: $X" (m_iMode ONE) or "Sell half the
//! crate (4 of 8): $Y" (m_iMode HALF). Shown only while the player carries a load of more than one piece that this
//! buyer takes.
[BaseContainerProps()]
class LF_SellPartialAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(LF_ESellPartMode), desc: "Which part of the carried load this row sells")]
	protected LF_ESellPartMode m_iMode;

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !LF_Systems.IsEnabled(LF_OpenTraderAction.SYSTEM))
			return false;

		IEntity load = LF_SellPartialRows.CachedLoadFor(GetOwner(), user);
		if (!load || LF_SellPartialRows.UnitsFor(m_iMode, LF_HaulSack.PiecesOf(load)) <= 0)
			return false;

		// Only the local player's own rows ask the server for prices; the ONE row asks for both.
		if (m_iMode == LF_ESellPartMode.ONE && LF_CounterAccess.IsLocalActor(user, LF_Utils.GetLocalCharacter()))
			LF_SellPartialQuoteLive.Near(GetOwner(), load);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity load = LF_SellPartialRows.CachedLoadFor(GetOwner(), user);
		if (!load)
			return false;

		// A known price of 0 is a buyer that is full: say so, sell nothing.
		if (LF_SellPartialQuoteLive.Price(GetOwner(), load, m_iMode) == 0)
		{
			SetCannotPerformReason("#LF-Trader_NotBuyingLoad");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		IEntity load = LF_SellPartialRows.CachedLoadFor(owner, LF_Utils.GetLocalCharacter());
		if (!load)
			return false;

		int pieces = LF_HaulSack.PiecesOf(load);
		int price = LF_SellPartialQuoteLive.Price(owner, load, m_iMode);
		string noun = WidgetManager.Translate(LF_TraderSellRows.LoadNounKeyFor(LF_HaulSack.IsCrate(load)));
		if (m_iMode == LF_ESellPartMode.HALF)
		{
			string half = LF_SellPartialRows.UnitsFor(m_iMode, pieces).ToString();
			if (price > 0)
				outName = LF_Terms.Text("#LF-SellPartial_Half", noun, half, pieces.ToString(), price.ToString());
			else
				outName = LF_Terms.Text("#LF-SellPartial_HalfAsk", noun, half, pieces.ToString());
			return true;
		}

		string name = WidgetManager.Translate(LF_ShopManagerComponent.ResolveDisplayName(LF_HaulSack.GoodOf(load)));
		if (price > 0)
			outName = LF_Terms.Text("#LF-SellPartial_One", name, noun, price.ToString());
		else
			outName = LF_Terms.Text("#LF-SellPartial_OneAsk", name, noun);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_SellPartial.FEATURE, "part row performed without a buyer or a user");
			return;
		}

		if (!LF_CounterAccess.IsLocalActor(pUserEntity, LF_Utils.GetLocalCharacter()))
			return;

		if (LF_Systems.Refuses(LF_OpenTraderAction.SYSTEM, "part sale row"))
			return;

		IEntity load = LF_SellPartialRows.LoadFor(pOwnerEntity, pUserEntity);
		if (!load)
		{
			LF_Debug.Warn(LF_SellPartial.FEATURE, "part row: no load of the buyer's goods is carried any more");
			return;
		}

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_Debug.Warn(LF_SellPartial.FEATURE, "part row: no local player controller");
			return;
		}

		controller.LF_RequestSellPart(load, pOwnerEntity, m_iMode);
	}
}

//------------------------------------------------------------------------------------------------
//! The part rows' request path rides the player controller, which the client owns for the whole session.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Client: asks for the part rows' prices at the buyer on \p traderOwner.
	void LF_RequestSellPartQuote(IEntity traderOwner)
	{
		RplId traderId = LF_NetworkUtils.GetRplId(traderOwner);
		if (!traderId.IsValid())
		{
			LF_Debug.Warn(LF_SellPartial.FEATURE, "part quote request dropped: the buyer has no replication id");
			return;
		}

		Rpc(RpcAsk_LF_SellPartQuote, traderId);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: a part row: sell the \p mode part of \p load to the buyer on \p traderOwner.
	void LF_RequestSellPart(IEntity load, IEntity traderOwner, LF_ESellPartMode mode)
	{
		RplId loadId = LF_NetworkUtils.GetRplId(load);
		RplId traderId = LF_NetworkUtils.GetRplId(traderOwner);
		if (!loadId.IsValid() || !traderId.IsValid())
		{
			LF_Debug.Warn(LF_SellPartial.FEATURE, "part sale request dropped: the load or the buyer has no replication id");
			return;
		}

		Rpc(RpcAsk_LF_SellPart, loadId, traderId, mode);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: quotes this controller's own character only.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_SellPartQuote(RplId traderId)
	{
		if (!LF_RateLimit.Allow(GetPlayerId(), LF_ERequestKind.INVENTORY, "part sale quote"))
			return;

		IEntity load;
		int pieces;
		int onePrice;
		int halfPrice;
		LF_SellPartialRows.Quote(GetControlledEntity(), LF_NetworkUtils.FindEntityByRplId(traderId), load, pieces, onePrice, halfPrice);
		Rpc(RpcDo_LF_SellPartQuote, traderId, LF_NetworkUtils.GetRplId(load), pieces, onePrice, halfPrice);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_SellPartQuote(RplId traderId, RplId loadId, int pieces, int onePrice, int halfPrice)
	{
		LF_SellPartialQuoteLive.OnReply(traderId, loadId, pieces, onePrice, halfPrice);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the seller is always this controller's own character; the count is the server's (ServerSell).
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_SellPart(RplId loadId, RplId traderId, int mode)
	{
		if (!LF_RateLimit.Allow(GetPlayerId(), LF_ERequestKind.PURCHASE, "part sale"))
			return;

		LF_SellPartialRows.ServerSell(GetControlledEntity(), LF_NetworkUtils.FindEntityByRplId(loadId), LF_NetworkUtils.FindEntityByRplId(traderId), mode);
	}
}
