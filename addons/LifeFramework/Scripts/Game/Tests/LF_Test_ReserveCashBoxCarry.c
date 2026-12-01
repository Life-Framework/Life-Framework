// red-proof: new entry points (LF_ReserveCashBox, its component and open action) with no failing state before them.
// 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveCashBoxCarry`: RED PROOF OK; RedProof() skips the load and the
// open, so "the box loads into the truck", "opening pays $10,000" and "a second open refuses" fail.
//! The reserve depot cash box (RV-7, #5703, D14): the box is a two-handed shoulder load (the hand-carry storage holds
//! it, which holsters the weapon; no pack takes it); "Load into the trunk" puts it in a truck; opened near the vault
//! it refuses, opened away from it pays its $10,000 as marked notes once and is gone; dropping and hoisting it again
//! leaves one box.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ReserveCashBoxCarry : LF_Test
{
	static const ResourceName BOX = "{C4172EBF2648F707}Prefabs/Items/Haul/LF_ReserveCashBox.et";

	protected static const vector SPOT = "150 0 90";

	protected ref array<IEntity> m_aFound = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-cash-box-carry";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		IEntity truck = LF_Utils.SpawnEntityPrefab(LF_VehicleCatalog.S105_LOCKED, Vector(SPOT[0], y + 0.5, SPOT[2]));
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(truck);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		ctx.NotNull(truck, "fixture: the getaway car spawns");
		ctx.NotNull(user, "fixture: the robber spawns");
		if (truck && user)
		{
			CheckCarryAndLoad(ctx, truck, user);
			CheckOpen(ctx, user);
			CheckNoDuplicate(ctx, user);
		}

		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		LF_MarkedCash.Take(user, LF_MarkedCash.Count(user), "test cleanup");
		LF_TestCharacterFixture.Delete(user);
		SCR_EntityHelper.DeleteEntityAndChildren(truck);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCarryAndLoad(LF_TestContext ctx, IEntity truck, IEntity user)
	{
		vector mins, maxs;
		truck.GetBounds(mins, maxs);
		user.SetOrigin(truck.CoordToParent(Vector(maxs[0] + 1, 0, 0)));
		user.Update();

		IEntity box = LF_Utils.SpawnEntityPrefab(BOX, user.GetOrigin() + "0.5 0 0");
		ctx.NotNull(box, "the cash box spawns");
		if (!box)
			return;

		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		ctx.NotNull(component, "the box carries its cash-box component");
		if (component)
			ctx.Equal(10000, component.GetCash(), "a box holds $10,000 (D14)");

		ctx.NotNull(LF_Component<LF_HandCarryComponent>.Find(box), "the box is a hand-carry load (two hands, weapon holstered)");
		ctx.True(LF_ShoulderCarry.Hoist(user, box), "the box goes on the shoulder");
		InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(box);
		bool inHands = false;
		if (item && item.GetParentSlot())
			inHands = LF_HandInventoryStorageComponent.Cast(item.GetParentSlot().GetStorage()) != null;

		ctx.True(inHands, "the carry: the box sits in the hand-carry storage, which holsters the weapon and drops the box on a draw");
		ctx.True(LF_CargoHaulingGate.Refuses(box, null), "the carry: no pack takes the box");
		ctx.Equal(LF_EReserveBoxRefusal.HELD, LF_ReserveCashBox.Check(user, box, true), "a carried box does not open");

		ctx.Equal(0, LF_VehicleLoad.Used(truck), "fixture: the truck is empty");
		if (!RedProof())
			ctx.Equal(LF_EVehicleLoadRefusal.NONE, LF_VehicleLoad.ServerLoad(user, truck), "the box loads into the truck");

		ctx.Equal(1, LF_VehicleLoad.Used(truck), "the truck's storage holds the box");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the shoulder is free after the load");
		if (LF_ShoulderCarry.Carried(user))
			SCR_EntityHelper.DeleteEntityAndChildren(box);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOpen(LF_TestContext ctx, IEntity user)
	{
		IEntity box = LF_Utils.SpawnEntityPrefab(BOX, user.GetOrigin() + "0.8 0 0");
		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		ctx.NotNull(component, "fixture: a box on the ground");
		if (!component)
			return;

		component.SetHome(box.GetOrigin());
		ctx.Equal(LF_EReserveBoxRefusal.AT_VAULT, LF_ReserveCashBox.Open(user, box), "a box opened at the vault refuses");
		ctx.False(component.IsOpened(), "the refused box stays shut");

		// A new box whose home is the vault far away: the crew opens it somewhere safe.
		SCR_EntityHelper.DeleteEntityAndChildren(box);
		box = LF_Utils.SpawnEntityPrefab(BOX, user.GetOrigin() + "0.8 0 0");
		component = LF_ReserveCashBox.BoxOf(box);
		if (!component)
			return;

		component.SetHome(box.GetOrigin() + Vector(LF_ReserveCashBox.SAFE_DISTANCE_M + 50, 0, 0));
		EntityID boxId = box.GetID();
		int notesBefore = LF_MarkedCash.Count(user);
		int paidBefore = LF_ReserveCashBox.GetPaid();
		if (!RedProof())
			ctx.Equal(LF_EReserveBoxRefusal.NONE, LF_ReserveCashBox.Open(user, box), "the box opens away from the vault");

		ctx.Equal(paidBefore + 10000, LF_ReserveCashBox.GetPaid(), "opening pays $10,000");
		ctx.Equal(notesBefore + 10000, LF_MarkedCash.Count(user), "the pay is marked notes in the robber's inventory");
		ctx.True(GetGame().GetWorld().FindEntityByID(boxId) == null, "the opened box is gone");

		IEntity again = GetGame().GetWorld().FindEntityByID(boxId);
		ctx.True(LF_ReserveCashBox.Open(user, again) != LF_EReserveBoxRefusal.NONE, "a second open refuses");
		ctx.Equal(paidBefore + 10000, LF_ReserveCashBox.GetPaid(), "the box pays once");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckNoDuplicate(LF_TestContext ctx, IEntity user)
	{
		vector at = user.GetOrigin() + "0 0 6";
		user.SetOrigin(at);
		user.Update();
		IEntity box = LF_Utils.SpawnEntityPrefab(BOX, at + "0.5 0 0");
		ctx.NotNull(box, "fixture: a box to drop and pick");
		if (!box)
			return;

		ctx.Equal(1, CountBoxes(at), "fixture: one box at the spot");
		for (int i = 0; i < 2; i++)
		{
			ctx.True(LF_ShoulderCarry.Hoist(user, box), "the box is picked up");
			ctx.True(LF_ShoulderCarry.Drop(user), "the box is dropped");
			// The robber walks to where the box landed before picking it up again.
			user.SetOrigin(box.GetOrigin() + "0.5 0 0");
			user.Update();
		}

		ctx.Equal(1, CountBoxes(box.GetOrigin()), "drop and pick leave one box");
		ctx.True(LF_ShoulderCarry.Carried(user) == null, "the dropped box is off the shoulder");
		SCR_EntityHelper.DeleteEntityAndChildren(box);
	}

	//------------------------------------------------------------------------------------------------
	protected int CountBoxes(vector at)
	{
		m_aFound.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(at, 10, AddBox, null, EQueryEntitiesFlags.ALL);
		return m_aFound.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddBox(IEntity e)
	{
		if (LF_ReserveCashBox.IsBox(e) && m_aFound.Find(e) < 0)
			m_aFound.Insert(e);

		return true;
	}
}
