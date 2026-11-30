// red-proof: RED-OK licence/flight-desk-prefab, observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_FlightDeskPrefab` (fails with the hook on, 4 assertions: the spawn is skipped). Hook off: green (--only).
//! licence/flight-desk-prefab: the flight school desk is a placeable prop (#5373). Spawned from
//! LF_FlightDesk.et it carries LF_FlightCheckDeskAction beside an RplComponent (a client on a dedicated server
//! reaches the action only through one), has a mesh that resolves, and leaves nothing behind once deleted.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_FlightDeskPrefab : LF_Test
{
	protected static const ResourceName PREFAB = "{3272FEA02F3562EE}Prefabs/Props/Commercial/LF_FlightDesk.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "licence/flight-desk-prefab";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Resource resource = Resource.Load(PREFAB);
		ctx.True(resource && resource.IsValid(), "the flight desk prefab loads");

		IEntity anchor = LF_Places.Find(LF_Bank.PLACE_KIND, LF_TestAnnex.BANK_VAULT);
		ctx.NotNull(anchor, "the annex vault is placed, to spawn the desk near");
		if (!anchor)
			return;

		IEntity desk = null;
		if (!RedProof())
			desk = LF_Utils.SpawnEntityPrefab(PREFAB, anchor.GetOrigin() + "0 -20 0", "0 0 0", false);

		ctx.NotNull(desk, "the flight desk prefab spawns");
		if (!desk)
			return;

		ctx.NotNull(LF_FlightCheckDeskAction.Cast(LF_TestActionFinder.Find(desk, LF_FlightCheckDeskAction)), "the desk carries the Book pilot check action");
		ctx.True(desk.FindComponent(RplComponent) != null, "the desk carries an RplComponent, so the action reaches the server");
		ctx.True(desk.GetVObject() != null, "the desk mesh resolves");
		SCR_EntityHelper.DeleteEntityAndChildren(desk);
	}
}
