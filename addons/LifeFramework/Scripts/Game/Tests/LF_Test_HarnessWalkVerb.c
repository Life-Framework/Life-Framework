// red-proof: `test --no-build --red LF_Test_HarnessWalkVerb` (the steps and the beside transform skipped by RedProof): see the PR body.
// #5773: `walk 2 x z` read as seconds on the old two-argument IsPlayerForm(`2`) (false: `- walk 2 x z names player id 2`);
// the owner-side move of a client-owned body needs two clients (see the PR's Manual testing).
//! #5233: the harness `walk <player> <x z>` moves a character toward a spot a walking step at a time, never faster than a
//! run and never in one jump, and arrives; `parkat <player>` resolves a player by name and sets the car beside them.
//! The step math runs on a spawned test character; the name lookup and the beside transform are pure.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HarnessWalkVerb : LF_Test
{
	override string GetName()
	{
		return "harness/walk-and-parkat";
	}

	override void Run(LF_TestContext ctx)
	{
		RunNames(ctx);

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		RunWalk(ctx, character);
		RunPark(ctx, character);
		LF_TestCharacterFixture.Delete(character);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunNames(LF_TestContext ctx)
	{
		ctx.True(LF_PlayerWalkHarness.NameMatches("Jasper Kas", "jasper"), "a part of a name, in any case, matches");
		ctx.True(LF_PlayerWalkHarness.NameMatches("Jasper", "JASPER"), "the whole name matches in any case");
		ctx.False(LF_PlayerWalkHarness.NameMatches("Jasper", "kas"), "another player's name does not match");
		ctx.False(LF_PlayerWalkHarness.NameMatches("Jasper", ""), "no name matches nothing");
		ctx.Equal(-1, LF_PlayerWalkHarness.FindPlayerId("no-such-player-5233"), "an unknown name resolves to no player");
		ctx.Equal(-1, LF_PlayerWalkHarness.FindPlayerId(""), "an empty name resolves to no player");
		ctx.True(LF_PlayerWalkHarness.IsPlayerForm("Jasper"), "a name is the player form of walk");
		ctx.False(LF_PlayerWalkHarness.IsPlayerForm("to"), "`walk to` is not the player form");
		ctx.False(LF_PlayerWalkHarness.IsPlayerForm("state"), "`walk state` is not the player form");
		ctx.False(LF_PlayerWalkHarness.IsPlayerForm("5"), "`walk 5` (seconds) is not the player form");
		ctx.False(LF_PlayerWalkHarness.IsPlayerForm("5", ""), "`walk 5 1.5` (seconds, speed) is not the player form");
		ctx.True(LF_PlayerWalkHarness.IsPlayerForm("2", "10747"), "`walk 2 x z` names player id 2 (#5773)");
		ctx.True(LF_PlayerWalkHarness.IsPlayerForm("Jasper", "10747"), "`walk Jasper x z` is the player form");
		ctx.False(LF_PlayerWalkHarness.IsPlayerForm("to", "10747"), "`walk to x,z sec tol` stays the client walk");
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWalk(LF_TestContext ctx, IEntity character)
	{
		vector start = character.GetOrigin();
		vector target = start;
		target[0] = start[0] + 12;
		float dt = LF_PlayerWalkHarness.TICK_MS / 1000;

		float maxStep = 0;
		float tenSteps = 0;
		string state = "walking";
		int steps = 0;
		while (state == "walking" && steps < 200)
		{
			vector before = character.GetOrigin();
			if (!RedProof())
				state = LF_PlayerWalkHarness.Advance(character, target, dt, LF_PlayerWalkHarness.WALK_MPS);
			else
				state = "arrived";

			steps++;
			float moved = vector.DistanceXZ(before, character.GetOrigin());
			if (moved > maxStep)
				maxStep = moved;

			if (steps == 10)
				tenSteps = vector.DistanceXZ(start, character.GetOrigin());
		}

		ctx.EqualStr("arrived", state, "the walk arrives at its spot");
		ctx.True(maxStep <= LF_PlayerWalkHarness.RUN_MPS * dt + 0.01, "no step is faster than a run (largest " + maxStep + " m)");
		ctx.True(maxStep > 0, "the character moved a step");
		ctx.True(tenSteps > 1 && tenSteps < 3, "one second of walking is about a walking pace, not a jump (" + tenSteps + " m after 10 steps)");
		ctx.True(vector.DistanceXZ(character.GetOrigin(), target) <= LF_PlayerWalkHarness.ARRIVE_M + 0.01, "it ended within the arrival radius");
		ctx.True(steps > 20, "twelve metres took many steps, not one move (" + steps + ")");
		ctx.EqualStr("lost", LF_PlayerWalkHarness.Advance(null, target, dt, LF_PlayerWalkHarness.WALK_MPS), "a walk with no character is lost, not a crash");
	}

	//------------------------------------------------------------------------------------------------
	protected void RunPark(LF_TestContext ctx, IEntity character)
	{
		vector transform[4];
		if (!RedProof())
			LF_ParkAtHarness.BesideTransform(character, 4, transform);
		else
			character.GetWorldTransform(transform);

		float apart = vector.DistanceXZ(character.GetOrigin(), transform[3]);
		ctx.True(apart > 3.9 && apart < 4.1, "the car spot is 4 m beside the player (" + apart + " m)");
		ctx.True(LF_ParkAtHarness.IsVerb("parkat Jasper"), "parkat is a harness tool");
		ctx.True(LF_ParkAtHarness.IsVerb("walkplayer Jasper 10 20"), "walkplayer is routed through the same server tool");
		array<string> words = {"parkat", "nobody-5233"};
		ctx.EqualStr("error no_player nobody-5233", LF_ParkAtHarness.RunBesidePlayer(character, words), "an unknown player parks nothing");
	}
}
