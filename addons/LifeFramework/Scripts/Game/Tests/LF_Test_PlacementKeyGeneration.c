// red-proof: 2026-11-30 bug fix: `tools\cli test --no-build --only LF_Test_PlacementKeyGeneration` on the unfixed FillHouse (raw IdentifiersMatch) failed `a friend with a key cut after the lock change may place furniture` and `a revoked plain key no longer counts as a key holder`; green once FillHouse goes through LF_LockComponent.KeyOpens.
//! placement/key-generation (#5316 follow-up): furniture placement asks the house's lock, not the raw key text. At
//! a house re-keyed to lock 2 a friend with a key cut for lock 2 is a key holder, while the plain old key and a key
//! for lock 1 are refused. A house never re-keyed still takes its plain key and refuses a lock-marked one. Pure:
//! LF_PlacementPolicy.FillHouse over key identifiers and the lock generation table.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PlacementKeyGeneration : LF_Test
{
	protected static const string HOUSE = "placement-gen-house";
	protected static const string PLAIN_HOUSE = "placement-gen-plain";
	protected static const string OWNER = "placement-gen-owner";
	protected static const string FRIEND = "placement-gen-friend";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "placement/key-generation";
	}

	//------------------------------------------------------------------------------------------------
	protected bool Holds(string houseId, string keyId)
	{
		array<string> keys = {keyId};
		LF_PlacementWhoFacts facts = new LF_PlacementWhoFacts();
		LF_PlacementPolicy.FillHouse(houseId, OWNER, FRIEND, keys, facts);
		return facts.m_bKeyHolder;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_LockComponent.SetKeyGeneration(HOUSE, 2);
		LF_LockComponent.SetKeyGeneration(PLAIN_HOUSE, 0);

		ctx.True(Holds(HOUSE, LF_LockComponent.KeyIdFor(HOUSE, 2)), "a friend with a key cut after the lock change may place furniture");
		ctx.False(Holds(HOUSE, HOUSE), "a revoked plain key no longer counts as a key holder");
		ctx.False(Holds(HOUSE, LF_LockComponent.KeyIdFor(HOUSE, 1)), "a key for an older lock no longer counts as a key holder");
		ctx.False(Holds(HOUSE, LF_LockComponent.KeyIdFor(PLAIN_HOUSE, 2)), "a key to another house does not count");
		ctx.True(Holds(PLAIN_HOUSE, PLAIN_HOUSE), "a house never re-keyed still takes its plain key");
		ctx.False(Holds(PLAIN_HOUSE, LF_LockComponent.KeyIdFor(PLAIN_HOUSE, 1)), "a house never re-keyed refuses a lock-marked key");

		LF_LockComponent.SetKeyGeneration(HOUSE, 0);
	}
}
