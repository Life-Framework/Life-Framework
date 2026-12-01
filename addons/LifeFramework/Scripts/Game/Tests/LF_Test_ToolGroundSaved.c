// red-proof: observed 2026-12-01 `test --only LF_Test_ToolGroundSaved` on Tool_Base without the Persistence component: "the loose pickaxe/axe on the ground is in the world save" failed (the rod passed: it inherits Item_Base); green with the component.
//! persist/tool-ground-saved (#4841): a pickaxe, an axe and a fishing rod lying loose on the ground are in
//! the world save. The pickaxe and axe inherit vanilla Melee_Base, which carries no Persistence component
//! (Item_Base and Weapon_Base do), so the engine never tracked them and a dropped one vanished on restart.
//! Tool_Base now carries the component. The restart itself is proved by persist/tool-condition-restart.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ToolGroundSaved : LF_Test
{
	static const ResourceName AXE = "{9CAC68BA551417A4}Prefabs/Tools/Axe/Axe.et";
	static const ResourceName ROD = "{0327968D17D249FD}Prefabs/Items/Fishing/LF_FishingRod.et";

	override string GetName()
	{
		return "persist/tool-ground-saved";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		PersistenceSystem system = PersistenceSystem.GetInstance();
		ctx.NotNull(system, "the world has a persistence system");
		if (!system)
			return;

		CheckTracked(ctx, system, LF_Test_ZzToolConditionRestart.PICKAXE, "3 0 0", "pickaxe");
		CheckTracked(ctx, system, AXE, "4 0 0", "axe");
		CheckTracked(ctx, system, ROD, "5 0 0", "fishing rod");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckTracked(LF_TestContext ctx, PersistenceSystem system, ResourceName prefab, vector offset, string label)
	{
		vector spot = "200 0 200" + offset;
		spot[1] = GetGame().GetWorld().GetSurfaceY(spot[0], spot[2]) + 0.3;
		IEntity tool = LF_Utils.SpawnEntityPrefab(prefab, spot);
		ctx.NotNull(tool, string.Format("a loose %1 spawns", label));
		if (!tool)
			return;

		ctx.True(system.IsTracked(tool), string.Format("the loose %1 on the ground is in the world save", label));
		LF_TestCharacterFixture.Delete(tool);
	}
}
