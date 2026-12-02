// red-proof: observed 2026-11-29 (#5231), `tools\cli test --no-build --red LF_Test_StoreFirstFill`: RED PROOF OK, the skipped first fill failed `a fresh store shows a copy on each stocked apple point by the first fill (expected 12, got 0)`; green with `--only`.

//! The first fill of a store in a fresh world (#5231). A store with its start stock and no saved row
//! shows one copy on every stocked shelf point as soon as the first fill runs, with no restock tick
//! in between; a saved row that reads stock 0 for a line keeps that line empty, and the other lines
//! still fill. The test puts the store back the way it found it.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_StoreFirstFill : LF_Test
{
	override string GetName()
	{
		return "store/first-fill";
	}

	override void Run(LF_TestContext ctx)
	{
		IEntity counter = GetGame().GetWorld().FindEntityByName(LF_Test_StoreShelf.GRID_STORE);
		ctx.NotNull(counter, "the grid general store counter resolves");
		if (!counter)
			return;

		LF_StoreComponent store = LF_Component<LF_StoreComponent>.Find(counter);
		ctx.NotNull(store, "the counter carries LF_StoreComponent");
		if (!store)
			return;

		ResourceName apple = LF_Test_StoreShelf.APPLE;
		ctx.True(store.HasLine(apple), "the store stocks apples");
		if (!store.HasLine(apple))
			return;

		array<ref LF_StoreStockRow> before = LF_Stores.ExportAll();

		// A fresh world: no saved row, nothing on the shelf yet.
		store.ResetToFresh();
		int start = store.GetStock(apple);
		ctx.True(start > 0, "the apple line starts with stock");
		ctx.Equal(0, store.GetShelfCount(apple), "before the first fill the shelf is bare");

		if (!RedProof())
			store.FirstFill();

		ctx.True(store.IsFilled(), "the first fill ran");
		ctx.Equal(start, store.GetStock(apple), "the first fill takes nothing out of the stock");
		int want = ShelfPoints(store, apple, start);
		ctx.True(want > 0, "the apple line has shelf points");
		ctx.Equal(want, store.GetShelfCount(apple), "a fresh store shows a copy on each stocked apple point by the first fill");
		ctx.Equal(want, CopiesStanding(store, apple), "every one of those copies is a live item in the world");

		// A restart whose save reads stock 0 for apples, applied before the first fill.
		store.ResetToFresh();
		array<ref LF_StoreStockRow> rows = new array<ref LF_StoreStockRow>();
		foreach (LF_StoreStockRow row : before)
		{
			if (row.m_sStoreKey != store.GetStoreKey())
				continue;

			LF_StoreStockRow copy = row.Copy();
			if (LF_Utils.SamePrefab(copy.m_sPrefab, apple))
				copy.m_iStock = 0;

			rows.Insert(copy);
		}

		LF_Stores.ApplyAll(rows);
		ctx.Equal(0, store.GetStock(apple), "the saved apple stock of 0 is applied");
		store.FirstFill();
		ctx.Equal(0, store.GetStock(apple), "the first fill does not refill a line saved empty");
		ctx.Equal(0, store.GetShelfCount(apple), "the line saved at 0 stays empty");

		bool otherFilled;
		for (int i = 0; i < store.GetLineCount(); i++)
		{
			ResourceName prefab = store.GetLinePrefab(i);
			if (LF_Utils.SamePrefab(prefab, apple) || store.GetStock(prefab) <= 0)
				continue;

			otherFilled = store.GetShelfCount(prefab) > 0;
			ctx.Equal(ShelfPoints(store, prefab, store.GetStock(prefab)), store.GetShelfCount(prefab), string.Format("the saved line %1 fills to its stock", prefab));
		}

		ctx.True(otherFilled || store.GetLineCount() < 2, "the other lines still fill");

		// Put the store back.
		store.ResetToFresh();
		LF_Stores.ApplyAll(before);
		store.FirstFill();
	}

	//------------------------------------------------------------------------------------------------
	//! The copies a line shows for a stock: one per shelf point, at most the stock.
	protected int ShelfPoints(LF_StoreComponent store, ResourceName prefab, int stock)
	{
		return LF_StoreRules.ShelfCount(stock, store.GetSlotCount(prefab));
	}

	//------------------------------------------------------------------------------------------------
	protected int CopiesStanding(LF_StoreComponent store, ResourceName prefab)
	{
		int count;
		for (int s = 0; s < store.GetSlotCount(prefab); s++)
		{
			if (store.GetShelfItem(prefab, s))
				count++;
		}

		return count;
	}
}
