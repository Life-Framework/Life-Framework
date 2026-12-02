//------------------------------------------------------------------------------------------------
//! Where a prisoner serves (#5656, D10 of docs/roadmap/next-release-0.5.0.md). Saved as an int.
enum LF_ECustodyTier
{
	//! The station cell: a sentence of 10 minutes or less, or the fallback when no officer came.
	CELL,
	//! More than 10 minutes left: waiting in the cell for an officer to start the transfer.
	TRANSFER_PENDING,
	//! Moved to the Correctional Center: capped at 30 online minutes, up to 40% worked off.
	PRISON
}

//------------------------------------------------------------------------------------------------
//! The custody tier's pure rules (D10). No world, no state: LF_Custody applies them.
//! - A sentence of CELL_MAX_SECONDS or less is served in the station cell.
//! - Above that the prisoner waits for a transfer while more than CELL_MAX_SECONDS remain.
//! - No officer starts the transfer within TRANSFER_WAIT_SECONDS: the cell takes them, capped at
//!   CELL_FALLBACK_CAP_SECONDS (the 0.4.0 cap).
//! - The Correctional Center term is capped at PRISON_CAP_SECONDS online, and at most
//!   WORK_OFF_MAX_PERCENT of it is worked off.
class LF_CustodyRules
{
	static const int CELL_MAX_SECONDS = 600; // lf-fixed: D10 decided rule, pinned by LF_Test_CustodyTier
	static const int TRANSFER_WAIT_SECONDS = 300; // lf-fixed: D10 decided rule, pinned by LF_Test_CustodyTier
	static const int CELL_FALLBACK_CAP_SECONDS = 900; // lf-fixed: D10 decided rule, pinned by LF_Test_CustodyTier
	static const int PRISON_CAP_SECONDS = 1800; // lf-fixed: D10 decided rule, pinned by LF_Test_CustodyTier
	static const int WORK_OFF_MAX_PERCENT = 40; // lf-fixed: D10 decided rule, pinned by LF_Test_CustodyTier

	//------------------------------------------------------------------------------------------------
	//! \return The tier a fresh sentence of `remainingSeconds` starts in.
	static LF_ECustodyTier TierFor(int remainingSeconds)
	{
		if (remainingSeconds > CELL_MAX_SECONDS)
			return LF_ECustodyTier.TRANSFER_PENDING;

		return LF_ECustodyTier.CELL;
	}

	//------------------------------------------------------------------------------------------------
	//! The next tier for a prisoner who has `remainingSeconds` left and has waited `waitedSeconds`
	//! for a transfer. Only TRANSFER_PENDING moves on its own: to CELL once 10 minutes or less remain
	//! (the transfer is no longer worth the drive), or once the wait runs out.
	static LF_ECustodyTier Next(LF_ECustodyTier tier, int remainingSeconds, float waitedSeconds)
	{
		if (tier != LF_ECustodyTier.TRANSFER_PENDING)
			return tier;

		if (remainingSeconds <= CELL_MAX_SECONDS)
			return LF_ECustodyTier.CELL;

		if (waitedSeconds >= TRANSFER_WAIT_SECONDS)
			return LF_ECustodyTier.CELL;

		return tier;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when a pending transfer has waited out its window with time still above the cell.
	static bool WaitRanOut(int remainingSeconds, float waitedSeconds)
	{
		return remainingSeconds > CELL_MAX_SECONDS && waitedSeconds >= TRANSFER_WAIT_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The time left when the cell takes a prisoner nobody transferred: the 0.4.0 cap.
	static int CellFallbackSeconds(int remainingSeconds)
	{
		if (remainingSeconds < 0)
			return 0;

		return LF_Utils.MinInt(remainingSeconds, CELL_FALLBACK_CAP_SECONDS);
	}

	//------------------------------------------------------------------------------------------------
	//! \return True while an officer may start the transfer: pending and more than 10 minutes left.
	static bool CanTransfer(LF_ECustodyTier tier, int remainingSeconds)
	{
		return tier == LF_ECustodyTier.TRANSFER_PENDING && remainingSeconds > CELL_MAX_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when a signed van run may end at the gate: still pending, time left. The log was
	//! signed while CanTransfer held; the drive (about 6.5 minutes on Everon) may take the clock under
	//! CELL_MAX_SECONDS and must not throw the run away at the gate (#5676).
	static bool CanCompleteRun(LF_ECustodyTier tier, int remainingSeconds)
	{
		return tier == LF_ECustodyTier.TRANSFER_PENDING && remainingSeconds > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The Correctional Center term for `remainingSeconds` left at the transfer.
	static int PrisonSeconds(int remainingSeconds)
	{
		if (remainingSeconds < 0)
			return 0;

		return LF_Utils.MinInt(remainingSeconds, PRISON_CAP_SECONDS);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The most a prison term of `prisonSeconds` may be worked off.
	static int WorkOffLimit(int prisonSeconds)
	{
		if (prisonSeconds <= 0)
			return 0;

		return prisonSeconds * WORK_OFF_MAX_PERCENT / 100;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Seconds of `askedSeconds` work credit that may still come off, given `workedSeconds`
	//! already credited on a prison term of `prisonSeconds`.
	static int WorkOffAllowed(int prisonSeconds, int workedSeconds, int askedSeconds)
	{
		if (askedSeconds <= 0)
			return 0;

		int left = WorkOffLimit(prisonSeconds) - workedSeconds;
		if (left <= 0)
			return 0;

		return LF_Utils.MinInt(askedSeconds, left);
	}
}
