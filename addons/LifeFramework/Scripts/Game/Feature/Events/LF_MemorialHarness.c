// Harness verb `memorialbell <x> <y> <z> <radius> <strokes>` (client side; #3464): rings the memorial's church bells on THIS client
// as the rite's RPC would, from the point x,y,z with the given search radius, so a sound proof can reach the
// calendar-bell fallback (a small radius around the church's bell carrier misses the vanilla bell). Answers `asked`; the
// proof reads the `[LFDebug:Events] memorial bells:` and `[LFDebug:Calendar] play memorial_toll` lines.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "memorialbell")
			return super.Handle(cmd);

		float x = cmd.Arg1.ToFloat();
		float y = cmd.Arg2.ToFloat();
		float z = cmd.Arg3.ToFloat();
		float radius = cmd.Arg4.ToFloat();
		int strokes = cmd.Arg5.ToInt();
		if (radius <= 0 || strokes <= 0)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "need x y z radius strokes");
			return true;
		}

		vector at = Vector(x, y, z);
		LF_MemorialBells.Ring(at, radius, strokes);
		LF_AgentHarness.Answer(cmd.Id, "ok", string.Format("asked memorial bells at %1 radius %2 strokes %3", at.ToString(), radius, strokes));
		return true;
	}
}
