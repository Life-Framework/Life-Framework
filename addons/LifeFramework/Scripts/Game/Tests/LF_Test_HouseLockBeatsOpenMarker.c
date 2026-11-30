// red-proof: 2026-11-30 `tools\cli test --no-build --only LF_Test_HouseLockBeatsOpenMarker` with LF_BuildingLocks.ReasonFor's
// house check removed (the open marker beat every lock): FAIL on both "a stranger is refused ... with an open marker
// inside" lines (#5318). Green with the house check back.
//! houses/house-lock-beats-open-marker (#5318): a building with both a house marker (a home for sale or owned) and a
//! fitted place's open marker stays lockable. On the island sp-b01 sat in a fitted building whose open marker kept every
//! door open, so a locked, owned house let any stranger walk in. The house always wins; a plain private lock still gives
//! way to an open marker (houses/building-lock-private).
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HouseLockBeatsOpenMarker : LF_Test
{
	protected static const ResourceName HOUSE = "{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et";
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const string HOUSE_ID = "sale-house-a";
	protected static const string OPEN_ID = "test-house-beats-open";
	protected static const string OWNER_UID = "lf-test-beats-open-owner";
	protected static const string STRANGER_UID = "lf-test-beats-open-stranger";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/house-lock-beats-open-marker";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		BaseWorld world = GetGame().GetWorld();
		vector at = "60 0 140";
		at[1] = world.GetSurfaceY(at[0], at[2]);
		IEntity house = LF_Utils.SpawnEntityPrefab(HOUSE, at);
		ctx.NotNull(house, "a vanilla house spawns");
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		IEntity stranger = LF_TestCharacterFixture.Spawn(ctx);
		IEntity marker;
		if (house && owner && stranger)
			RunHouse(ctx, house, owner, stranger, marker);

		LF_BuildingLocks.UnregisterOpen(OPEN_ID);
		LF_TestCharacterFixture.Delete(owner);
		LF_TestCharacterFixture.Delete(stranger);
		if (marker)
			SCR_EntityHelper.DeleteEntityAndChildren(marker);

		if (house)
			SCR_EntityHelper.DeleteEntityAndChildren(house);

		LF_HouseSpareKeyTestRows.Forget(HOUSE_ID);
		LF_Houses.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunHouse(LF_TestContext ctx, IEntity house, IEntity owner, IEntity stranger, out IEntity marker)
	{
		IEntity door = FirstDoor(house);
		ctx.NotNull(door, "the house has a child door");
		if (!door)
			return;

		vector mins;
		vector maxs;
		house.GetWorldBounds(mins, maxs);
		vector middle = (mins + maxs) * 0.5;
		marker = LF_Utils.SpawnEntityPrefab(MARKER, middle);
		LF_BuildingLockComponent lock;
		LF_HouseManagerComponent manager;
		if (marker)
		{
			lock = LF_Component<LF_BuildingLockComponent>.Find(marker);
			manager = LF_Component<LF_HouseManagerComponent>.Find(marker);
		}

		ctx.True(lock && manager, "the house marker spawns with its lock and house manager");
		if (!lock || !manager)
			return;

		ctx.True(manager.BindIdentifier(HOUSE_ID), "the house takes its identifier");
		ctx.True(lock.RegisterNow(), "the house marker locks its building");
		LF_Houses.BindCharacter(owner, OWNER_UID);
		LF_Houses.BindCharacter(stranger, STRANGER_UID);

		// A fitted place's open marker in the same building (sp-b01 on the island).
		ctx.True(LF_BuildingLocks.RegisterOpenAt(middle, 25, OPEN_ID), "an open marker finds the same building");
		ctx.True(LF_BuildingLocks.IsHouse(house.GetID()), "the building is a house");

		ctx.False(LF_BuildingLocks.ReasonFor(door, stranger).IsEmpty(), "a stranger is refused at the door of an unowned house even with an open marker inside");

		manager.SetOwner(OWNER_UID);
		ctx.False(LF_BuildingLocks.ReasonFor(door, stranger).IsEmpty(), "a stranger is refused at the door of an owned, locked house with an open marker inside");
		ctx.EqualStr("", LF_BuildingLocks.ReasonFor(door, owner), "the owner still passes");

		// Leave the shared example house unowned: later tests sell it too.
		manager.SetOwner("");
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity FirstDoor(IEntity entity)
	{
		if (entity.FindComponent(BaseDoorComponent) && entity.FindComponent(BaseActionsManagerComponent))
			return entity;

		IEntity child = entity.GetChildren();
		while (child)
		{
			IEntity found = FirstDoor(child);
			if (found)
				return found;

			child = child.GetSibling();
		}

		return null;
	}
}
