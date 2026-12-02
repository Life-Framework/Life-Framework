// red-proof: RED-OK police/jail-call-crew-name (fails with the hook on, 7 assertions), 2026-12-02 `tools\cli test --no-build --red LF_Test_GaragePadOverflow,LF_Test_JailCallCrewName`: the hook hands back the account name, so "the page names the character, not the account (expected Ada Clerk, got xX_AccountName_Xx)" fails; hook off: green.
//! 0.4.0 rounds #5255/#5258: the jail cell phone page names the caller by their in-game (character) name. The body's identity can
//! be empty, and GetPlayerName then falls back to the platform account name, which is what the toast showed.
//! The account's active character is the source; the fallback is only for an account with no character.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_JailCallCrewName : LF_Test
{
	protected static const string UID = "jcc-name-uid";
	protected static const string ACCOUNT_NAME = "xX_AccountName_Xx";

	override string GetName()
	{
		return "police/jail-call-crew-name";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PlayerAccountManager.Reset();
		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();

		// No character yet: the fallback is all there is.
		LF_PlayerAccount bare = LF_PlayerAccount.Create(UID);
		manager.AddToCache(bare);
		ctx.EqualStr(ACCOUNT_NAME, LF_JailCallCrew.CharacterNameOf(UID, ACCOUNT_NAME), "an account with no character keeps the fallback");

		bare.AddCharacter(LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", "Ada", "Clerk", 30), true);
		string expected = bare.GetActiveCharacter().GetFullName();
		ctx.True(!expected.IsEmpty(), "the character has a full name");

		string shown = ACCOUNT_NAME;
		if (!RedProof())
			shown = LF_JailCallCrew.CharacterNameOf(UID, ACCOUNT_NAME);

		ctx.EqualStr(expected, shown, "the page names the character, not the account");
		ctx.True(shown != ACCOUNT_NAME, "the account name is not on the page");
		ctx.EqualStr(ACCOUNT_NAME, LF_JailCallCrew.CharacterNameOf("unknown-uid", ACCOUNT_NAME), "an unknown account keeps the fallback");

		LF_PlayerAccountManager.Reset();
	}
}
