// red-proof (#6367 label fit): `--red` reads the old 38-character label and fails "the time-served label fits its card"; the shipped label is 11. Earlier proof: observed 2026-12-01 `tools/cli test --no-build --only LF_Test_PlayerFileTimeServed` on the unfixed tab: compile error (LF_PlayerMenuFileTab.TimeServedSeconds does not exist) -> red; green once the line is built. `--red` hook below drops the seeded bookings so the served total and its line fail.
//! The F2 My file tab's time-served line (#5739): an account with two cell sentences (7 min and 3 min) and one
//! fine paid at the desk shows "10 min" served at the Correctional Center, the paid fine adding nothing; an
//! account with only a paid fine, and one with no booking at all, show "none"; another account's cell time
//! never counts. The test puts back the booking records it replaced.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PlayerFileTimeServed : LF_Test
{
	protected static const string UID = "timeserved-test-uid";
	protected static const string OTHER = "timeserved-test-other";
	protected static const string PAID_ONLY = "timeserved-test-paid";
	protected static const string CLEAN = "timeserved-test-clean";
	protected static const int TODAY = 40000;
	protected static const string CODE = "#LF-Offence_UnpaidFine";
	protected static const int LABEL_MAX_CHARS = 20; // lf-fixed: a text-fit measure of the Bookings card, not a gameplay tunable

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "playermenu/file-time-served";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_BookingRecordRow> kept = LF_BookingRecords.ExportAll();
		LF_BookingRecords.ApplyAll(null);
		LF_ConvictionRecord.SetTodayForTest(TODAY);

		// RedProof(): no booking is on file, so the served total and its line fail (`--red`).
		if (!RedProof())
			Seed();

		CheckServed(ctx);
		CheckNone(ctx);

		LF_ConvictionRecord.SetTodayForTest(-1);
		LF_BookingRecords.ApplyAll(kept);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Seed()
	{
		array<string> codes = {CODE};
		array<string> none = {};
		array<ref LF_BookingRecordRow> rows = {};
		rows.Insert(LF_BookingRecordRow.Create(UID, TODAY - 5, codes, 0, LF_EBookingSettled.TIME_SERVED, 420, none, "Cmdr Vale"));
		rows.Insert(LF_BookingRecordRow.Create(UID, TODAY - 3, codes, 400, LF_EBookingSettled.PAID, 0, none, "Cmdr Vale"));
		rows.Insert(LF_BookingRecordRow.Create(UID, TODAY - 1, codes, 0, LF_EBookingSettled.TIME_SERVED, 180, none, "Cmdr Vale"));
		rows.Insert(LF_BookingRecordRow.Create(OTHER, TODAY - 1, codes, 0, LF_EBookingSettled.TIME_SERVED, 3600, none, "Cmdr Vale"));
		rows.Insert(LF_BookingRecordRow.Create(PAID_ONLY, TODAY - 2, codes, 250, LF_EBookingSettled.PAID, 0, none, "Cmdr Vale"));
		LF_BookingRecords.ApplyAll(rows);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_UIPart Find(notnull array<ref LF_UIPart> parts, string name)
	{
		foreach (LF_UIPart part : parts)
		{
			if (part.GetName() == name)
				return part;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckServed(LF_TestContext ctx)
	{
		LF_PlayerMenuFileData data = LF_PlayerMenuFileTab.Gather(UID, TODAY);
		ctx.Equal(600, LF_PlayerMenuFileTab.TimeServedSeconds(data), "7 min and 3 min in the cell add to 10 min; the paid fine and the other account's hour do not count");

		// The total survives the wire and prints as one line on the Bookings card.
		LF_PlayerMenuFileData back = LF_PlayerMenuFileData.Decode(data.Encode());
		ctx.NotNull(back, "the wire decodes");
		if (!back)
			return;

		ctx.Equal(600, LF_PlayerMenuFileTab.TimeServedSeconds(back), "the served total survives the wire");
		array<ref LF_UIPart> parts = {};
		LF_PlayerMenuFileTab.Build(parts, back);
		LF_UIPart line = Find(parts, LF_PlayerMenuFileTab.ROW_SERVED);
		ctx.NotNull(line, "a time-served line on the file");
		if (!line)
			return;

		ctx.EqualStr("#LF-PlayerMenuFile_TimeServed", line.GetText(), "the line's label");

		// #6367: the label read "Time served at the Correctional Center" (38 characters) and the third-width Bookings card
		// cut it mid-word. A short label stays whole; `--red` reads the old text.
		string label = LF_Terms.Text(line.GetText());
		if (RedProof())
			label = "Time served at the Correctional Center";
		ctx.True(label.Length() <= LABEL_MAX_CHARS, "the time-served label fits its card (" + label.Length().ToString() + " characters)");
		ctx.EqualStr(LF_Terms.Text("#LF-PlayerMenuFile_TimeServedMinutes", "10"), line.GetStatus(), "the line reads 10 min");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckNone(LF_TestContext ctx)
	{
		string none = LF_Terms.Text("#LF-PlayerMenuFile_TimeServedNone");
		array<string> accounts = {PAID_ONLY, CLEAN};
		foreach (string uid : accounts)
		{
			LF_PlayerMenuFileData data = LF_PlayerMenuFileTab.Gather(uid, TODAY);
			ctx.Equal(0, LF_PlayerMenuFileTab.TimeServedSeconds(data), uid + ": no cell time");
			array<ref LF_UIPart> parts = {};
			LF_PlayerMenuFileTab.Build(parts, data);
			LF_UIPart line = Find(parts, LF_PlayerMenuFileTab.ROW_SERVED);
			ctx.NotNull(line, uid + ": the line is still there");
			if (line)
				ctx.EqualStr(none, line.GetStatus(), uid + ": the line says none");
		}
	}
}
