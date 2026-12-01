// red-proof: #5664. Written before the code: the first run failed to compile (no LF_Commissary). RedProof() skips the section read and the shift credit, so the balance stays empty and the hatch refuses. RED-OK 2026-12-01 `test --no-build --red LF_Test_CommissaryTokens`: RED PROOF OK ("the token is back after the load" expected 1, got 0); green with --only.
//! #5664 (DT-11): a prison shift pays commissary tokens, not money; the hatch sells coffee and cigarettes
//! for tokens; release clears them; the "commissary" save section keeps them mid-term, loads twice to the
//! same state, and a save from before the section holds none. Arrests at the placed cell origin, like
//! jail/prison-work-stations.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_CommissaryTokens : LF_Test
{
	static const string OFFICER_UID = "commissary-officer";
	static const string PRISONER_UID = "commissary-prisoner";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jail/commissary-tokens";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

		ctx.NotNull(LF_SaveSections.Get(LF_CommissarySavePayload.NAME), "commissary is a registered save section");

		LF_Jail.Configure(600, 1800, 1, 5);
		LF_Jail.SetCellOrigin("48 0 64");
		LF_Custody.ResetStatics();
		LF_PrisonWork.ResetStatics();
		LF_Commissary.ResetStatics();
		LF_Commissary.SetRulesForTests(2, 2, 3);
		ctx.True(LF_Custody.EnsureSubscribed(), "the custody store listens for bookings");

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(OFFICER_UID);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(PRISONER_UID);
		prisoner.SetWantedLevel(3);

		ctx.True(LF_Jail.Arrest(OFFICER_UID, PRISONER_UID, null), "the arrest starts a 30 minute sentence");
		ctx.Equal(LF_ECommissaryBuy.NOT_PRISONER, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_COFFEE), "a prisoner still waiting for the van cannot use the hatch");
		ctx.True(LF_Custody.StartTransfer(PRISONER_UID), "the officer starts the transfer");
		ctx.Equal(LF_ECommissaryBuy.NO_TOKENS, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_COFFEE), "a prisoner with no tokens cannot buy");

		// A shift adds tokens, never money.
		if (!RedProof())
			ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(PRISONER_UID, LF_PrisonWorkRules.STATION_LAUNDRY, 30, 100), "a laundry shift is accepted");

		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(PRISONER_UID, LF_PrisonWorkRules.STATION_KITCHEN, 30, 100), "a kitchen shift is accepted");
		ctx.Equal(4, LF_Commissary.GetTokens(PRISONER_UID), "two shifts pay four tokens (tokens, not money)");

		// The hatch spends them.
		ctx.Equal(LF_ECommissaryBuy.OK, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_COFFEE), "coffee for two tokens");
		ctx.Equal(2, LF_Commissary.GetTokens(PRISONER_UID), "two tokens left after the coffee");
		ctx.Equal(LF_ECommissaryBuy.NO_TOKENS, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_CIGARETTES), "cigarettes for three tokens are refused with two");
		ctx.Equal(2, LF_Commissary.GetTokens(PRISONER_UID), "a refused buy takes nothing");
		ctx.Equal(LF_ECommissaryBuy.BAD_OFFER, LF_Commissary.Buy(PRISONER_UID, "whisky"), "an offer the hatch does not sell is refused");
		ctx.Equal(LF_EPrisonWorkCheck.OK, LF_PrisonWork.Complete(PRISONER_UID, LF_PrisonWorkRules.STATION_WORKSHOP, 30, 100), "a workshop shift is accepted");
		ctx.Equal(LF_ECommissaryBuy.OK, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_CIGARETTES), "cigarettes once the balance covers them");
		ctx.Equal(1, LF_Commissary.GetTokens(PRISONER_UID), "one token left mid-term");

		// A restart keeps them mid-term.
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_CommissarySavePayload.NAME), "the save carries the commissary section");
		LF_Commissary.ApplyAll(null);
		ctx.Equal(0, LF_Commissary.GetTokens(PRISONER_UID), "the cleared session holds no tokens");
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		if (!RedProof())
			ReadSection(loadContext, ctx);

		ctx.Equal(1, LF_Commissary.GetTokens(PRISONER_UID), "the token is back after the load");
		JsonLoadContext again = new JsonLoadContext(false);
		again.LoadFromString(saved);
		ReadSection(again, ctx);
		ctx.Equal(1, LF_Commissary.GetTokens(PRISONER_UID), "loading twice keeps one token, not two");
		ctx.Equal(1, LF_Commissary.ExportAll().Count(), "loading twice keeps one row");

		// Bad rows are skipped.
		array<ref LF_CommissaryRow> bad = {};
		bad.Insert(LF_CommissaryRow.Create("", 5));
		bad.Insert(LF_CommissaryRow.Create(PRISONER_UID, -3));
		ctx.Equal(0, LF_Commissary.ApplyAll(bad), "rows with no account or no tokens are skipped");

		// A save from before the section holds no tokens.
		LF_Commissary.Earn(PRISONER_UID, 2);
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_CommissarySavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		ctx.False(oldContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_CommissarySavePayload.NAME), "the older save has no commissary section");
		LF_SaveSections.Get(LF_CommissarySavePayload.NAME).OnAbsent();
		ctx.Equal(0, LF_Commissary.GetTokens(PRISONER_UID), "with no section nobody holds tokens");

		// Release clears them: the sentence runs out with tokens in hand.
		LF_Commissary.Earn(PRISONER_UID, 5);
		ctx.Equal(5, LF_Commissary.GetTokens(PRISONER_UID), "five tokens before release");
		LF_Jail.Advance(PRISONER_UID, LF_Jail.GetRemaining(PRISONER_UID) + 1);
		ctx.False(LF_Jail.IsServing(PRISONER_UID), "the sentence is over");
		ctx.Equal(0, LF_Commissary.GetTokens(PRISONER_UID), "release clears the tokens");
		ctx.Equal(0, LF_Commissary.Earn(PRISONER_UID, 2), "a free player earns no tokens");
		ctx.Equal(LF_ECommissaryBuy.NOT_PRISONER, LF_Commissary.Buy(PRISONER_UID, LF_CommissaryRules.OFFER_COFFEE), "a free player cannot use the hatch");

		LF_Commissary.ResetStatics();
		LF_Custody.ResetStatics();
		LF_PrisonWork.ResetStatics();
		LF_Jail.SyncPlacedCell();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_CommissarySavePayload.NAME);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_CommissarySavePayload.NAME), "the commissary section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the commissary section reads");
		context.EndObject();
	}
}
