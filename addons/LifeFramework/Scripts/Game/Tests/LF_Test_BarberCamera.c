// red-proof: 2026-12-03, `--only LF_Test_BarberCamera` before the change: LF_BarberCamera did not exist, so the test could not compile.
//! barber/camera: the barber's preview camera stands in front of the seated face, not behind the head
//! (#6303 follow-up): the shot is `DISTANCE` ahead of a head facing +Z, looks back at it, keeps the face a
//! little right of the screen centre for the sheet on the left, and a blocked shot comes in but never nearer
//! than `MIN_DISTANCE`.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_BarberCamera : LF_Test
{
	override string GetName()
	{
		return "barber/camera";
	}

	override void Run(LF_TestContext ctx)
	{
		vector head = "10 1.2 5";
		vector position;
		vector lookAt;
		float fov;

		// Body facing +Z: the camera stands at +Z of the head, looking back along -Z.
		LF_BarberCamera.Frame(head, "0 0 1", position, lookAt, fov);
		ctx.True(position[2] > head[2] + 0.5, "the camera stands in front of a head facing +Z: " + position);
		ctx.True(Math.AbsFloat(position[2] - head[2] - LF_BarberCamera.DISTANCE) < 0.001, "the camera is DISTANCE ahead: " + position);
		vector dir = lookAt - position;
		dir.Normalize();
		ctx.True(dir[2] < -0.9, "the camera looks back at the face: " + dir);
		ctx.True(vector.Distance(lookAt, head) <= LF_BarberCamera.FACE_SHIFT + 0.001, "the camera looks at the head: " + lookAt);
		ctx.True(fov > 20 && fov < 60, "the lens is a portrait lens: " + fov);

		// A body facing -X: the same shot turned with it, the sitter's own side kept.
		LF_BarberCamera.Frame(head, "-1 0 0", position, lookAt, fov);
		ctx.True(position[0] < head[0] - 0.5, "the camera stands in front of a head facing -X: " + position);
		ctx.True(Math.AbsFloat(position[2] - head[2]) < 0.3, "the turned shot stays level with the head: " + position);

		// A tilted body (a seat leaning back) never tips the shot up or down.
		LF_BarberCamera.Frame(head, "0 0.5 1", position, lookAt, fov);
		ctx.True(Math.AbsFloat(position[1] - head[1] - LF_BarberCamera.EYE_UP) < 0.001, "a leaning body keeps the shot level: " + position);

		// Collision: nothing in the way keeps the distance; a near hit comes in but never closer than the minimum.
		ctx.True(Math.AbsFloat(LF_BarberCamera.DistanceFor(1) - LF_BarberCamera.DISTANCE) < 0.001, "a clear shot keeps its distance");
		float near = LF_BarberCamera.DistanceFor(0.8);
		ctx.True(near < LF_BarberCamera.DISTANCE && near >= LF_BarberCamera.MIN_DISTANCE, "a blocked shot comes in: " + near);
		ctx.True(Math.AbsFloat(LF_BarberCamera.DistanceFor(0.05) - LF_BarberCamera.MIN_DISTANCE) < 0.001, "a wall at the face never puts the camera inside the head");

		// Nothing taken: no camera is active, and stopping or finishing with none is safe.
		ctx.False(LF_BarberCamera.IsActive(), "no barber camera runs in the test world");
		LF_BarberCamera.Stop();
		LF_BarberCamera.Finish();
		ctx.False(LF_BarberCamera.IsActive(), "finishing with no camera stays quiet");
	}
}
