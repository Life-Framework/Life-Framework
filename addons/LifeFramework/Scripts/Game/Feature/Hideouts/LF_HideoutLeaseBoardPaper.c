// LF_HideoutLeaseBoardPaper.c - the lease paper (#5408). "Read the lease" on a hideout lease board opens
// the lease as a paper full screen (paperwork is the one allowed kind of full screen): the place, who
// holds it, the daily rent, how long it is paid for, the rent owed and the terms. The server builds
// the terms (LF_HideoutLeaseBoard.TermsAt) and sends them over the reader's player controller.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
//! What the reader sees. Client only, on LF_UIScreen with the paper skin.
class LF_HideoutLeasePaper
{
	static const float CLOSE_DISTANCE = 4.0;	// lf-fixed: walk this far from the board and the paper closes

	protected static ref LF_UIScreen s_Screen;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Screen = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The paper's parts, top to bottom.
	static array<ref LF_UIPart> BuildParts(notnull LF_HideoutLeaseTerms terms)
	{
		string rent = LF_MoneyFormat.FormatMoney(terms.m_iRentPerDay);
		array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, "LeaseTitle", "#LF-HideoutLease_PaperTitle"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.ROW, "LeasePlace", LF_OrgHeldSites.Label(terms.m_sHideoutId, false)));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RULE, "LeaseRule", ""));
		if (terms.IsHeld())
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseHolder", WidgetManager.Translate("#LF-HideoutLease_PaperHolder", terms.m_sHolderName)));
			// While days are owed the clock only counts to the next charge: nothing is paid for.
			if (terms.m_iOwedDays > 0)
			{
				parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseOwed", WidgetManager.Translate("#LF-HideoutLease_PaperOwed", LF_MoneyFormat.FormatMoney(terms.m_iOwedDays * terms.m_iRentPerDay), terms.m_iOwedDays, terms.m_iOwedLimit)));
				parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeasePaid", WidgetManager.Translate("#LF-HideoutLease_PaperNextCharge", terms.m_iHoursPaid)));
			}
			else
			{
				parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeasePaid", WidgetManager.Translate("#LF-HideoutLease_PaperPaid", terms.m_iHoursPaid)));
				parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseOwed", "#LF-HideoutLease_PaperNothingOwed"));
			}
		}
		else
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseHolder", "#LF-HideoutLease_PaperFree"));
		}

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.HEADING, "LeaseTermsHeading", "#LF-HideoutLease_PaperTerms"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseRent", WidgetManager.Translate("#LF-HideoutLease_PaperRent", rent)));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseDebt", WidgetManager.Translate("#LF-HideoutLease_PaperDebt", terms.m_iOwedLimit)));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "LeaseGiveUp", "#LF-HideoutLease_PaperGiveUp"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.CLOSE, "LeaseClose", "#LF-HideoutLease_PaperClose"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the paper. \param board The board read from; null opens it with no distance close.
	static LF_UIScreen Open(notnull LF_HideoutLeaseTerms terms, IEntity board)
	{
		Hide();
		s_Screen = LF_UIScreen.Open(BuildParts(terms), LF_UISkin.Paper());
		if (!s_Screen)
		{
			LF_Debug.Error(LF_HideoutLeaseBoard.FEATURE, "lease paper failed to open");
			return null;
		}

		s_Screen.CloseOnDeath();
		s_Screen.CloseWhenUncontrolled();
		if (board)
			s_Screen.CloseBeyond(CLOSE_DISTANCE, board.GetID());

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TURN_PAGE);
		return s_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static LF_UIScreen Current()
	{
		return s_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static void Hide()
	{
		if (!s_Screen)
			return;

		s_Screen.Close();
		s_Screen = null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutLeasePaper's statics (LF_StaticReset finds it by reflection).
class LF_HideoutLeasePaper_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutLeasePaper";
	}

	override void Apply()
	{
		LF_HideoutLeasePaper.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Server -> reader: the lease paper rides the player controller the reader owns.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Server: opens the lease paper on this player's machine. On a listen host the Owner Rpc to its own
	//! controller runs at once inside the call (AGENTS.md "RPC direction"), so there is no host branch.
	void LF_SendLeasePaper(RplId board, notnull LF_HideoutLeaseTerms terms)
	{
		if (!Replication.IsServer())
			return;

		Rpc(RpcDo_LF_LeasePaper, board, terms.m_sHideoutId, terms.m_sHolderName, terms.m_iRentPerDay, terms.m_iHoursPaid, terms.m_iOwedDays, terms.m_iOwedLimit);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_LeasePaper(RplId board, string hideoutId, string holderName, int rentPerDay, int hoursPaid, int owedDays, int owedLimit)
	{
		LF_HideoutLeaseTerms terms = new LF_HideoutLeaseTerms();
		terms.m_sHideoutId = hideoutId;
		terms.m_sHolderName = holderName;
		terms.m_iRentPerDay = rentPerDay;
		terms.m_iHoursPaid = hoursPaid;
		terms.m_iOwedDays = owedDays;
		terms.m_iOwedLimit = owedLimit;

		IEntity boardEntity;
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(board));
		if (rpl)
			boardEntity = rpl.GetEntity();

		LF_HideoutLeasePaper.Open(terms, boardEntity);
	}
}
