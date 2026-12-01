//------------------------------------------------------------------------------------------------
//! Commissary rates (#5664). The core ships the defaults below; a pack overlay of this class, listed
//! in the mission header's m_aLF_ConfigOverlays, sets its server's rates.
[BaseContainerProps(configRoot: true)]
class LF_CommissaryConfig
{
	[Attribute("1", UIWidgets.EditBox, "Tokens one finished prison work shift pays")]
	int m_iTokensPerShift;

	[Attribute("1", UIWidgets.EditBox, "Tokens a coffee costs at the hatch")]
	int m_iCoffeePrice;

	[Attribute("2", UIWidgets.EditBox, "Tokens cigarettes cost at the hatch")]
	int m_iCigarettesPrice;
}

//------------------------------------------------------------------------------------------------
enum LF_ECommissaryBuy
{
	OK,
	NOT_PRISONER,
	BAD_OFFER,
	NO_TOKENS
}

//------------------------------------------------------------------------------------------------
//! Pure rules, for LOGIC use.
class LF_CommissaryRules
{
	static const string OFFER_COFFEE = "coffee";
	static const string OFFER_CIGARETTES = "cigarettes";

	//------------------------------------------------------------------------------------------------
	static LF_ECommissaryBuy Check(bool atPrison, bool knownOffer, int price, int tokens)
	{
		if (!knownOffer)
			return LF_ECommissaryBuy.BAD_OFFER;

		if (!atPrison)
			return LF_ECommissaryBuy.NOT_PRISONER;

		if (price < 0 || tokens < price)
			return LF_ECommissaryBuy.NO_TOKENS;

		return LF_ECommissaryBuy.OK;
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_ECommissaryBuy check)
	{
		if (check == LF_ECommissaryBuy.NOT_PRISONER)
			return "#LF-Commissary_NotPrisoner";

		if (check == LF_ECommissaryBuy.NO_TOKENS)
			return "#LF-Commissary_NoTokens";

		return "#LF-Commissary_BadOffer";
	}

	//------------------------------------------------------------------------------------------------
	static string OfferKey(string offer)
	{
		if (offer == OFFER_CIGARETTES)
			return "#LF-Commissary_Cigarettes";

		return "#LF-Commissary_Coffee";
	}
}

//------------------------------------------------------------------------------------------------
//! One prisoner's token balance. Plain values, keyed by the character record key the jail uses.
class LF_CommissaryRow
{
	string m_sPlayerUid;
	int m_iTokens;

