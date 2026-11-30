// red-proof: observed 2026-11-30 with `toolscli test --no-build --red LF_Test_EveronBreakSpeech` (RED PROOF OK): the hook skips the dialogue lookups, Old Pascal's and the driver's lines and the radio's subscription, so every speech check fails (for instance "the end went to the same five listeners (expected 10, got 0)"). Before the wiring the same checks fail: the config names no dialogues and nothing says a line.
//! #5415 (the voice half of #5327, BB-12 of #5215): under the Everon 1989 header (the pack leg of `tools\cli test`)
//! the prison break's cast speaks. The pack's break overlay names the three dialogues and the dialogue index
//! registers them; Old Pascal says the recorded line for each answer the contact gives; the getaway driver says
//! "Get in." when an escapee gets away and "Not you." to anyone else, and nothing for a refusal that is only a
//! toast; the police radio calls the breakout when the escape begins and the break over when it ends, to every
//! on-duty officer and the break's crew and to nobody else. With no dialogue named (the core) all of it is silent.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronBreakSpeech : LF_Test
{
	static const ResourceName PASCAL_PREFAB = "{5327D0A1C4E7B2A1}Prefabs/Characters/Break/LF_Npc_OldPascal.et";
	protected static const int T0 = 1800000000;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/break-speech";
	}

	//------------------------------------------------------------------------------------------------
	protected void MakeAccount(string uid, string first, string last, bool police, bool onDuty)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		account.AddCharacter(LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", first, last, 30), true);
		if (police)
			account.SetFaction(LF_Faction.POLICE);

		account.SetOnDuty(onDuty);
	}

	//------------------------------------------------------------------------------------------------
	//! The pack's dialogue `id` resolves through the index and has a line voiced for each of `keys`.
	protected void CheckVoiced(LF_TestContext ctx, string id, array<string> keys)
	{
		LF_DialogueConfig dialogue;
		if (!RedProof())
			dialogue = LF_Dialogue.ConfigById(id);

		ctx.NotNull(dialogue, "the dialogue index registers '" + id + "'");
		if (!dialogue)
			return;

		foreach (string key : keys)
		{
			ctx.True(LF_DialogueFlow.SpokenFor(dialogue, key) != key, id + ": a line is voiced for " + key);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Old Pascal says the voiced line for each answer; the real "ask about the cell" answer is spoken too.
	protected void CheckContact(LF_TestContext ctx, LF_PrisonBreakConfig config)
	{
		IEntity pascal = LF_Utils.SpawnEntityPrefab(PASCAL_PREFAB, "12 0 12");
		ctx.NotNull(pascal, "the Old Pascal prefab spawns");
		if (!pascal)
			return;

		array<string> keys = {
			LF_PrisonBreakContact.LINE_NONE_INSIDE, LF_PrisonBreakContact.LINE_SENTENCE_SHORT, LF_PrisonBreakContact.LINE_OFFICERS,
			LF_PrisonBreakContact.LINE_COOLDOWN, LF_PrisonBreakContact.LINE_BIG_JOB, LF_PrisonBreakContact.LINE_NOT_MEMBER,
			LF_PrisonBreakContact.LINE_NOT_FREE, LF_PrisonBreakContact.LINE_OFF, LF_PrisonBreakContact.LINE_RUNNING,
			LF_PrisonBreakContact.LINE_UNAVAILABLE, LF_PrisonBreakContact.LINE_PLAN, LF_PrisonBreakContact.LINE_READY
		};
		CheckVoiced(ctx, config.m_sContactDialogue, keys);
		foreach (string key : keys)
		{
			bool said;
			if (!RedProof())
				said = LF_PrisonBreakContact.Say(pascal, key);

			ctx.True(said, "Old Pascal says the line for " + key);
		}

		// The real answer to a stranger asking: a line he voices.
		string arg;
		string line = LF_PrisonBreakContact.Ask("everon-speech-stranger", arg);
		bool asked;
		if (!RedProof())
			asked = LF_PrisonBreakContact.Say(pascal, line);

		ctx.True(asked, "the answer to a stranger (" + line + ") is spoken");

		// The core names no dialogue: he stays silent.
		string named = config.m_sContactDialogue;
		config.m_sContactDialogue = "";
		ctx.False(LF_PrisonBreakContact.Say(pascal, LF_PrisonBreakContact.LINE_PLAN), "with no contact dialogue named Old Pascal is silent");
		config.m_sContactDialogue = named;
		SCR_EntityHelper.DeleteEntityAndChildren(pascal);
	}

	//------------------------------------------------------------------------------------------------
	//! The driver answers a finished hold: "Get in." for an escape, "Not you." for a stranger, nothing for a toast refusal.
	protected void CheckDriver(LF_TestContext ctx, LF_PrisonBreakConfig config)
	{
		CheckVoiced(ctx, config.m_sDriverDialogue, {"#LF-PrisonBreakExtract_Done", "#LF-PrisonBreakExtract_NotEscapee"});
		IEntity point = LF_TestPrisonBreakFixture.Point(ctx);
		if (!point)
			return;

		LF_PrisonBreakExtract.ResetStatics();
		bool escaped;
		if (!RedProof())
			escaped = LF_PrisonBreakExtract.DriverAnswers(point, "");

		ctx.True(escaped, "an escape is answered");
		ctx.EqualStr("#LF-PrisonBreakExtract_Done", LF_PrisonBreakExtract.DriverSaid(), "the driver says 'Get in.' when they get away");

		bool refused;
		if (!RedProof())
			refused = LF_PrisonBreakExtract.DriverAnswers(point, LF_PrisonBreakExtract.REFUSE_NOT_ESCAPEE);

		ctx.True(refused, "a stranger is answered");
		ctx.EqualStr("#LF-PrisonBreakExtract_NotEscapee", LF_PrisonBreakExtract.DriverSaid(), "the driver says 'Not you.' to a stranger");

		ctx.False(LF_PrisonBreakExtract.DriverAnswers(point, LF_PrisonBreakExtract.REFUSE_TOO_FAR), "standing too far gets a toast, not a line");
		ctx.False(LF_PrisonBreakExtract.DriverAnswers(point, LF_PrisonBreakExtract.REFUSE_NO_CAR), "no car yet gets a toast, not a line");
		ctx.EqualStr("#LF-PrisonBreakExtract_NotEscapee", LF_PrisonBreakExtract.DriverSaid(), "a toast refusal changes nothing said");

		string named = config.m_sDriverDialogue;
		config.m_sDriverDialogue = "";
		ctx.False(LF_PrisonBreakExtract.DriverAnswers(point, ""), "with no driver dialogue named the point is silent");
		config.m_sDriverDialogue = named;
		LF_TestPrisonBreakFixture.Release(point);
	}

	//------------------------------------------------------------------------------------------------
	//! The radio: the escape and the end of a break, to the officers on duty and the crew only.
	protected void CheckRadio(LF_TestContext ctx, LF_PrisonBreakConfig config)
	{
		CheckVoiced(ctx, config.m_sRadioDialogue, {LF_PrisonBreakNotice.RADIO_START_KEY, LF_PrisonBreakNotice.RADIO_OVER_KEY});

		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakNotice.ResetStatics();
		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();
		string starterUid = "bs-starter";
		string prisonerA = "bs-marc";
		string prisonerB = "bs-luc";
		string officerOne = "bs-officer-1";
		string officerTwo = "bs-officer-2";
		string offDuty = "bs-off-duty";
		string civilian = "bs-civilian";
		MakeAccount(starterUid, "Sam", "Starter", false, false);
		MakeAccount(prisonerA, "Marc", "Duval", false, false);
		MakeAccount(prisonerB, "Luc", "Bernard", false, false);
		MakeAccount(officerOne, "Olive", "One", true, true);
		MakeAccount(officerTwo, "Otto", "Two", true, true);
		MakeAccount(offDuty, "Dora", "Off", true, false);
		MakeAccount(civilian, "Cal", "Civilian", false, false);

		LF_Organization org = LF_OrganizationManager.Create(starterUid, "Break Speech Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		LF_OrganizationManager.JoinDirect(org.GetId(), prisonerA, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), prisonerB, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(prisonerA, 3600, 1, null), "Marc serves an hour");
		ctx.True(LF_Jail.Imprison(prisonerB, 3600, 1, null), "Luc serves an hour");

		array<string> connected = {starterUid, prisonerA, prisonerB, officerOne, officerTwo, offDuty, civilian};
		LF_PrisonBreakNotice.SetConnectedForTests(connected);
		LF_PrisonBreakNotice.SetQuiet(true);
		LF_PrisonBreakEvent.SetClockForTests(T0);
		array<int> twoConstables = {LF_PoliceRanks.PATROL, LF_PoliceRanks.PATROL};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);
		if (!RedProof())
			LF_PrisonBreakNotice.EnsureSubscribed();

		string start = LF_PrisonBreakNotice.RADIO_START_KEY;
		string over = LF_PrisonBreakNotice.RADIO_OVER_KEY;
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(starterUid), "the break starts");
		ctx.Equal(0, LF_PrisonBreakNotice.RadioCount(), "prep says nothing on the radio");

		int prepEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(prepEnds);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Tick(prepEnds), "prep -> escape");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(officerOne, start), "officer one hears the breakout call");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(officerTwo, start), "officer two hears the breakout call");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(prisonerA, start), "Marc hears the breakout call");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(prisonerB, start), "Luc hears the breakout call");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(starterUid, start), "the starter hears the breakout call");
		ctx.Equal(0, LF_PrisonBreakNotice.RadioTo(offDuty, start), "an off-duty officer hears nothing");
		ctx.Equal(0, LF_PrisonBreakNotice.RadioTo(civilian, start), "a civilian hears nothing");
		ctx.Equal(5, LF_PrisonBreakNotice.RadioCount(), "the breakout call went to five listeners");

		// The same escape event again is not said twice.
		LF_EventBus.Publish(LF_OnPrisonBreakPhase.Create(LF_EPrisonBreakPhase.PREP, LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.PhaseEndsAt(), starterUid, ""));
		ctx.Equal(5, LF_PrisonBreakNotice.RadioCount(), "a repeated escape event is not said twice");

		LF_PrisonBreakEvent.Finish("test");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(officerOne, over), "officer one hears the break is over");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(officerTwo, over), "officer two hears the break is over");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(prisonerA, over), "Marc hears the break is over");
		ctx.Equal(1, LF_PrisonBreakNotice.RadioTo(starterUid, over), "the starter hears the break is over");
		ctx.Equal(0, LF_PrisonBreakNotice.RadioTo(civilian, over), "a civilian never hears it");
		ctx.Equal(10, LF_PrisonBreakNotice.RadioCount(), "the end went to the same five listeners");

		// The core names no radio dialogue: a break is silent on the radio.
		// (LF_PrisonBreakRules.ResetStatics reloads the config: edit the live one.)
		LF_PrisonBreakConfig live = LF_PrisonBreakConfig.Get();
		live.m_sRadioDialogue = "";
		LF_PrisonBreakNotice.ResetStatics();
		LF_PrisonBreakNotice.SetConnectedForTests(connected);
		LF_PrisonBreakNotice.SetQuiet(true);
		LF_PrisonBreakNotice.EnsureSubscribed();
		LF_PrisonBreakEvent.SetClockForTests(T0 + 100000);
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);
		LF_PrisonBreakEvent.BeginPrep(starterUid);
		int quietEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(quietEnds);
		LF_PrisonBreakEvent.Tick(quietEnds);
		ctx.Equal(0, LF_PrisonBreakNotice.RadioCount(), "with no radio dialogue named the escape is silent on the radio");

		LF_PrisonBreakEvent.Finish("test");
		LF_Dispatch.StopAllAlarms();
		LF_Jail.Advance(prisonerA, 100000);
		LF_Jail.Advance(prisonerB, 100000);
		LF_OrganizationManager.LeaveDirect(prisonerA);
		LF_OrganizationManager.LeaveDirect(prisonerB);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_PrisonBreakNotice.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_TestPrisonBreakFixture.Release(extractPoint);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreakConfig.Reload();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		ctx.NotNull(config, "the prison break config loads");
		if (!config)
			return;

		ctx.EqualStr("old_pascal", config.m_sContactDialogue, "the pack's break overlay names Old Pascal's dialogue");
		ctx.EqualStr("break_driver", config.m_sDriverDialogue, "the pack's break overlay names the driver's dialogue");
		ctx.EqualStr("break_radio", config.m_sRadioDialogue, "the pack's break overlay names the radio's dialogue");

		CheckContact(ctx, config);
		CheckDriver(ctx, config);
		CheckRadio(ctx, config);
		LF_PrisonBreakConfig.Reload();
	}
}
