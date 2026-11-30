// red-proof: with RedProof() on the marker's building is never registered, so the lock action has no building to shut and `a stranger is refused at the door after the owner locks` fails. Run `tools\cli test --no-build --red LF_Test_HouseSignOwnerActions`.
//! houses/sign-owner-actions (#5312): the sale sign of a bought vanilla house gives its owner and a key holder
//! "Lock house" / "Unlock house" and gives only the owner "Make this my spawn". A stranger is offered neither,
//! and a forged perform by a stranger changes nothing. Unlock opens the house's vanilla doors to a stranger,
//! lock shuts them again. A house with no spawn component wakes its player at the sign.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseSignOwnerActions : LF_Test
{
	protected static const ResourceName HOUSE = "{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et";
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const ResourceName SIGN = "{2F815241C89039BC}Prefabs/Props/Property/LF_HouseSaleSign.et";
	protected static const ResourceName KEY = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";
	protected static const string HOUSE_ID = "sale-house-a";
	protected static const string OWNER_UID = "lf-test-sign-owner";
	protected static const string HOLDER_UID = "lf-test-sign-holder";
	protected static const string STRANGER_UID = "lf-test-sign-stranger";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/sign-owner-actions";
	}

	//------------------------------------------------------------------------------------------------
	protected BaseUserAction FindAction(IEntity sign, typename type)
	{
		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(sign.FindComponent(BaseActionsManagerComponent));
		if (!manager)
			return null;

		array<BaseUserAction> actions = {};
		manager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			if (action.Type() == type)
				return action;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity FindDoor(IEntity entity)
	{
		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (manager && entity.FindComponent(BaseDoorComponent))
		{
			array<BaseUserAction> actions = {};
			manager.GetActionsList(actions);
			foreach (BaseUserAction action : actions)
			{
				if (SCR_DoorUserAction.Cast(action))
					return entity;
			}
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			IEntity found = FindDoor(child);
			if (found)
				return found;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PropertyConfig.Reload();
		LF_Properties.ResetStatics();
		BaseWorld world = GetGame().GetWorld();
		vector at = "60 0 140";
		at[1] = world.GetSurfaceY(at[0], at[2]);
		IEntity house = LF_Utils.SpawnEntityPrefab(HOUSE, at);
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		IEntity holder = LF_TestCharacterFixture.Spawn(ctx);
		IEntity stranger = LF_TestCharacterFixture.Spawn(ctx);
		IEntity key = LF_Utils.SpawnEntityPrefab(KEY, "60 0 150");
		IEntity marker;
		IEntity sign;
		ctx.NotNull(house, "a vanilla house spawns");
		ctx.NotNull(key, "the house key spawns");
		if (house && owner && holder && stranger && key)
			RunHouse(ctx, house, owner, holder, stranger, key, marker, sign);

		LF_TestCharacterFixture.Delete(owner);
		LF_TestCharacterFixture.Delete(holder);
		LF_TestCharacterFixture.Delete(stranger);
		if (key)
			LF_TestCharacterFixture.Delete(key);

		if (sign)
			SCR_EntityHelper.DeleteEntityAndChildren(sign);

		if (marker)
			SCR_EntityHelper.DeleteEntityAndChildren(marker);

		if (house)
			SCR_EntityHelper.DeleteEntityAndChildren(house);

		LF_HouseSpareKeyTestRows.Forget(HOUSE_ID); // its change of owner re-keyed the shared example house
		LF_Houses.ResetStatics();
		LF_Properties.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunHouse(LF_TestContext ctx, IEntity house, IEntity owner, IEntity holder, IEntity stranger, IEntity key, out IEntity marker, out IEntity sign)
	{
		IEntity door = FindDoor(house);
		ctx.NotNull(door, "the vanilla house has a door");
		vector mins;
		vector maxs;
		house.GetWorldBounds(mins, maxs);
		marker = LF_Utils.SpawnEntityPrefab(MARKER, (mins + maxs) * 0.5);
		sign = LF_Utils.SpawnEntityPrefab(SIGN, "62 0 150");
		ctx.NotNull(marker, "the house marker spawns");
		ctx.NotNull(sign, "the sale sign spawns");
		if (!door || !marker || !sign)
			return;

		LF_BuildingLockComponent lock = LF_Component<LF_BuildingLockComponent>.Find(marker);
		LF_HouseManagerComponent manager = LF_Component<LF_HouseManagerComponent>.Find(marker);
		LF_HouseSaleComponent saleSign = LF_Component<LF_HouseSaleComponent>.Find(sign);
		LF_KeyComponent keyComponent = LF_Component<LF_KeyComponent>.Find(key);
		ctx.True(lock && manager && saleSign && keyComponent, "marker, house manager, sale sign and key components are there");
		if (!lock || !manager || !saleSign || !keyComponent)
			return;

		ctx.True(manager.BindIdentifier(HOUSE_ID), "the house takes its identifier");
		if (!RedProof())
			ctx.True(lock.RegisterNow(), "the marker finds and locks its building");

		saleSign.SetHouseId(HOUSE_ID);
		keyComponent.SetHouseIdentifier(HOUSE_ID);
		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(holder);
		ctx.True(storage && storage.TryInsertItem(key, EStoragePurpose.PURPOSE_DEPOSIT), "the key goes into the holder's pockets");
		LF_Houses.BindCharacter(owner, OWNER_UID);
		LF_Houses.BindCharacter(holder, HOLDER_UID);
		LF_Houses.BindCharacter(stranger, STRANGER_UID);
		LF_Properties.Create(HOUSE_ID);
		LF_Properties.SetOwner(HOUSE_ID, OWNER_UID);
		ctx.True(saleSign.IsOwned(), "the sign knows the house is sold");

		LF_HouseSignLockAction lockAction = LF_HouseSignLockAction.Cast(FindAction(sign, LF_HouseSignLockAction));
		LF_HouseSignSpawnAction spawnAction = LF_HouseSignSpawnAction.Cast(FindAction(sign, LF_HouseSignSpawnAction));
		ctx.NotNull(lockAction, "the sign carries the lock action");
		ctx.NotNull(spawnAction, "the sign carries the spawn action");
		if (!lockAction || !spawnAction)
			return;

		// Who is offered what.
		ctx.True(lockAction.CanBeShownScript(owner), "the owner sees the lock action");
		ctx.True(lockAction.CanBeShownScript(holder), "a key holder sees the lock action");
		ctx.False(lockAction.CanBeShownScript(stranger), "a stranger does not see the lock action");
		ctx.True(spawnAction.CanBeShownScript(owner), "the owner sees 'Make this my spawn'");
		ctx.False(spawnAction.CanBeShownScript(holder), "a key holder does not see 'Make this my spawn'");
		ctx.False(spawnAction.CanBeShownScript(stranger), "a stranger does not see 'Make this my spawn'");

		// A sale shuts the house; the owner unlocks it, the stranger walks in, the holder locks it again.
		string name;
		lockAction.GetActionNameScript(name);
		ctx.EqualStr("#LF-HouseLock_Unlock", name, "a sold house starts locked and offers 'Unlock house'");
		ctx.False(LF_BuildingLocks.ReasonFor(door, stranger).IsEmpty(), "a stranger is refused at the door of the sold house");
		lockAction.PerformAction(sign, stranger);
		ctx.False(LF_BuildingLocks.ReasonFor(door, stranger).IsEmpty(), "a stranger's forged unlock changes nothing");

		lockAction.PerformAction(sign, owner);
		ctx.EqualStr("", LF_BuildingLocks.ReasonFor(door, stranger), "the owner's unlock opens the door for a stranger");
		lockAction.GetActionNameScript(name);
		ctx.EqualStr("#LF-HouseLock_Lock", name, "an open house offers 'Lock house'");

		lockAction.PerformAction(sign, holder);
		ctx.False(LF_BuildingLocks.ReasonFor(door, stranger).IsEmpty(), "a key holder's lock shuts the door again");
		ctx.EqualStr("", LF_BuildingLocks.ReasonFor(door, owner), "the owner still passes");

		// Spawn: only the owner; the stranger and holder are refused; no spawn component means the sign.
		spawnAction.PerformAction(sign, holder);
		ctx.EqualStr("", LF_Properties.SpawnHouseOf(HOLDER_UID), "a key holder's forged spawn change is refused");
		spawnAction.PerformAction(sign, owner);
		ctx.EqualStr(HOUSE_ID, LF_Properties.SpawnHouseOf(OWNER_UID), "the owner makes it their spawn house");
		vector position;
		vector angles;
		ctx.True(LF_HouseSignOwner.SignSpawnPoint(HOUSE_ID, position, angles), "a house with no spawn component has the sign as its point");
		ctx.True(vector.Distance(position, sign.GetOrigin()) < 0.5, "the point is the sign itself");

		// Leave the shared example house unowned: later tests sell it too.
		LF_Properties.SetOwner(HOUSE_ID, "");
	}
}
