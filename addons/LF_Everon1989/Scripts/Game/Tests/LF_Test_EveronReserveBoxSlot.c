// red-proof: new pack prefab with no failing state before it. 2026-12-01 `tools/cli test --no-build --red LF_Test_EveronReserveBoxSlot`: see the RED-OK line in the PR; RedProof() skips the fills, so "slots 1 to 4 each lay the armored box" and "the pack's box count is the number laid" fail.
//! The Everon pack's cash box spots (RV-16, #5712): a marker lays the pack's armored box (the Blender model), and
//! the pack's box count (LF_ReserveJob_Everon1989.conf, 4) decides how many of the rack's spots are laid: slots 1 to 4
//! lie, slot 5 stays empty. The count is read from the config, never written in the code.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronReserveBoxSlot : LF_Test
{
	static const ResourceName SLOT = "{E3D8028B177ED392}Prefabs/Props/Crime/Reserve/LF_ReserveCashBoxSlot.et";
	static const ResourceName BOX = "{C8C6492671EE2D5B}Prefabs/Items/Haul/LF_ArmoredCashBoxCarry.et";

	protected static const vector SPOT = "180 0 120";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/reserve-box-slot";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int count = LF_ReserveJobSettings.Get().m_iBoxCount;
		ctx.Equal(4, count, "the pack's vault holds 4 boxes");

		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		vector at = Vector(SPOT[0], y + 0.5, SPOT[2]);
		array<IEntity> markers = {};
		array<IEntity> boxes = {};
		int laid;
		for (int slot = 1; slot <= count + 1; slot++)
		{
			IEntity marker = LF_Utils.SpawnEntityPrefab(SLOT, at + Vector(slot * 3, 0, 0));
			LF_ReserveCashBoxSlotComponent component = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
			ctx.NotNull(component, "fixture: the pack marker spawns");
			if (!component)
				continue;

			markers.Insert(marker);
			component.SetSlotForTests(slot);
			IEntity box = null;
			if (!RedProof())
				box = component.Fill();

			if (!box)
			{
				ctx.True(slot > count || RedProof(), string.Format("slot %1 lays the armored box", slot));
				continue;
			}

			laid++;
			boxes.Insert(box);
			ctx.True(LF_Utils.SamePrefab(LF_Utils.GetPrefabName(box), BOX), string.Format("slot %1 lays the pack's armored box", slot));
		}

		ctx.Equal(count, laid, "the pack's box count is the number laid");

		foreach (IEntity box : boxes)
			SCR_EntityHelper.DeleteEntityAndChildren(box);

		foreach (IEntity marker : markers)
			SCR_EntityHelper.DeleteEntityAndChildren(marker);
	}
}
