// red-proof: with RedProof() on "Change the locks" is skipped, so the old spare still passes the door's LF_LockComponent and `an old spare no longer opens the door after the lock change` fails. Run `tools\cli test --no-build --red LF_Test_HouseSpareKey`. RED-OK 2026-11-30 (pool lf-testbox).
//! houses/spare-key (#5316): the owner with $200 cuts three spare keys at the sign and has $50 left; a fourth is
//! refused with the count and takes nothing; a stranger is refused. "Change the locks" makes every earlier key fail
//! the door's LF_LockComponent and the vanilla house's marker gate, gives the owner one fresh key that passes, and
//! sets the spare count back to zero. The saved rows put the re-keyed lock back (the restart itself is `wt e2e`).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseSpareKey : LF_Test
{
	protected static const ResourceName HOUSE = "{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et";
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const ResourceName SIGN = "{2F815241C89039BC}Prefabs/Props/Property/LF_HouseSaleSign.et";
	protected static const ResourceName DOOR = "{99D61E9EDBDF3CC8}Prefabs/Structures/BuildingParts/Doors/EL_Door_Base.et";
	protected static const string HOUSE_ID = "spare-key-house";
	protected static const string OWNER_UID = "lf-test-spare-owner";
	protected static const string STRANGER_UID = "lf-test-spare-stranger";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/spare-key";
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
	override void Run(LF_TestContext ctx)
	{
		LF_PropertyConfig.Reload();
		LF_Properties.ResetStatics();
		LF_HouseSpareKeys.ResetStatics();
		LF_LockComponent.ResetKeyGenerations();
		BaseWorld world = GetGame().GetWorld();
		vector at = "60 0 140";
		at[1] = world.GetSurfaceY(at[0], at[2]);
		IEntity house = LF_Utils.SpawnEntityPrefab(HOUSE, at);
		vector mins;
		vector maxs;
		IEntity marker;
		if (house)
		{
			house.GetWorldBounds(mins, maxs);
			marker = LF_Utils.SpawnEntityPrefab(MARKER, (mins + maxs) * 0.5);
		}

		IEntity sign = LF_Utils.SpawnEntityPrefab(SIGN, "62 0 150");
		IEntity door = LF_Utils.SpawnEntityPrefab(DOOR, "64 0 64");
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		IEntity stranger = LF_TestCharacterFixture.Spawn(ctx);
		ctx.True(house && marker && sign && door && owner && stranger, "house, marker, sign, door and two characters spawn");
		if (house && marker && sign && door && owner && stranger)
			RunKeys(ctx, marker, sign, door, owner, stranger);

		array<IEntity> keys = {};
		if (owner)
		{
			HouseKeys(owner, keys);
			foreach (IEntity key : keys)
				SCR_EntityHelper.DeleteEntityAndChildren(key);
		}

		LF_TestCharacterFixture.Delete(owner);
		LF_TestCharacterFixture.Delete(stranger);
		if (door)
			SCR_EntityHelper.DeleteEntityAndChildren(door);

		if (sign)
			SCR_EntityHelper.DeleteEntityAndChildren(sign);

		if (marker)
			SCR_EntityHelper.DeleteEntityAndChildren(marker);

		if (house)
			SCR_EntityHelper.DeleteEntityAndChildren(house);

		LF_HouseSpareKeys.ResetStatics();
		LF_LockComponent.ResetKeyGenerations();
		LF_Houses.ResetStatics();
		LF_Properties.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunKeys(LF_TestContext ctx, IEntity marker, IEntity sign, IEntity door, IEntity owner, IEntity stranger)
	{
		LF_HouseManagerComponent manager = LF_Component<LF_HouseManagerComponent>.Find(marker);
		LF_HouseSaleComponent saleSign = LF_Component<LF_HouseSaleComponent>.Find(sign);
		LF_LockComponent doorLock = LF_Component<LF_LockComponent>.Find(door);
		ctx.True(manager && saleSign && doorLock, "house manager, sale sign and door lock components are there");
		if (!manager || !saleSign || !doorLock)
			return;

		ctx.True(manager.BindIdentifier(HOUSE_ID), "the house takes its identifier");
		saleSign.SetHouseId(HOUSE_ID);
		doorLock.SetHouseIdentifier(HOUSE_ID);
		LF_Houses.BindCharacter(owner, OWNER_UID);
		LF_Houses.BindCharacter(stranger, STRANGER_UID);
		LF_Properties.Create(HOUSE_ID);
		LF_Properties.SetOwner(HOUSE_ID, OWNER_UID);
		ctx.True(saleSign.IsOwned(), "the sign knows the house is sold");

		LF_MoneyUtils.AddCash(owner, 200);
		ctx.Equal(200, LF_MoneyUtils.GetCash(owner), "the owner carries $200");

		// Three spares for $50 each, a fourth refused with nothing taken, a stranger refused.
		for (int i = 0; i < LF_HouseSpareKeys.MAX_SPARES; i++)
			ctx.EqualStr("", LF_HouseSpareKeys.CutSpare(manager, owner), string.Format("the owner cuts spare %1", i + 1));

		ctx.Equal(50, LF_MoneyUtils.GetCash(owner), "three spares cost $150: $50 left");
		ctx.Equal(3, LF_HouseSpareKeys.SparesOf(HOUSE_ID), "three spares are out");
		ctx.Equal(3, manager.LF_GetSpareKeys(), "the house replicates the spare count");
		ctx.EqualStr(LF_HouseSpareKeys.REFUSE_FULL, LF_HouseSpareKeys.CutSpare(manager, owner), "a fourth spare is refused");
		ctx.Equal(50, LF_MoneyUtils.GetCash(owner), "the refused fourth takes no money");
		ctx.EqualStr(LF_HouseSpareKeys.REFUSE_NOT_OWNER, LF_HouseSpareKeys.CutSpare(manager, stranger), "a stranger cannot cut a key");
		ctx.EqualStr(LF_HouseSpareKeys.REFUSE_NOT_OWNER, LF_HouseSpareKeys.ChangeLocks(manager, stranger), "a stranger cannot change the locks");

		array<IEntity> keys = {};
		HouseKeys(owner, keys);
		ctx.Equal(3, keys.Count(), "the three spares are in the owner's pockets");
		if (keys.IsEmpty())
			return;

		IEntity oldSpare = keys[0];
		ctx.True(doorLock.IsValidKey(oldSpare), "a spare opens the door before the lock change");

		// Hand the old spare to the stranger: it lets them through until the locks change.
		InventoryStorageManagerComponent strangerStorage = LF_InventoryUtils.GetResponsibleStorageManager(stranger);
		SCR_InventoryStorageManagerComponent ownerStorage = LF_Component<SCR_InventoryStorageManagerComponent>.Find(owner);
		InventoryItemComponent spareItem = LF_Component<InventoryItemComponent>.Find(oldSpare);
		if (ownerStorage && spareItem && spareItem.GetParentSlot())
			ownerStorage.TryRemoveItemFromStorage(oldSpare, spareItem.GetParentSlot().GetStorage());

		ctx.True(strangerStorage && strangerStorage.TryInsertItem(oldSpare, EStoragePurpose.PURPOSE_DEPOSIT), "the stranger takes the old spare");
		ctx.True(doorLock.UserMayEnter(stranger), "the stranger with a spare passes the door");
		ctx.True(LF_BuildSiteComponent.UserHoldsKey(stranger, HOUSE_ID), "the stranger with a spare passes the house marker's gate");

		if (!RedProof())
			ctx.EqualStr("", LF_HouseSpareKeys.ChangeLocks(manager, owner), "the owner changes the locks");

		ctx.False(doorLock.IsValidKey(oldSpare), "an old spare no longer opens the door after the lock change");
		ctx.False(doorLock.UserMayEnter(stranger), "the stranger with the old spare is refused at the door");
		ctx.False(LF_BuildSiteComponent.UserHoldsKey(stranger, HOUSE_ID), "the old spare no longer passes the house marker's gate");
		ctx.Equal(0, LF_HouseSpareKeys.SparesOf(HOUSE_ID), "the spare count is back to zero");
		ctx.Equal(1, manager.LF_GetKeyGeneration(), "the house replicates the new lock");

		IEntity fresh;
		HouseKeys(owner, keys);
		foreach (IEntity key : keys)
		{
			LF_KeyComponent keyComponent = LF_Component<LF_KeyComponent>.Find(key);
			if (keyComponent.GetHouseIdentifier() == LF_LockComponent.KeyIdFor(HOUSE_ID, 1))
				fresh = key;
		}

		ctx.NotNull(fresh, "the owner received one fresh key");
		ctx.Equal(1, keys.Count(), "the owner's two dead spares were taken back, only the fresh key is left");
		ctx.True(fresh && doorLock.IsValidKey(fresh), "the fresh key opens the door");
		ctx.EqualStr("", LF_HouseSpareKeys.CutSpare(manager, owner), "the owner can cut again after the change");

		// The saved rows bring the new lock back on a fresh book (the true restart is `wt e2e`).
		array<ref LF_HouseSpareKeyRow> rows = LF_HouseSpareKeys.ExportAll();
		LF_HouseSpareKeys.ResetStatics();
		LF_LockComponent.ResetKeyGenerations();
		ctx.True(doorLock.IsValidKey(oldSpare), "with no rows the old spare matches again (what the save must prevent)");
		LF_HouseSpareKeys.ApplyAll(rows);
		ctx.False(doorLock.IsValidKey(oldSpare), "after the saved rows apply, the old spare is still refused");
		ctx.True(fresh && doorLock.IsValidKey(fresh), "after the saved rows apply, the fresh key still opens");
		ctx.Equal(1, LF_HouseSpareKeys.SparesOf(HOUSE_ID), "the spare count comes back from the rows");

		if (oldSpare)
			SCR_EntityHelper.DeleteEntityAndChildren(oldSpare);

		// Leave the house unowned: later tests sell it too.
		LF_Properties.SetOwner(HOUSE_ID, "");
	}
}
