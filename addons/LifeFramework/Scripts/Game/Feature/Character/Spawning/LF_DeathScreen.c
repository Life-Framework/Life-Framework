//------------------------------------------------------------------------------------------------
//! Client-side death screen. Shown when the server tells the local player they are ready to
//! respawn (SCR_RespawnComponent.GetOnRespawnReadyInvoker_O, which LF_SpawnLogic triggers on
//! death). A single Respawn button re-runs the account-aware spawn path; the body stays where
//! it fell with everything it carried.
//!
//! A UI kit sheet (LF_UIScreen, the same centred paper card as the registration form): the kit
//! draws the cursor, the focus and the pad's select press. The choice is mandatory, so MenuBack
//! closes the sheet and it opens again on the next tick until Respawn is pressed.
class LF_DeathScreen
{
	static const string PART_TITLE = "DeathTitle";
	static const string PART_COST = "DeathCost";
	static const string PART_RESPAWN = "RespawnButton";
	static const float DEATH_HEIGHT = 330;	// lf-fixed: resting card height; it grows to fit its lines

	protected static ref LF_DeathScreen s_Instance;

	protected ref LF_UIScreen m_Screen;
	protected PlayerController m_PlayerController;
	protected bool m_bDone;

	//------------------------------------------------------------------------------------------------
	static LF_DeathScreen GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! The sheet's parts: the title, the price before the press, the Respawn button.
	static array<ref LF_UIPart> BuildParts(string cost)
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#EL-Death_Title"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_COST, cost));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_RESPAWN, "#EL-Death_Respawn"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the death screen on the workspace and wires the respawn button.
	//! \return The controller, or null when the sheet failed to open.
	static LF_DeathScreen Open(PlayerController playerController)
	{
		if (s_Instance)
			return s_Instance;

		LF_DeathScreen screen = new LF_DeathScreen();
		if (!screen.OpenInternal(playerController))
			return null;

		s_Instance = screen;
		return screen;
	}

	//------------------------------------------------------------------------------------------------
	//! What respawning costs, from the respawn config the client already has (the pack's bill when it
	//! sets one). No config: no bill sentence, the other lines stay.
	static string CostText()
	{
		int bill = 0;
		LF_RespawnConfig config = LF_RespawnConfig.Get();
		if (config)
			bill = config.m_iBillAmount;

		return BuildCostText(bill);
	}

	//------------------------------------------------------------------------------------------------
	//! "You wake at the hospital. The bill is $150. What you carried stays with your body. You wake with a fresh starter kit." A bill
	//! of 0 or less drops the bill sentence.
	static string BuildCostText(int bill)
	{
		string text = WidgetManager.Translate("#LF-Death_CostWake");
		if (bill > 0)
			text = text + " " + LF_Terms.Text("#LF-Death_CostBill", bill.ToString());

		// The currency symbol is a term ({currency:sym}) a pack can rename.
		return LF_Terms.Expand(text + " " + WidgetManager.Translate("#LF-Death_CostKeeps"));
	}

	//------------------------------------------------------------------------------------------------
	protected bool OpenInternal(PlayerController playerController)
	{
		m_PlayerController = playerController;

		m_Screen = LF_UIScreen.Open(BuildParts(CostText()), LF_UISkin.Arrival(DEATH_HEIGHT));
		if (!m_Screen)
		{
			LF_Debug.Error("Death", "failed to open the death screen sheet");
			return false;
		}

		m_Screen.GetOnButton().Insert(OnButton);
		m_Screen.GetOnClosed().Insert(OnClosed);

		LF_Debug.Info("Death", "death screen open");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnButton(string name)
	{
		if (name == PART_RESPAWN)
			OnRespawnClicked();
	}

	//------------------------------------------------------------------------------------------------
	//! MenuBack put the sheet away: the choice is mandatory, so it comes back on the next tick (not
	//! inside the close).
	protected void OnClosed()
	{
		if (m_bDone || s_Instance != this)
			return;

		LF_Debug.Info("Death", "death screen put away, opening it again");
		s_Instance = null;
		m_Screen = null;
		GetGame().GetCallqueue().CallLater(Reopen, 0, false, m_PlayerController);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Reopen(PlayerController playerController)
	{
		Open(playerController);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnRespawnClicked()
	{
		if (m_bDone)
			return;

		LF_Debug.Info("Death", "respawn requested from the death screen");
		Close();

		SCR_RespawnComponent respawn = SCR_RespawnComponent.SGetLocalRespawnComponent();
		if (respawn)
			respawn.LF_AskRespawn();
		else
			LF_Debug.Error("Death", "no local SCR_RespawnComponent to request a respawn");
	}

	//------------------------------------------------------------------------------------------------
	//! Called by LF_DeathScreen_StaticResetHook when a world ends: takes down a screen nobody answered.
	static void ResetStatics()
	{
		if (s_Instance)
			s_Instance.Close();

		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		m_bDone = true;
		if (s_Instance == this)
			s_Instance = null;

		if (m_Screen)
		{
			LF_UIScreen screen = m_Screen;
			m_Screen = null;
			screen.GetOnButton().Remove(OnButton);
			screen.GetOnClosed().Remove(OnClosed);
			screen.Close();
		}
	}
}
//------------------------------------------------------------------------------------------------
//! World-end reset of LF_DeathScreen's statics (LF_StaticReset finds it by reflection).
//! Only the Respawn button closed the screen, so a death followed by a disconnect or a server
//! restart kept the stale instance: the next death returned it and showed no screen.
class LF_DeathScreen_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_DeathScreen";
	}

	override void Apply()
	{
		LF_DeathScreen.ResetStatics();
	}
}
