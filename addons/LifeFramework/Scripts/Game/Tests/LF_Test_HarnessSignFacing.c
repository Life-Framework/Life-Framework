// red-proof: new helper (LF_AgentHarness.FaceYaw) with no failing state before it; the bug it fixes (a sign's stand spot used the
// side's compass yaw) is only visible in an island session, `node agent-box/session.mjs island-actions --entity Fit_blacklake_shore_sign,Fit_roadfarm_a_sign`
// (aim none on all four sides before, PASS after). RedProof() skips the facing so the plate on the east spot reads the wrong yaw.

//! #6380: `stand` beside a sign puts the reader 1.4 m in front of its face and turns them to look at it, whichever way the plate
//! faces. A compass yaw missed the context sphere of any plate not facing a compass point.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_HarnessSignFacing : LF_Test
{
	override string GetName()
	{
		return "agent-harness/sign-facing";
	}

	override void Run(LF_TestContext ctx)
	{
		vector plate = Vector(100, 5, 200);
		// The blacklake shore plate: angleY 123, its front (+Z) points east-south-east, the reader stands there.
		float yawRad = 123 * Math.DEG2RAD;
		vector reader = plate + Vector(Math.Sin(yawRad), 0, Math.Cos(yawRad)) * LF_AgentHarness.SIGN_STAND_FRONT;

		float yaw = LF_AgentHarness.FaceYaw(reader, plate);
		if (RedProof())
			yaw = LF_AgentHarness.StandYaw("s");

		// Looking along yaw (sin, cos) from the reader must end on the plate: 123 + 180 = 303 = -57 degrees.
		ctx.EqualFloat(-57, yaw, 0.5, "the reader looks back at the plate along its own front");

		// The four compass cases keep CameraStand's convention: at +X of the entity the yaw is -90, at -Z it is 0.
		ctx.EqualFloat(-90, LF_AgentHarness.FaceYaw(Vector(1, 0, 0), vector.Zero), 0.5, "east of the plate faces west");
		ctx.EqualFloat(0, LF_AgentHarness.FaceYaw(Vector(0, 0, -1), vector.Zero), 0.5, "south of the plate faces north");
		ctx.EqualFloat(90, LF_AgentHarness.FaceYaw(Vector(-1, 0, 0), vector.Zero), 0.5, "west of the plate faces east");
		ctx.EqualFloat(180, Math.AbsFloat(LF_AgentHarness.FaceYaw(Vector(0, 0, 1), vector.Zero)), 0.5, "north of the plate faces south");
	}
}
