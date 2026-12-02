// LF_SellPartial.c: sell part of a carried crate and keep the rest (#5728, D19). A goods crate (LF_HaulSack kind
// `crate`, or an ore or coal sack) sells whole from its trader row (#5397). This entry sells only some of its pieces:
// the trader prices and pays exactly those (LF_TraderSale.Sell with maxUnits, one price owner, the same checks and
// rollback), the crate opens and the rest stays with the seller as loose pieces. All or nothing: when the rest does
// not fit the seller's storage the crate stays closed, nothing is paid and nothing drops (LF_HaulSack.Unpack).

//------------------------------------------------------------------------------------------------
class LF_SellPartial
{
	static const string FEATURE = "SellPartial";

	//------------------------------------------------------------------------------------------------
	//! Pure: how many pieces a part sale of \p wanted off a load of \p pieces takes. 0 when it is no part sale: an
	//! empty load, nothing asked, or the whole load or more asked (that is the whole-load row's sale).
	static int PartUnits(int pieces, int wanted)
	{
		if (pieces <= 1 || wanted <= 0 || wanted >= pieces)
			return 0;

		return wanted;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sells \p units pieces of the carried \p load to the trader on \p traderOwner; the rest stays with the
	//! seller. Checked and priced like any client sale (untrusted: the load must be carried, the seller in reach).
	//! \return SOLD, or why nothing changed.
	static LF_ETraderSale Sell(IEntity seller, IEntity load, IEntity traderOwner, int units)
	{
		if (!Replication.IsServer())
			return LF_ETraderSale.NOT_SERVER;

		if (!seller)
		{
			LF_Debug.Warn(FEATURE, "part sale refused: no seller");
			return LF_ETraderSale.NO_SELLER;
		}

		if (!load || !LF_HaulSack.IsSack(load))
			return Refuse(seller, "the item is not a loaded crate or sack");

		int pieces = LF_HaulSack.PiecesOf(load);
		int part = PartUnits(pieces, units);
		if (part <= 0)
			return Refuse(seller, string.Format("%1 of %2 pieces is not a part of the load", units, pieces));

		ResourceName good = LF_HaulSack.GoodOf(load);
		// Read before the sale: a sold load is deleted.
		ResourceName loadPrefab = LF_Utils.GetPrefabName(load);
		LF_ETraderSale result = LF_TraderSale.Sell(seller, load, traderOwner, true, part);
		if (result == LF_ETraderSale.SOLD)
			LF_Debug.Info(FEATURE, string.Format("asked %1 of %2 %3 from %4: sold (the Trader line has the units taken); the rest stays with the seller", part, pieces, good, loadPrefab));
		else
			LF_Debug.Warn(FEATURE, string.Format("part sale of %1 of %2 %3 refused (%4); the load stays", part, pieces, good, typename.EnumToString(LF_ETraderSale, result)));

		return result;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the refusal and tells the seller in the trader's own words. \return NO_ITEM.
	protected static LF_ETraderSale Refuse(IEntity seller, string detail)
	{
		LF_Debug.Warn(FEATURE, "part sale refused: " + detail);
		LF_Utils.NotifyEntity(seller, "#LF-Trader_SaleRefused", "#LF-Trader_SaleRefused_Title", 3.0);
		return LF_ETraderSale.NO_ITEM;
	}
}
