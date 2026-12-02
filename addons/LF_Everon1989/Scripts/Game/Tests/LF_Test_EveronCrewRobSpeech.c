// red-proof: Observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EveronCrewRobSpeech` (RED PROOF OK): the hook skips the holder's Hold and Take, so the register and gone checks FAIL (got the start key). The first run of this test, when the attendant lookup missed the NPC (a GenericEntity, not a ChimeraCharacter), failed every line check with got '': the job said nothing, so the checks do guard the speech.
//! #5221 follow-up: under the Everon 1989 header (the pack leg of `tools\cli test`) the crew job at a till
//! is voiced. The pack names the `crew_fuel_attendant` dialogue in the crew robbery overlay and registers it
//! in the dialogue index; the attendant behind the counter says "Okay, okay, take it!" when the job starts,
//! "The register's open, don't shoot!" when the holder holds the till and "They're gone, call the
//! gendarmes!" when the crew has taken the money. With no dialogue named (the core) the attendant stays silent.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronCrewRobSpeech : LF_Test
{
	static const ResourceName CLERK = "{9FF2685A41D86574}Prefabs/Characters/Npcs/LF_FuelClerk.et";
	static const string DIALOGUE = "crew_fuel_attendant";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/crew-rob-speech";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_CrewRobMember Member(LF_TestContext ctx, IEntity body, string uid)
	{
		ctx.NotNull(LF_PlayerAccountManager.GetOrCreate(uid), "a civilian account exists for " + uid);
		return LF_CrewRobMember.Make(body, uid);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ATMManager.Reset();
		LF_PlayerAccountManager.Reset();
		LF_CrewRob.ResetStatics();
		LF_CrewRobConfig.Reload();

		LF_CrewRobConfig config = LF_CrewRobConfig.Get();
		ctx.NotNull(config, "the crew robbery table loads");
		if (!config)
			return;

		ctx.EqualStr(DIALOGUE, config.m_sAttendantDialogue, "the pack's crew robbery overlay names the attendant's dialogue");
		LF_DialogueConfig dialogue = LF_Dialogue.ConfigById(DIALOGUE);
		ctx.NotNull(dialogue, "the dialogue index registers the attendant's dialogue");
		if (dialogue)
		{
			ctx.EqualStr("okay", LF_DialogueFlow.SpokenFor(dialogue, LF_CrewRob.SAY_START), "the start key has its line");
			ctx.EqualStr("register", LF_DialogueFlow.SpokenFor(dialogue, LF_CrewRob.SAY_HOLD), "the hold key has its line");
			ctx.EqualStr("gone", LF_DialogueFlow.SpokenFor(dialogue, LF_CrewRob.SAY_GONE), "the take key has its line");
		}

		IEntity holder = LF_TestCharacterFixture.Spawn(ctx);
		IEntity second = LF_TestCharacterFixture.Spawn(ctx);
		if (!holder || !second)
		{
			LF_TestCharacterFixture.Delete(holder);
			LF_TestCharacterFixture.Delete(second);
			return;
		}

		vector spot = holder.GetOrigin();
		IEntity clerk = LF_Utils.SpawnEntityPrefab(CLERK, spot + "0 0 1");
		ctx.NotNull(clerk, "the attendant prefab spawns behind the counter");
		if (clerk)
			Check(ctx, config, holder, second, spot);

		if (clerk)
			SCR_EntityHelper.DeleteEntityAndChildren(clerk);

		LF_CrewRob.ResetStatics();
		LF_CrewRobConfig.Reload();
		LF_TestCharacterFixture.Delete(holder);
		LF_TestCharacterFixture.Delete(second);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, LF_CrewRobConfig config, IEntity holder, IEntity second, vector spot)
	{
		const int POLICE = 99; // the till's officer minimum is the till's own business, not this test's
		array<ref LF_CrewRobMember> crew = {};
		crew.Insert(Member(ctx, holder, "test-crew-speech-holder"));
		crew.Insert(Member(ctx, second, "test-crew-speech-second"));

		LF_RobAction till = new LF_RobAction();
		ctx.EqualStr("", LF_CrewRob.Start(till, spot, crew, POLICE), "the crew starts the job");
		ctx.EqualStr(LF_CrewRob.SAY_START, LF_CrewRob.LastSpoken(), "the attendant gives in when the job starts");

		LF_CrewRobJob job = LF_CrewRob.JobOf(till);
		ctx.NotNull(job, "the till has its job");
		if (!job)
			return;

		// A lookout holding nothing says nothing new.
		LF_CrewRob.Hold(till, crew[1]);
		ctx.EqualStr(LF_CrewRob.SAY_START, LF_CrewRob.LastSpoken(), "a refused hold is not voiced");

		if (!RedProof())
			ctx.EqualStr("", LF_CrewRob.Hold(till, crew[0]), "the holder holds the till");

		ctx.EqualStr(LF_CrewRob.SAY_HOLD, LF_CrewRob.LastSpoken(), "the attendant says the register line when the till is held");

		LF_CrewRob.Step(job, 30);
		if (!RedProof())
			ctx.EqualStr("", LF_CrewRob.TakeMoney(till, crew[0]), "the holder takes the money");

		ctx.EqualStr(LF_CrewRob.SAY_GONE, LF_CrewRob.LastSpoken(), "the attendant says the crew is gone once the money is taken");

		// The core names no dialogue: the same job is silent.
		LF_CrewRob.ResetStatics();
		config.m_sAttendantDialogue = "";
		LF_RobAction quiet = new LF_RobAction();
		ctx.EqualStr("", LF_CrewRob.Start(quiet, spot, crew, POLICE), "a second till's job starts");
		ctx.EqualStr("", LF_CrewRob.LastSpoken(), "with no attendant dialogue named the job is silent");
	}
}
