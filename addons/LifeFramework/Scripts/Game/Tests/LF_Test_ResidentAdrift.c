// red-proof: 2026-12-04, `tools\cli test --no-build --red LF_Test_ResidentAdrift`: RedProof() skips the IsAdrift act, so `a body 1.6 m over the floor hovers` and `a body 0.6 m over the floor hovers` fail.
//! #6078: a resident placed on the cafe bench by a clock jump lost the sit a few seconds later and stood 1.6 m over
//! the pavement for good. `LF_ResidentSpawner.IsAdrift` is the rule the sweep puts such a body back on the floor by:
//! further than a doorstep and a stance over the floor under it is hovering; a doorstep, a counter lean and feet on
//! the floor are not.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ResidentAdrift : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "residents/adrift";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		float floorY = 12.47;
		bool high;
		bool mid;
		if (!RedProof())
		{
			high = LF_ResidentSpawner.IsAdrift(floorY + 1.6, floorY);
			mid = LF_ResidentSpawner.IsAdrift(floorY + 0.6, floorY);
		}

		ctx.True(high, "a body 1.6 m over the floor hovers");
		ctx.True(mid, "a body 0.6 m over the floor hovers");
		ctx.True(!LF_ResidentSpawner.IsAdrift(floorY, floorY), "feet on the floor do not hover");
		ctx.True(!LF_ResidentSpawner.IsAdrift(floorY + 0.2, floorY), "a doorstep high does not hover");
		ctx.True(!LF_ResidentSpawner.IsAdrift(floorY - 0.1, floorY), "feet a little under the probed floor do not hover");
	}
}
