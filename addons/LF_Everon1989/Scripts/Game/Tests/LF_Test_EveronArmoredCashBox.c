// red-proof: new prefab with no failing state before it. 2026-12-01 `tools/cli test --no-build --red LF_Test_EveronArmoredCashBox`: RED-OK (19 assertions fail with the hook on); the `RedProof()` hook skips the trunk load, so "the carryable armored box loads into the truck" and "the truck's storage holds it" fail.
//! #5703 / RV-6: the pack's carryable cash box is our armored Blender model (not the core stand-in mesh), still the
//! reserve cash box in every rule: $10,000, a two-handed hand carry, no pack takes it, "Load into the trunk" takes it.
//! Sized by the model: 0.77 m long with its end handles, 0.38 m deep, 0.31 m high, so it fits the trunk and the hands.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronArmoredCashBox : LF_Test
{
	static const ResourceName BOX = "{C8C6492671EE2D5B}Prefabs/Items/Haul/LF_ArmoredCashBoxCarry.et";
	static const ResourceName MODEL = "{93F7D9224D6A1A51}Assets/Props/Crime/ArmoredCashBox/ArmoredCashBox.xob";

	protected static const vector SPOT = "160 0 100";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/armored-cash-box";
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
			CheckBox(ctx, truck, user);

		IEntity carried = LF_ShoulderCarry.Carried(user);
		if (carried)
			SCR_EntityHelper.DeleteEntityAndChildren(carried);

		LF_TestCharacterFixture.Delete(user);
		SCR_EntityHelper.DeleteEntityAndChildren(truck);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBox(LF_TestContext ctx, IEntity truck, IEntity user)
	{
		vector mins, maxs;
		truck.GetBounds(mins, maxs);
		user.SetOrigin(truck.CoordToParent(Vector(maxs[0] + 1, 0, 0)));
		user.Update();

		IEntity box = LF_Utils.SpawnEntityPrefab(BOX, user.GetOrigin() + "0.5 0 0");
		ctx.NotNull(box, "the carryable armored cash box spawns");
		if (!box)
			return;

		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		ctx.NotNull(component, "it is the reserve cash box (same component as the core prefab)");
		if (component)
			ctx.Equal(10000, component.GetCash(), "it holds $10,000");

		ctx.NotNull(LF_Component<LF_HandCarryComponent>.Find(box), "it is a two-handed hand carry");

		VObject mesh = box.GetVObject();
		ctx.True(mesh != null, "it has a mesh");
		if (mesh)
			ctx.True(mesh.GetResourceName() == MODEL, "the mesh is our armored cash box model, not the vanilla stand-in");

		vector bmins, bmaxs;
		box.GetBounds(bmins, bmaxs);
		float length = bmaxs[0] - bmins[0];
		float depth = bmaxs[2] - bmins[2];
		float height = bmaxs[1] - bmins[1];
		ctx.True(length > 0.6 && length < 0.9, string.Format("the box is about 0.77 m long with its end handles (%1)", length));
		ctx.True(depth > 0.3 && depth < 0.45, string.Format("the box is about 0.38 m deep (%1)", depth));
		ctx.True(height > 0.25 && height < 0.4, string.Format("the box is about 0.31 m high (%1)", height));

		Physics body = box.GetPhysics();
		ctx.True(body != null, "it has a rigid body");
		if (body)
		{
			ctx.True(body.IsDynamic(), "the body is dynamic (a static prop could not be carried)");
			ctx.True(body.GetMass() > 1, "it has weight");
		}

		ctx.True(LF_ShoulderCarry.Hoist(user, box), "the box goes on the shoulder");
		ctx.True(LF_CargoHaulingGate.Refuses(box, null), "no pack takes the box");

		ctx.Equal(0, LF_VehicleLoad.Used(truck), "fixture: the truck is empty");
		if (!RedProof())
			ctx.Equal(LF_EVehicleLoadRefusal.NONE, LF_VehicleLoad.ServerLoad(user, truck), "the carryable armored box loads into the truck");

		ctx.Equal(1, LF_VehicleLoad.Used(truck), "the truck's storage holds the box");
		if (LF_ShoulderCarry.Carried(user))
			SCR_EntityHelper.DeleteEntityAndChildren(box);
	}
}