	//------------------------------------------------------------------------------------------------
	static LF_CommissaryRow Create(string playerUid, int tokens)
	{
		LF_CommissaryRow row = new LF_CommissaryRow();
		row.m_sPlayerUid = playerUid;
		row.m_iTokens = tokens;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Commissary tokens (#5664, DT-11 of docs/roadmap/next-release-0.5.0.md, P5). A finished prison work
//! shift (LF_PrisonWork) pays tokens, never money. The hatch at the Correctional Center sells a coffee
//! or cigarettes for tokens, served and taken at the hatch. Tokens are only good inside: the sentence's
//! end (LF_Jail.Complete) clears them, and a player who is not a prisoner at the Correctional Center
//! earns and spends none. Server only, never replicated. Saved as the "commissary" section
//! (LF_CommissarySavePayload), so a restart keeps them mid-term.
class LF_Commissary
{
	static const string FEATURE = "Commissary";
	static const string OVERLAY_NAME = "commissary";

	protected static ref map<string, int> s_mTokens;
	protected static ref LF_CommissaryConfig s_Config;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mTokens = null;
		s_Config = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> Tokens()
	{
		if (!s_mTokens)
			s_mTokens = new map<string, int>();

		return s_mTokens;
	}

	//------------------------------------------------------------------------------------------------
	//! The rates: the last pack overlay that sets a value wins, the core defaults otherwise.
	static LF_CommissaryConfig GetConfig()
	{
		if (s_Config)
			return s_Config;

		s_Config = new LF_CommissaryConfig();
		s_Config.m_iTokensPerShift = 1;
		s_Config.m_iCoffeePrice = 1;
		s_Config.m_iCigarettesPrice = 2;

		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_CommissaryConfig, OVERLAY_NAME, resources, names);
		foreach (int i, Resource resource : resources)
		{
			BaseContainer root = resource.GetResource().ToBaseContainer();
			if (!root)
				continue;

			ReadInt(root, "m_iTokensPerShift", s_Config.m_iTokensPerShift);
			ReadInt(root, "m_iCoffeePrice", s_Config.m_iCoffeePrice);
			ReadInt(root, "m_iCigarettesPrice", s_Config.m_iCigarettesPrice);
			LF_Debug.Info(FEATURE, string.Format("pack overlay %1: %2 token(s) a shift, coffee %3, cigarettes %4", names[i], s_Config.m_iTokensPerShift, s_Config.m_iCoffeePrice, s_Config.m_iCigarettesPrice));
		}

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadInt(notnull BaseContainer root, string name, inout int value)
	{
		int read;
		if (root.IsVariableSetDirectly(name) && root.Get(name, read) && read >= 0)
			value = read;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests set the rates without the pack; ResetStatics goes back to the pack.
	static void SetRulesForTests(int tokensPerShift, int coffeePrice, int cigarettesPrice)
	{
		s_Config = new LF_CommissaryConfig();
		s_Config.m_iTokensPerShift = tokensPerShift;
		s_Config.m_iCoffeePrice = coffeePrice;
		s_Config.m_iCigarettesPrice = cigarettesPrice;
	}

	//------------------------------------------------------------------------------------------------
	//! The price of an offer, or -1 when the hatch does not sell it.
	static int PriceOf(string offer)
	{
		if (offer == LF_CommissaryRules.OFFER_COFFEE)
			return GetConfig().m_iCoffeePrice;

		if (offer == LF_CommissaryRules.OFFER_CIGARETTES)
			return GetConfig().m_iCigarettesPrice;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AtPrison(string playerUid)
	{
		return LF_Jail.IsServing(playerUid) && LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON;
	}

	//------------------------------------------------------------------------------------------------
	static int GetTokens(string playerUid)
	{
		int tokens;
		if (Tokens().Find(playerUid, tokens))
			return tokens;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds tokens to a prisoner at the Correctional Center (anyone else earns none).
	//! \return Tokens added.
	static int Earn(string playerUid, int tokens)
	{
		if (playerUid.IsEmpty() || tokens <= 0)
			return 0;

		if (!AtPrison(playerUid))
		{
			LF_Debug.Info(FEATURE, string.Format("%1 earns no tokens: not a prisoner at the Correctional Center", playerUid));
			return 0;
		}

		int balance = GetTokens(playerUid) + tokens;
		Tokens().Set(playerUid, balance);
		LF_Debug.Info(FEATURE, string.Format("%1 earned %2 token(s), %3 now", playerUid, tokens, balance));
		return tokens;
	}

	//------------------------------------------------------------------------------------------------
	//! A finished prison shift's pay.
	static int PayShift(string playerUid)
	{
		return Earn(playerUid, GetConfig().m_iTokensPerShift);
	}

	//------------------------------------------------------------------------------------------------
	//! Logic core of the hatch: checks and takes the offer's price.
	static LF_ECommissaryBuy Buy(string playerUid, string offer)
	{
		int price = PriceOf(offer);
		LF_ECommissaryBuy check = LF_CommissaryRules.Check(AtPrison(playerUid), price >= 0, price, GetTokens(playerUid));
		if (check != LF_ECommissaryBuy.OK)
		{
			LF_Debug.Info(FEATURE, string.Format("hatch refused %1 to %2: %3", offer, playerUid, typename.EnumToString(LF_ECommissaryBuy, check)));
			return check;
		}

		int left = GetTokens(playerUid) - price;
		if (left > 0)
			Tokens().Set(playerUid, left);
		else
			Tokens().Remove(playerUid);

		LF_Debug.Info(FEATURE, string.Format("hatch sold %1 to %2 for %3 token(s), %4 left", offer, playerUid, price, left));
		return LF_ECommissaryBuy.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! The sentence is over: tokens are only good inside.
	static void OnReleased(string playerUid)
	{
		int tokens = GetTokens(playerUid);
		if (tokens <= 0)
			return;

		Tokens().Remove(playerUid);
		LF_Debug.Info(FEATURE, string.Format("%1 released: %2 token(s) expire", playerUid, tokens));
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_CommissaryRow> ExportAll()
	{
		array<ref LF_CommissaryRow> rows = new array<ref LF_CommissaryRow>();
		foreach (string uid, int tokens : Tokens())
		{
			if (tokens > 0)
				rows.Insert(LF_CommissaryRow.Create(uid, tokens));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the store (idempotent). Rows with no account or no tokens are skipped; a duplicate
	//! account keeps the later row.
	//! \return Rows applied.
	static int ApplyAll(array<ref LF_CommissaryRow> rows)
	{
		s_mTokens = new map<string, int>();
		if (!rows)
			return 0;

		int applied = 0;
		foreach (LF_CommissaryRow row : rows)
		{
			if (!row || row.m_sPlayerUid.IsEmpty() || row.m_iTokens <= 0)
			{
				LF_Debug.Warn(FEATURE, "load skipped a commissary row with no account or no tokens");
				continue;
			}

			s_mTokens.Set(row.m_sPlayerUid, row.m_iTokens);
			applied++;
		}

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the hatch serves `offer` to `buyer` and tells them how it went.
	static bool Serve(IEntity buyer, string offer)
	{
		if (!Replication.IsServer() || !buyer)
			return false;

		string uid = LF_Utils.GetPlayerUid(buyer);
		if (uid.IsEmpty())
			return false;

		LF_ECommissaryBuy check = Buy(uid, offer);
		if (check != LF_ECommissaryBuy.OK)
		{
			Toast(buyer, LF_CommissaryRules.RefusalKey(check), LF_ENotificationType.WARNING, GetTokens(uid).ToString());
			return false;
		}

		Toast(buyer, "#LF-Commissary_Served", LF_ENotificationType.SUCCESS, GetTokens(uid).ToString());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Toast(IEntity buyer, string message, LF_ENotificationType type, string arg)
	{
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(buyer);
		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", message, 4.0, type, arg);
	}
}

//------------------------------------------------------------------------------------------------
//! One row at the commissary hatch: a coffee or cigarettes for tokens. The offer id is config on the
//! placed action; the price is the server's, never sent by the client.
class LF_CommissaryHatchAction : ScriptedUserAction
{
	[Attribute("coffee", UIWidgets.ComboBox, desc: "What this row of the hatch sells.", enums: { ParamEnum("Coffee", "coffee"), ParamEnum("Cigarettes", "cigarettes") })]
	protected string m_sOffer;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Police");
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = WidgetManager.Translate("#LF-Commissary_Buy", WidgetManager.Translate(LF_CommissaryRules.OfferKey(m_sOffer)), LF_Commissary.PriceOf(m_sOffer).ToString());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_CommissaryHatchAction"))
			return;

		if (!Replication.IsServer())
			return;

		LF_Commissary.Serve(pUserEntity, m_sOffer);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Commissary's statics (LF_StaticReset finds it by reflection).
class LF_Commissary_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Commissary";
	}

	override void Apply()
	{
		LF_Commissary.ResetStatics();
	}
}
