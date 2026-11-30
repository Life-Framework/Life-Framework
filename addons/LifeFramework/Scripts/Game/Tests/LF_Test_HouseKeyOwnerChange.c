// red-proof: 2026-11-30 bug fix: `tools\cli test --no-build --only LF_Test_HouseKeyOwnerChange` on the unfixed code failed `giving the house up changes its locks (expected 2, got 1)`, `the seller's key and spare no longer open the house (expected 0, got 2)` and `the buyer's key opens the house bought after a lock change (expected 1, got 0)`; green with the owner-change re-key and the purchase key cut for the current lock.
//! houses/key-owner-change (#5316 follow-up): a change of owner changes the locks. The seller re-keys the house
//! and cuts a spare; giving the house up moves it to a new lock, so both of the seller's keys stop opening it and
//! the spare count is zero. A buyer at the sign then gets a key cut for that current lock, which opens the house,
//! and a buy from the market does not re-key again. A direct hand-over to another owner re-keys too, while a load
//! of the "houses" row (ApplyLockState) restores the owner without touching the lock.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseKeyOwnerChange : LF_Test
{
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const ResourceName SIGN = "{2F815241C89039BC}Prefabs/Props/Property/LF_HouseSaleSign.et";
	protected static const string HOUSE_ID = "sale-house-b";
	protected static const string SELLER_UID = "lf-test-keyowner-seller";
	protected static const string BUYER_UID = "lf-test-keyowner-buyer";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/key-owner-change";
	}

	//------------------------------------------------------------------------------------------------
	protected void HouseKeys(IEntity user, notnull array<IEntity> keys)
	{
		keys.Clear();
		SCR_InventoryStorageManagerComponent inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(user);
		if (!inventory)
			return;

		array<IEntity> items = {};
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (LF_Component<LF_KeyComponent>.Find(item))
				keys.Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int Opening(notnull array<IEntity> keys)
	{
		int opening = 0;
		foreach (IEntity key : keys)
		{
			if (LF_HouseSpareKeys.ItemOpens(key, HOUSE_ID))
				opening++;
		}

		return opening;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropKeys(IEntity user)
	{
		if (!user)
			return;

		array<IEntity> keys = {};
		HouseKeys(user, keys);
		foreach (IEntity key : keys)
			SCR_EntityHelper.DeleteEntityAndChildren(key);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PropertyConfig.Reload();
		LF_Properties.ResetStatics();
		LF_HouseSpareKeyTestRows.Forget(HOUSE_ID);
		LF_Test_HouseUnlockPersist.ForgetRow(HOUSE_ID);
		int price = LF_PropertyConfig.HousePrice(HOUSE_ID);
		ctx.True(price > 0, "the example house has a price");

		IEntity seller = LF_TestCharacterFixture.Spawn(ctx);
		IEntity buyer = LF_TestCharacterFixture.Spawn(ctx);
		IEntity marker;
		IEntity sign;
		if (buyer)
		{
			marker = LF_Utils.SpawnEntityPrefab(MARKER, buyer.GetOrigin() + "4 0 4");
			sign = LF_Utils.SpawnEntityPrefab(SIGN, buyer.GetOrigin() + "1 0 0");
		}

		ctx.True(seller && buyer && marker && sign, "two characters, a house marker and a sale sign spawn");
		if (price > 0 && seller && buyer && marker && sign)
			RunOwners(ctx, marker, sign, seller, buyer, price);

		DropKeys(seller);
		DropKeys(buyer);
		LF_TestCharacterFixture.Delete(seller);
		LF_TestCharacterFixture.Delete(buyer);
		LF_TestCharacterFixture.Delete(sign);
		LF_TestCharacterFixture.Delete(marker);
		LF_HouseSpareKeyTestRows.Forget(HOUSE_ID);
		LF_Test_HouseUnlockPersist.ForgetRow(HOUSE_ID);
		LF_Properties.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunOwners(LF_TestContext ctx, IEntity marker, IEntity sign, IEntity seller, IEntity buyer, int price)
	{
		LF_HouseManagerComponent manager = LF_Component<LF_HouseManagerComponent>.Find(marker);
		LF_HouseSaleComponent saleSign = LF_Component<LF_HouseSaleComponent>.Find(sign);
		ctx.True(manager && saleSign, "house manager and sale sign components are there");
		if (!manager || !saleSign)
			return;

		ctx.True(manager.BindIdentifier(HOUSE_ID), "the house takes its identifier");
		saleSign.SetHouseId(HOUSE_ID);
		LF_Houses.BindCharacter(seller, SELLER_UID);
		LF_Houses.BindCharacter(buyer, BUYER_UID);
		LF_Properties.Create(HOUSE_ID);
		LF_Properties.SetOwner(HOUSE_ID, SELLER_UID);
		ctx.Equal(0, LF_HouseSpareKeys.GenerationOf(HOUSE_ID), "a first owner from the market keeps the house's lock");

		// The seller re-keys and cuts a spare: two keys for lock 1.
		LF_MoneyUtils.AddCash(seller, LF_HouseSpareKeys.SPARE_FEE);
		ctx.EqualStr("", LF_HouseSpareKeys.ChangeLocks(manager, seller), "the seller changes the locks");
		ctx.EqualStr("", LF_HouseSpareKeys.CutSpare(manager, seller), "the seller cuts a spare");
		array<IEntity> sellerKeys = {};
		HouseKeys(seller, sellerKeys);
		ctx.Equal(2, sellerKeys.Count(), "the seller holds the fresh key and the spare");
		ctx.Equal(2, Opening(sellerKeys), "both of the seller's keys open the house");

		// The seller gives the house up: a new lock, none of their keys open it, no spares out.
		LF_Properties.SetOwner(HOUSE_ID, "");
		ctx.Equal(2, LF_HouseSpareKeys.GenerationOf(HOUSE_ID), "giving the house up changes its locks");
		ctx.Equal(2, manager.LF_GetKeyGeneration(), "the house replicates the new lock");
		ctx.Equal(0, LF_HouseSpareKeys.SparesOf(HOUSE_ID), "no spares are out after the change of owner");
		HouseKeys(seller, sellerKeys);
		ctx.Equal(0, Opening(sellerKeys), "the seller's key and spare no longer open the house");

		// A buyer at the sign: the purchase key fits the current lock.
		LF_MoneyUtils.AddCash(buyer, price);
		string houseId;
		ctx.Equal(LF_EHouseBuy.BOUGHT, LF_HouseSaleComponent.Buy(buyer, BUYER_UID, houseId, HOUSE_ID), "the buyer buys the re-keyed house");
		ctx.Equal(2, LF_HouseSpareKeys.GenerationOf(HOUSE_ID), "a buy from the market does not re-key again");
		array<IEntity> buyerKeys = {};
		HouseKeys(buyer, buyerKeys);
		ctx.Equal(1, buyerKeys.Count(), "the buyer received one key");
		ctx.Equal(1, Opening(buyerKeys), "the buyer's key opens the house bought after a lock change");
		HouseKeys(seller, sellerKeys);
		ctx.Equal(0, Opening(sellerKeys), "the seller's keys still do not open it");

		// A direct hand-over re-keys; a load of the saved row does not.
		LF_Properties.SetOwner(HOUSE_ID, SELLER_UID);
		ctx.Equal(3, LF_HouseSpareKeys.GenerationOf(HOUSE_ID), "handing the house to another owner changes its locks");
		ctx.Equal(0, Opening(buyerKeys), "the previous owner's key no longer opens it");
		LF_HouseLockRecord saved = LF_HouseLockRecord.Create(HOUSE_ID, true, BUYER_UID);
		manager.ApplyLockState(saved);
		ctx.EqualStr(BUYER_UID, manager.GetOwnerKey(), "the load restores the saved owner");
		ctx.Equal(3, LF_HouseSpareKeys.GenerationOf(HOUSE_ID), "a load of the saved row leaves the lock as it is");

		manager.SetOwner("");
	}
}

//------------------------------------------------------------------------------------------------
//! Takes one house's spare-key row out of the book and the lock table, leaving every other row (a test must not
//! wipe rows another test seeded for the shutdown save).
class LF_HouseSpareKeyTestRows
{
	static void Forget(string houseId)
	{
		array<ref LF_HouseSpareKeyRow> kept = {};
		foreach (LF_HouseSpareKeyRow row : LF_HouseSpareKeys.ExportAll())
		{
			if (row.m_sHouseId != houseId)
				kept.Insert(row);
		}

		LF_HouseSpareKeys.ApplyAll(kept);
		LF_LockComponent.SetKeyGeneration(houseId, 0);
		LF_HouseManagerComponent live = LF_Houses.Find(houseId);
		if (live)
			live.LF_SetKeyState(0, 0);
	}
}
