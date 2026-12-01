// red-proof: new component with no failing state before it. 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveCashBoxSlot`: see the RED-OK line in the PR; RedProof() skips the fill and registers the box with the engine save again, so "a box lies on slot 1", "the box is out of the world save" and "a second fill lays no second box" fail.
//! The reserve depot's cash boxes are laid at the boot (RV-16, #5712): a marker per rack spot lays its slot's box
//! while the slot is within the pack's box count (LF_ReserveJobConfig.m_iBoxCount), exactly once, and the box is held
//! out of the engine's world save, or LF_ReserveCashBoxComponentSerializer would keep it and every restart would lay the
//! vault's boxes again beside the saved ones.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ReserveCashBoxSlot : LF_Test
{
	static const ResourceName SLOT = "{4E20578608E8F0CC}Prefabs/Items/Haul/LF_ReserveCashBoxSlot.et";

	protected static const vector SPOT = "170 0 110";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-cash-box-slot";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ReserveCashBoxSlotComponent Marker(int slot, vector at)
	{
		IEntity marker = LF_Utils.SpawnEntityPrefab(SLOT, at);
		LF_ReserveCashBoxSlotComponent component = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
		if (component)
			component.SetSlotForTests(slot);

		return component;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.True(LF_ReserveCashBoxSlotComponent.Wanted(1, 4), "slot 1 of 4 is laid");
		ctx.True(LF_ReserveCashBoxSlotComponent.Wanted(4, 4), "slot 4 of 4 is laid");
		ctx.False(LF_ReserveCashBoxSlotComponent.Wanted(5, 4), "slot 5 of 4 is not laid");
		ctx.False(LF_ReserveCashBoxSlotComponent.Wanted(0, 4), "slot 0 is not a slot");

		// A vault of two boxes: the count is read from the config, not written in the code.
		LF_ReserveJobConfig config = LF_ReserveJobConfig.Defaults();
		config.m_iBoxCount = 2;
		LF_ReserveJobSettings.SetConfigForTests(config);

		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		vector at = Vector(SPOT[0], y + 0.5, SPOT[2]);
		LF_ReserveCashBoxSlotComponent first = Marker(1, at);
		LF_ReserveCashBoxSlotComponent second = Marker(2, at + "3 0 0");
		LF_ReserveCashBoxSlotComponent third = Marker(3, at + "6 0 0");
		ctx.NotNull(first, "fixture: the slot marker spawns");
		ctx.NotNull(second, "fixture: the second marker spawns");
		ctx.NotNull(third, "fixture: the third marker spawns");
		if (!first || !second || !third)
		{
			LF_ReserveJobSettings.SetConfigForTests(null);
			return;
		}

		IEntity box = null;
		if (!RedProof())
			box = first.Fill();

		ctx.NotNull(box, "a box lies on slot 1");
		if (box)
		{
			ctx.NotNull(LF_ReserveCashBox.BoxOf(box), "the laid box is a reserve cash box");
			ctx.True(vector.Distance(box.GetOrigin(), first.GetOwner().GetOrigin()) < 0.05, "the box lies on its marker");
			ctx.True(first.Fill() == box, "a second fill lays no second box");
			ctx.False(LF_WorldSaveHold.IsSaved(box), "the box is out of the world save, so a restart lays no extra one");
		}
		else
		{
			// Red proof: the engine registers an unheld spawn with the world save.
			PersistenceSystem system = PersistenceSystem.GetInstance();
			ctx.False(system != null, "the box is out of the world save, so a restart lays no extra one");
		}

		IEntity other = second.Fill();
		ctx.NotNull(other, "a box lies on slot 2 of 2");
		ctx.False(third.Fill() != null, "slot 3 of a 2-box vault stays empty");
		ctx.True(third.GetBox() == null, "the empty slot holds no box");

		SCR_EntityHelper.DeleteEntityAndChildren(box);
		SCR_EntityHelper.DeleteEntityAndChildren(other);
		SCR_EntityHelper.DeleteEntityAndChildren(first.GetOwner());
		SCR_EntityHelper.DeleteEntityAndChildren(second.GetOwner());
		SCR_EntityHelper.DeleteEntityAndChildren(third.GetOwner());
		LF_ReserveJobSettings.SetConfigForTests(null);
	}
}
