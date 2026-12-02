// red-proof: 2026-11-29 (#5228): written before LF_WaypointHud.HideForBody existed; the run on the unchanged code did not compile (no such member), green after the change (`--only LF_Test_WaypointHideCuffed`).
//! The arrival marker and the objective line hide for a downed, dead, cuffed or escorted body and come back on release.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_WaypointHideCuffed : LF_Test
{
	override string GetName()
	{
		return "waypoint/hide-cuffed";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ctx.False(LF_WaypointHud.HideForBody(false, false, false), "a free body shows the marker");
		ctx.True(LF_WaypointHud.HideForBody(true, false, false), "a downed or dead body hides it");
		ctx.True(LF_WaypointHud.HideForBody(false, true, false), "a cuffed body hides it");
		ctx.True(LF_WaypointHud.HideForBody(false, false, true), "an escorted body hides it");
		ctx.False(LF_WaypointHud.HideForBody(false, false, false), "released, the marker shows again");
		ctx.False(LF_WaypointHud.OwnerDownOrDead(null), "no character hides nothing");
	}
}
