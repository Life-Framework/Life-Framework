// LF_NewspaperColumnsSavePayload.c: the save section for the Courier's 0.5 week logs (#5741 follow-up). Server only.
//
// Save section "courier_columns": the reserve depot story's runs (LF_NewspaperEditionReserve), the turf
// column's pole raises (LF_NewspaperEditionTurf) and the prison column's transfers
// (LF_NewspaperEditionPrison). Before this section a restart forgot all three, so the first edition built
// after a restart dropped the week's reserve story and both columns.
//
// PUBLIC FACTS ONLY (N31, #4303). The logs hold nothing the paper does not print: a run is its outcome and
// crew count, a raise is the village and the gang's printed name, a transfer is a time. No player id,
// gang id or prisoner is written. The load applies the same rules as the capture: a run that is not news
// (called off, expired) and a raise with no pole or no holder are dropped.

//------------------------------------------------------------------------------------------------
//! One saved reserve run. Its own shape, so the save does not move when LF_NewspaperReserveFact grows.
class LF_NewspaperReserveRow : Managed
{
	int m_iOutcome;
	int m_iCrewSize;
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
//! One saved turf pole raise.
class LF_NewspaperTurfRow : Managed
{
	string m_sPoleId;
	string m_sVillage;
	string m_sGang;
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
//! One saved transfer to the Correctional Center.
class LF_NewspaperPrisonRow : Managed
{
	int m_iUnixTime;
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperColumnsSavePayload : LF_SavePayload
{
	static const string NAME = "courier_columns";

	//------------------------------------------------------------------------------------------------
	override string Name()
	{
		return NAME;
	}

	//------------------------------------------------------------------------------------------------
	override int Version()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! A saved reserve run as a fact, or null when it is not news.
	static LF_NewspaperReserveFact ReserveFromRow(LF_NewspaperReserveRow row)
	{
		if (!row)
			return null;

		LF_EReserveOutcome outcome = row.m_iOutcome;
		if (!LF_NewspaperEditionReserve.IsPrintable(outcome))
			return null;

		LF_NewspaperReserveFact fact = new LF_NewspaperReserveFact();
		fact.m_eOutcome = outcome;
		fact.m_iCrewSize = LF_Utils.MaxInt(row.m_iCrewSize, 0);
		fact.m_iUnixTime = row.m_iUnixTime;
		return fact;
	}

	//------------------------------------------------------------------------------------------------
	//! A saved raise as a fact, or null with no pole or no holder (Capture never logs those).
	static LF_NewspaperTurfFact TurfFromRow(LF_NewspaperTurfRow row)
	{
		if (!row || row.m_sPoleId.IsEmpty() || row.m_sGang.IsEmpty())
			return null;

		LF_NewspaperTurfFact fact = new LF_NewspaperTurfFact();
		fact.m_sPoleId = row.m_sPoleId;
		fact.m_sVillage = row.m_sVillage;
		if (fact.m_sVillage.IsEmpty())
			fact.m_sVillage = LF_NewspaperEditionTurf.VillageName(row.m_sPoleId);

		fact.m_sGang = row.m_sGang;
		fact.m_iUnixTime = row.m_iUnixTime;
		return fact;
	}

	//------------------------------------------------------------------------------------------------
	override void WriteSection(notnull SaveContext context)
	{
		array<ref LF_NewspaperReserveRow> reserve = new array<ref LF_NewspaperReserveRow>();
		foreach (LF_NewspaperReserveFact run : LF_NewspaperEditionReserve.Facts())
		{
			if (!run || !LF_NewspaperEditionReserve.IsPrintable(run.m_eOutcome))
				continue;

			LF_NewspaperReserveRow reserveRow = new LF_NewspaperReserveRow();
			reserveRow.m_iOutcome = run.m_eOutcome;
			reserveRow.m_iCrewSize = run.m_iCrewSize;
			reserveRow.m_iUnixTime = run.m_iUnixTime;
			reserve.Insert(reserveRow);
		}

		array<ref LF_NewspaperTurfRow> turf = new array<ref LF_NewspaperTurfRow>();
		foreach (LF_NewspaperTurfFact raise : LF_NewspaperEditionTurf.Facts())
		{
			if (!raise || raise.m_sPoleId.IsEmpty() || raise.m_sGang.IsEmpty())
				continue;

			LF_NewspaperTurfRow turfRow = new LF_NewspaperTurfRow();
			turfRow.m_sPoleId = raise.m_sPoleId;
			turfRow.m_sVillage = raise.m_sVillage;
			turfRow.m_sGang = raise.m_sGang;
			turfRow.m_iUnixTime = raise.m_iUnixTime;
			turf.Insert(turfRow);
		}

		array<ref LF_NewspaperPrisonRow> prison = new array<ref LF_NewspaperPrisonRow>();
		foreach (LF_NewspaperPrisonFact transfer : LF_NewspaperEditionPrison.Facts())
		{
			if (!transfer)
				continue;

			LF_NewspaperPrisonRow prisonRow = new LF_NewspaperPrisonRow();
			prisonRow.m_iUnixTime = transfer.m_iUnixTime;
			prison.Insert(prisonRow);
		}

		context.WriteValue("reserve", reserve);
		context.WriteValue("turf", turf);
		context.WriteValue("prison", prison);
		LF_Debug.Log("Persistence", string.Format("saved the Courier columns: %1 reserve run(s), %2 pole raise(s), %3 transfer(s)", reserve.Count(), turf.Count(), prison.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_NewspaperReserveRow> reserve = new array<ref LF_NewspaperReserveRow>();
		array<ref LF_NewspaperTurfRow> turf = new array<ref LF_NewspaperTurfRow>();
		array<ref LF_NewspaperPrisonRow> prison = new array<ref LF_NewspaperPrisonRow>();
		if (!context.ReadValue("reserve", reserve) || !context.ReadValue("turf", turf) || !context.ReadValue("prison", prison))
		{
			LF_Debug.Warn(LF_Newspaper.FEATURE, "the Courier columns' save failed to read; the columns print from this session's facts");
			return false;
		}

		// Replace, never add: loading twice ends in the same logs. Each log keeps its newest MAX_FACTS.
		int dropped;
		array<ref LF_NewspaperReserveFact> runs = LF_NewspaperEditionReserve.Facts();
		runs.Clear();
		foreach (LF_NewspaperReserveRow reserveRow : reserve)
		{
			LF_NewspaperReserveFact run = ReserveFromRow(reserveRow);
			if (!run)
			{
				dropped++;
				continue;
			}

			runs.Insert(run);
		}

		while (runs.Count() > LF_NewspaperEditionReserve.MAX_FACTS)
			runs.RemoveOrdered(0);

		array<ref LF_NewspaperTurfFact> raises = LF_NewspaperEditionTurf.Facts();
		raises.Clear();
		foreach (LF_NewspaperTurfRow turfRow : turf)
		{
			LF_NewspaperTurfFact raise = TurfFromRow(turfRow);
			if (!raise)
			{
				dropped++;
				continue;
			}

			raises.Insert(raise);
		}

		while (raises.Count() > LF_NewspaperEditionTurf.MAX_FACTS)
			raises.RemoveOrdered(0);

		array<ref LF_NewspaperPrisonFact> transfers = LF_NewspaperEditionPrison.Facts();
		transfers.Clear();
		foreach (LF_NewspaperPrisonRow prisonRow : prison)
		{
			if (!prisonRow)
				continue;

			LF_NewspaperPrisonFact transfer = new LF_NewspaperPrisonFact();
			transfer.m_iUnixTime = prisonRow.m_iUnixTime;
			transfers.Insert(transfer);
		}

		while (transfers.Count() > LF_NewspaperEditionPrison.MAX_FACTS)
			transfers.RemoveOrdered(0);

		if (dropped > 0)
			LF_Debug.Warn(LF_Newspaper.FEATURE, string.Format("%1 saved column fact(s) the paper never prints were dropped", dropped));

		LF_Debug.Info("Persistence", string.Format("applied the Courier columns: %1 reserve run(s), %2 pole raise(s), %3 transfer(s)", runs.Count(), raises.Count(), transfers.Count()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section kept no column fact: the reserve story and both columns print from the
	//! runs, raises and transfers that come in now.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_Newspaper.FEATURE, "save has no Courier columns; the reserve story and the turf and prison columns start from new facts");
	}
}
