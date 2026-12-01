// red-proof: observed 2026-12-01 with `tools/cli test --no-build --red LF_Test_TowCallDispatch`: RED-OK (RedProof() skips every Observe, so no tow call is ever posted: `an abandoned car posts a tow call`, `a car left on a road posts a tow call after five minutes` fail).

//! A tow call on dispatch (#5731): a car the abandoned-car sweep is going to tow, or one left on a road,
//! becomes one TOW call on the police board with its place; a towed car, a moved car or one somebody
//! came back to closes it. The attended, police, stolen and garage-side cars never post one, a second
//! scan of the same car posts no second call, and a road car is reported sooner than a parked one.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TowCallDispatch : LF_Test
{
	protected static const string CAR = "tow-call-car";
	protected static const string OTHER = "tow-call-other";
	protected static const string PLACE = "grid 003-004";
	protected static const int T0 = 1800000000;
	protected static const int TOW_AFTER = 3600;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/tow-call-dispatch";
	}

	//------------------------------------------------------------------------------------------------
	//! One scan of a car; skipped under the red proof.
	protected bool Scan(string vehicleId, bool present, bool attended, bool exempt, bool onRoad, vector at, int now)
	{
		if (RedProof())
			return false;

		return LF_TowCalls.Observe(vehicleId, present, attended, exempt, onRoad, PLACE, at, now, TOW_AFTER);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PoliceCalls.ResetStatics();
		LF_TowCalls.ResetStatics();
		vector spot = Vector(300, 0, 400);

		// The rule: a parked car waits half the sweep's delay, a road car five minutes, never under a minute.
		ctx.Equal(1800, LF_TowCallRules.WaitSeconds(false, TOW_AFTER), "a parked car is reported at half the sweep's delay");
		ctx.Equal(300, LF_TowCallRules.WaitSeconds(true, TOW_AFTER), "a car on a road is reported sooner");
		ctx.Equal(60, LF_TowCallRules.WaitSeconds(false, 60), "no car is reported inside a minute");
		ctx.True(LF_TowCallRules.Qualifies(false, false, false, false, false, false, T0, T0 + 1800, TOW_AFTER), "an abandoned car qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, false, false, false, false, false, T0, T0 + 1799, TOW_AFTER), "an abandoned car is not reported early");
		ctx.True(LF_TowCallRules.Qualifies(false, false, false, false, false, true, T0, T0 + 300, TOW_AFTER), "a road car qualifies after five minutes");
		ctx.False(LF_TowCallRules.Qualifies(true, false, false, false, false, true, T0, T0 + 9999, TOW_AFTER), "an occupied car never qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, true, false, false, false, true, T0, T0 + 9999, TOW_AFTER), "a car its owner stands beside never qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, false, true, false, false, true, T0, T0 + 9999, TOW_AFTER), "a police car never qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, false, false, true, false, true, T0, T0 + 9999, TOW_AFTER), "a car beside a garage never qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, false, false, false, true, true, T0, T0 + 9999, TOW_AFTER), "a stolen car never qualifies");
		ctx.False(LF_TowCallRules.Qualifies(false, false, false, false, false, true, 0, T0, TOW_AFTER), "a car not yet seen unattended never qualifies");
		ctx.True(LF_TowCallRules.Moved(spot, spot + Vector(25, 0, 0)), "25 m away is moved");
		ctx.False(LF_TowCallRules.Moved(spot, spot + Vector(5, 0, 0)), "5 m away is the same spot");

		// A parked car: first seen, not yet reported; then one call, never two.
		ctx.False(Scan(CAR, true, false, false, false, spot, T0), "a car first seen unattended posts nothing");
		ctx.Equal(0, LF_PoliceCalls.OpenCount(), "no call yet");
		ctx.True(Scan(CAR, true, false, false, false, spot, T0 + 1800), "an abandoned car posts a tow call");
		LF_PoliceCall call = LF_TowCalls.CallOf(CAR);
		ctx.True(call != null, "the call is on the board");
		if (call)
		{
			ctx.EqualStr(LF_TowCalls.KIND_TOW, call.m_sKind, "it is a tow call");
			ctx.EqualStr(PLACE, call.m_sSite, "it carries the car's place");
			ctx.True(call.m_bHasPosition, "it carries the car's position for the waypoint");
			ctx.True(vector.Distance(spot, call.m_vPosition) < 0.1, "the position is where the car stands");
			ctx.True(LF_PoliceCalls.OldestOpenFor(LF_PoliceRanks.PATROL) == call, "a patrol officer can take it at the board");
		}

		Scan(CAR, true, false, false, false, spot, T0 + 1830);
		Scan(CAR, true, false, false, false, spot, T0 + 1860);
		ctx.Equal(1, LF_PoliceCalls.OpenCount(), "scanning the same car again posts no second call");

		// A towed car closes it (the car is off the street).
		Scan(CAR, false, false, false, false, vector.Zero, T0 + 1890);
		ctx.True(LF_TowCalls.CallOf(CAR) == null, "a towed car closes its call");
		ctx.Equal(0, LF_PoliceCalls.OpenCount(), "no open call is left");

		// A road car is reported after five minutes; a moved car closes it and starts its clock again.
		ctx.False(Scan(OTHER, true, false, false, true, spot, T0), "a road car first seen posts nothing");
		ctx.True(Scan(OTHER, true, false, false, true, spot, T0 + 300), "a car left on a road posts a tow call after five minutes");
		ctx.True(LF_TowCalls.CallOf(OTHER) != null, "the road car's call is open");
		ctx.False(Scan(OTHER, true, false, false, true, spot + Vector(40, 0, 0), T0 + 330), "a moved car closes its call");
		ctx.True(LF_TowCalls.CallOf(OTHER) == null, "the moved car has no call");
		ctx.False(Scan(OTHER, true, false, false, true, spot + Vector(40, 0, 0), T0 + 600), "its clock started again where it stopped");
		ctx.True(Scan(OTHER, true, false, false, true, spot + Vector(40, 0, 0), T0 + 630), "left again, it posts a new call");

		// Somebody sits in it, or it becomes exempt: the call closes.
		ctx.False(Scan(OTHER, true, true, false, true, spot + Vector(40, 0, 0), T0 + 660), "an occupied car closes its call");
		ctx.True(LF_TowCalls.CallOf(OTHER) == null, "an attended car has no call");

		// An exempt car (police, stolen, beside a garage) is never reported.
		ctx.False(Scan(CAR, true, false, true, true, spot, T0 + 5000), "an exempt car is watched not at all");
		ctx.False(Scan(CAR, true, false, true, true, spot, T0 + 9000), "an exempt car never posts");
		ctx.Equal(0, LF_PoliceCalls.OpenCount(), "no call stands for an exempt car");

		LF_PoliceCalls.ResetStatics();
		LF_TowCalls.ResetStatics();
	}
}
