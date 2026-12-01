// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_CustodyTier,LF_Test_CustodySaveSection`: RED PROOF OK (hook skips the booking / the section read). Green with --only.
//! The custody tier's rules (#5656, D10): a sentence of 10 minutes or less is the cell, above that a
//! transfer while more than 10 minutes remain, 5 minutes with no officer means the cell capped at 15
//! minutes, the prison term is capped at 30 minutes and at most 40% of it is worked off. The store
//! books a sentence through LF_OnArrested's handler into the right tier.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_CustodyTier : LF_Test
{
	static const string SHORT_UID = "test-custody-short";
	static const string LONG_UID = "test-custody-long";

	override string GetName()
	{
		return "police/custody-tier";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The cut-off: 10 minutes or less is the cell.
		ctx.Equal(LF_ECustodyTier.CELL, LF_CustodyRules.TierFor(60), "a 1-minute sentence is the cell");
		ctx.Equal(LF_ECustodyTier.CELL, LF_CustodyRules.TierFor(600), "a 10-minute sentence is the cell");
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_CustodyRules.TierFor(601), "a sentence over 10 minutes awaits a transfer");

		// The transfer only while more than 10 minutes remain.
		ctx.True(LF_CustodyRules.CanTransfer(LF_ECustodyTier.TRANSFER_PENDING, 1200), "20 minutes left: the transfer may start");
		ctx.False(LF_CustodyRules.CanTransfer(LF_ECustodyTier.TRANSFER_PENDING, 600), "10 minutes left: no transfer");
		ctx.False(LF_CustodyRules.CanTransfer(LF_ECustodyTier.CELL, 1200), "a cell prisoner is not transferred");
		ctx.False(LF_CustodyRules.CanTransfer(LF_ECustodyTier.PRISON, 1200), "a prisoner already moved is not transferred again");
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_CustodyRules.Next(LF_ECustodyTier.TRANSFER_PENDING, 1200, 299), "still waiting before 5 minutes");
		ctx.Equal(LF_ECustodyTier.CELL, LF_CustodyRules.Next(LF_ECustodyTier.TRANSFER_PENDING, 600, 10), "served down to 10 minutes: the cell keeps them");
		ctx.False(LF_CustodyRules.WaitRanOut(600, 10), "served down is not a wait run out");

		// 5 minutes with no officer: the cell, with the 0.4.0 cap of 15 minutes.
		ctx.Equal(LF_ECustodyTier.CELL, LF_CustodyRules.Next(LF_ECustodyTier.TRANSFER_PENDING, 1500, 300), "5 minutes with no officer: the cell");
		ctx.True(LF_CustodyRules.WaitRanOut(1500, 300), "the wait ran out");
		ctx.Equal(900, LF_CustodyRules.CellFallbackSeconds(1500), "the cell caps the rest at 15 minutes");
		ctx.Equal(700, LF_CustodyRules.CellFallbackSeconds(700), "a rest under the cap is kept");
		ctx.Equal(LF_ECustodyTier.CELL, LF_CustodyRules.Next(LF_ECustodyTier.CELL, 1500, 900), "the cell never moves on its own");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_CustodyRules.Next(LF_ECustodyTier.PRISON, 1500, 900), "the prison never moves on its own");

		// The prison cap and the work-off.
		ctx.Equal(1800, LF_CustodyRules.PrisonSeconds(3600), "the prison term is capped at 30 minutes");
		ctx.Equal(1200, LF_CustodyRules.PrisonSeconds(1200), "a term under the cap is kept");
		ctx.Equal(720, LF_CustodyRules.WorkOffLimit(1800), "40% of 30 minutes may be worked off");
		ctx.Equal(100, LF_CustodyRules.WorkOffAllowed(1800, 0, 100), "work under the cap comes off whole");
		ctx.Equal(20, LF_CustodyRules.WorkOffAllowed(1800, 700, 100), "work past the cap is cut at the cap");
		ctx.Equal(0, LF_CustodyRules.WorkOffAllowed(1800, 720, 100), "nothing comes off past the cap");
		ctx.Equal(0, LF_CustodyRules.WorkOffAllowed(1800, 0, -5), "negative work is nothing");

		// The store books through the arrest event's handler.
		LF_Custody.ResetStatics();
		LF_CustodySubscriber subscriber = new LF_CustodySubscriber();
		// RedProof(): the bookings are skipped, so the long sentence reads as the cell (`--red`).
		if (!RedProof())
		{
			subscriber.Handle(LF_OnArrested.Create(SHORT_UID, 300, 1));
			subscriber.Handle(LF_OnArrested.Create(LONG_UID, 1500, 3));
		}

		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(SHORT_UID), "a 5-minute booking is the cell");
		ctx.Equal(LF_ECustodyTier.TRANSFER_PENDING, LF_Custody.GetTier(LONG_UID), "a 25-minute booking awaits a transfer");
		ctx.Equal(2, LF_Custody.ExportAll().Count(), "both bookings are rows");
		subscriber.Handle(LF_OnArrested.Create(LONG_UID, 0, 0));
		ctx.Equal(LF_ECustodyTier.CELL, LF_Custody.GetTier(LONG_UID), "a zero booking drops the old row");
		ctx.False(subscriber.Handle(LF_OnArrested.Create("", 1500, 3)), "a booking with no account is refused");
		LF_Custody.ResetStatics();
	}
}
