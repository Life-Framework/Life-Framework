//------------------------------------------------------------------------------------------------
//! The transport bonus (#5659, DT-7 of #5644). The officer who signed the transfer log and drove the
//! prisoner to the compound gate earns the PRISON_TRANSFER duty bonus ($25) once per completed run.
//! It is an ordinary duty bonus (LF_DutyBonus): only an officer on duty earns it, it counts against the
//! rank's hourly cap with every other police bonus, and it is paid with the shift at clock-out. So an
//! hour of transfers never lifts police past their $350 to $450 rung (plan section 6).
//! Nothing for an abandoned run (LF_PrisonTransfer.Abandon pays nothing), nothing for a run the restart
//! completed (LF_PrisonTransfer.ApplyRestart: the drive never reached the gate), and nothing for an
//! officer who transfers their own other character. Server only.
class LF_PrisonTransferPay
{
	static const string FEATURE = "PrisonTransferPay";

	//------------------------------------------------------------------------------------------------
	//! Server: the run of prisonerUid reached the gate with officerUid driving (LF_PrisonTransfer.Step).
	//! \return The bonus added to the officer's pending pay (0 when refused or capped).
	static int OnComplete(string officerUid, string prisonerUid)
	{
		return PayAt(officerUid, prisonerUid, System.GetUnixTime());
	}

	//------------------------------------------------------------------------------------------------
	//! Awards the transport bonus at unix second `now` (a test gives the clock).
	//! \return The bonus added to the officer's pending pay (0 when refused or capped).
	static int PayAt(string officerUid, string prisonerUid, int now)
	{
		if (officerUid.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("no transport bonus for %1: the run has no officer", prisonerUid));
			return 0;
		}

		if (LF_DutyBonus.SameAccount(officerUid, prisonerUid))
		{
			LF_Debug.Warn(FEATURE, string.Format("no transport bonus: officer %1 transferred their own character %2", officerUid, prisonerUid));
			return 0;
		}

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account;
		if (accounts)
			account = accounts.GetAccount(officerUid);

		if (!account)
		{
			LF_Debug.Warn(FEATURE, string.Format("no transport bonus for %1: no account for officer %2", prisonerUid, officerUid));
			return 0;
		}

		int paid = LF_DutyBonus.AwardAt(account, LF_DutyBonusKind.PRISON_TRANSFER, now);
		LF_Debug.Info(FEATURE, string.Format("transfer of %1 by %2: +$%3 transport bonus, paid at clock-out", prisonerUid, officerUid, paid));
		return paid;
	}
}
