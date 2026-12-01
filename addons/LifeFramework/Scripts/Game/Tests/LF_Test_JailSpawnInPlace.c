// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_JailSpawnInPlace`: RED PROOF OK (the hook skips LF_Jail.ResolveSpawn, as before #5938: "the cell prisoner is created in the station cell (<4427,12,10665>)" and the prison-term asserts fail). Green with --only.
//------------------------------------------------------------------------------------------------
//! police/jail-spawn-in-place (#5938): a serving prisoner's body is created where they serve, not at
//! the spawn point and moved after. The move ran on the server before the hand-over, so after a restart
//! the owning client took the body in the town square and the prison zone judged a Correctional Center
//! prisoner an escapee. LF_SpawnLogic.GetCreationPosition asks LF_Jail.ResolveSpawn first: the compound's
//! arrival point on the PRISON tier, the station cell on the CELL tier, nothing for a free player.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_JailSpawnInPlace : LF_Test
{
	static const string PRISON_UID = "jspawn-prison";
	static const string CELL_UID = "jspawn-cell";
	static const string FREE_UID = "jspawn-free";
	static const string ZONE_ID = "jspawn-gate";
	//! 40 minutes: above the cell's 10, the Correctional Center term.
	static const int LONG_SECONDS = 2400;
	static const int SHORT_SECONDS = 300;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/jail-spawn-in-place";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		vector oldCell = LF_Jail.GetCellOrigin();
		vector cell = "2000 0 2000";
		vector gate = "48 0 64";
		LF_Jail.SetCellOrigin(cell);
		ctx.True(LF_PrisonZone.AddZone(ZONE_ID, gate, 80), "the compound's prison place is placed");

		ctx.True(LF_Jail.Imprison(PRISON_UID, LONG_SECONDS, 6, null), "the long-term prisoner is jailed");
		ctx.True(LF_Jail.Imprison(CELL_UID, SHORT_SECONDS, 1, null), "the cell prisoner is jailed");
		LF_Custody.OnBooked(PRISON_UID, LF_Jail.GetRemaining(PRISON_UID));
		LF_Custody.OnBooked(CELL_UID, LF_Jail.GetRemaining(CELL_UID));
		ctx.True(LF_Custody.StartTransfer(PRISON_UID), "the long-term prisoner reaches the Correctional Center");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(PRISON_UID), "the long-term prisoner is on the prison term");
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(CELL_UID), "the short sentence is the station cell");

		vector spawnAt = "4427 12 10665";
		bool resolved = Resolve(PRISON_UID, spawnAt);
		ctx.True(resolved, "a prison-term prisoner's spawn is decided by the jail");
		ctx.True(LF_PrisonZone.Contains(spawnAt), string.Format("the prison-term prisoner is created inside the compound (%1)", spawnAt));
		ctx.Equal(LF_EPrisonZoneVerdict.INSIDE, LF_PrisonZone.Judge(PRISON_UID, spawnAt, null, LF_Jail.GetRemaining(PRISON_UID), System.GetUnixTime()), "the zone judge finds them inside, no escapee");
		ctx.False(LF_PrisonBreak.IsEscaped(PRISON_UID), "the prison-term prisoner is not an escapee");

		spawnAt = "4427 12 10665";
		ctx.True(Resolve(CELL_UID, spawnAt), "a cell prisoner's spawn is decided by the jail");
		ctx.True(vector.Distance(spawnAt, cell) < 0.01, string.Format("the cell prisoner is created in the station cell (%1)", spawnAt));

		spawnAt = "4427 12 10665";
		ctx.False(Resolve(FREE_UID, spawnAt), "a free player's spawn is not the jail's");
		ctx.False(Resolve("", spawnAt), "an empty uid is not the jail's");

		// Serve both sentences out so no test prisoner reaches the shutdown save.
		LF_Jail.Advance(PRISON_UID, LONG_SECONDS * 2);
		LF_Jail.Advance(CELL_UID, LONG_SECONDS * 2);
		ctx.False(LF_Jail.IsServing(PRISON_UID) || LF_Jail.IsServing(CELL_UID), "the test prisoners are released");
		LF_Custody.Drop(PRISON_UID);
		LF_Custody.Drop(CELL_UID);
		LF_PrisonZone.RemoveZone(ZONE_ID);
		LF_Jail.SetCellOrigin(oldCell);
	}

	//------------------------------------------------------------------------------------------------
	//! RedProof(): the jail is not asked, as before #5938: the body is created at the spawn point.
	protected bool Resolve(string uid, out vector position)
	{
		if (RedProof())
			return false;

		return LF_Jail.ResolveSpawn(uid, position);
	}
}
