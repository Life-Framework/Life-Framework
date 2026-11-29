//------------------------------------------------------------------------------------------------
//! The running prison break when the save was written (#5323, BB-9 of #5215): its phase and the
//! seconds left in it, the starter, the extraction pick and the driver clock.
class LF_PrisonBreakEventRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	int m_iPhase;
	int m_iSecondsLeft;
	//! Unix second the save was written (the stale check).
	int m_iSavedAt;
	string m_sStarter;
	string m_sPointLabel;
	//! Seconds until the driver is at the point, 0 when there or no pick.
	int m_iDriverSecondsLeft;
}

//------------------------------------------------------------------------------------------------
//! One prisoner of the running break and the outcome recorded for them ("" when none yet).
class LF_PrisonBreakPrisonerRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sKey;
	string m_sOutcome;

	//------------------------------------------------------------------------------------------------
	static LF_PrisonBreakPrisonerRow Create(string key, string outcome)
	{
		LF_PrisonBreakPrisonerRow row = new LF_PrisonBreakPrisonerRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sKey = key;
		row.m_sOutcome = outcome;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! A 24 h break bar: the character key and the unix second it ends.
class LF_PrisonBreakBarRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sKey;
	int m_iUntil;

	//------------------------------------------------------------------------------------------------
	static LF_PrisonBreakBarRow Create(string key, int untilUnix)
	{
		LF_PrisonBreakBarRow row = new LF_PrisonBreakBarRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sKey = key;
		row.m_iUntil = untilUnix;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Export and resume of the running break and its bars (the section below calls these).
modded class LF_PrisonBreakEvent
{
	//! A break saved longer ago than this settles as everyone back in the cell (the big-job safety net).
	static const int MAX_RUN_SECONDS = 2700;	// lf-fixed: mirrors LF_BigJobLock.MAX_RUN_SECONDS, the same safety net

	//------------------------------------------------------------------------------------------------
	//! The running break at `now`, null when none runs.
	static LF_PrisonBreakEventRow ExportEvent(int now)
	{
		if (s_ePhase == LF_EPrisonBreakPhase.NONE)
			return null;

		LF_PrisonBreakEventRow row = new LF_PrisonBreakEventRow();
		row.m_iVersion = LF_PrisonBreakEventRow.ROW_VERSION;
		row.m_iPhase = s_ePhase;
		row.m_iSecondsLeft = LF_Utils.MaxInt(0, s_iPhaseEndsAt - now);
		row.m_iSavedAt = now;
		row.m_sStarter = s_sStarterUid;
		row.m_sPointLabel = LF_PrisonBreakExtract.PickedLabel();
		int driverDue = LF_PrisonBreakExtract.DriverDueAt();
		if (driverDue > now)
			row.m_iDriverSecondsLeft = driverDue - now;

		return row;
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_PrisonBreakPrisonerRow> ExportPrisoners()
	{
		array<ref LF_PrisonBreakPrisonerRow> rows = new array<ref LF_PrisonBreakPrisonerRow>();
		if (s_ePhase == LF_EPrisonBreakPhase.NONE || !s_aPrisoners)
			return rows;

		foreach (string uid : s_aPrisoners)
		{
			rows.Insert(LF_PrisonBreakPrisonerRow.Create(uid, LF_PrisonBreakExtract.OutcomeOf(uid)));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! The bars still running at `now`.
	static array<ref LF_PrisonBreakBarRow> ExportBars(int now)
	{
		array<ref LF_PrisonBreakBarRow> rows = new array<ref LF_PrisonBreakBarRow>();
		if (!s_mBars)
			return rows;

		foreach (string uid, int untilUnix : s_mBars)
		{
			if (untilUnix > now)
				rows.Insert(LF_PrisonBreakBarRow.Create(uid, untilUnix));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the bars with the saved ones still running at `now`. \return The number applied.
	static int ApplyBars(array<ref LF_PrisonBreakBarRow> rows, int now)
	{
		s_mBars = new map<string, int>();
		if (!rows)
			return 0;

		foreach (LF_PrisonBreakBarRow row : rows)
		{
			if (row && !row.m_sKey.IsEmpty() && row.m_iUntil > now)
				s_mBars.Set(row.m_sKey, row.m_iUntil);
		}

		return s_mBars.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Resumes a saved break at `now`: the phase with its seconds left, the starter, the prisoners, their
	//! outcomes and the extraction pick, under the big-job lock again. A break saved longer ago than
	//! MAX_RUN_SECONDS, or one that cannot take the lock, settles as everyone back in the cell. Applying
	//! the same save twice changes nothing.
	//! \return The phase after the call.
	static LF_EPrisonBreakPhase ResumeSaved(LF_PrisonBreakEventRow row, array<ref LF_PrisonBreakPrisonerRow> prisoners, int now)
	{
		if (!row || row.m_iPhase <= LF_EPrisonBreakPhase.NONE || row.m_iPhase > LF_EPrisonBreakPhase.OUTCOME || row.m_sStarter.IsEmpty())
		{
			if (row)
				LF_Debug.Error(FEATURE, string.Format("saved break has a bad phase %1 or no starter; not resumed", row.m_iPhase));

			return s_ePhase;
		}

		// A live session is newer than its save: a running break, or one finished after the save, stays.
		if (s_ePhase != LF_EPrisonBreakPhase.NONE)
		{
			LF_Debug.Info(FEATURE, string.Format("saved break not applied: break by %1 already runs in phase %2", s_sStarterUid, s_ePhase));
			return s_ePhase;
		}

		if (LF_PrisonBreakRules.LastFinishAt() >= row.m_iSavedAt)
		{
			LF_Debug.Info(FEATURE, string.Format("saved break by %1 not resumed: a break finished after that save", row.m_sStarter));
			return s_ePhase;
		}

		array<string> uids = {};
		if (prisoners)
		{
			foreach (LF_PrisonBreakPrisonerRow p : prisoners)
			{
				if (p && !p.m_sKey.IsEmpty())
					uids.Insert(p.m_sKey);
			}
		}

		int age = now - row.m_iSavedAt;
		if (age >= MAX_RUN_SECONDS)
		{
			SettleBackInCell(row.m_sStarter, uids, now, string.Format("saved %1 s ago, past the %2 s limit", age, MAX_RUN_SECONDS));
			return s_ePhase;
		}

		// The lock: a live re-apply already holds it; a fresh boot takes it again.
		int lockNow = LF_BigJobLock.Now();
		if (LF_BigJobLock.RunningJob(lockNow) != JOB_KEY && LF_BigJobLock.TryBegin(JOB_KEY, row.m_sStarter, 0, lockNow) != LF_EBigJobLock.OK)
		{
			SettleBackInCell(row.m_sStarter, uids, now, "the big-job lock is taken");
			return s_ePhase;
		}

		LF_EPrisonBreakPhase old = s_ePhase;
		s_sStarterUid = row.m_sStarter;
		s_aPrisoners = uids;
		s_ePhase = row.m_iPhase;
		s_iPhaseEndsAt = now + LF_Utils.MaxInt(0, row.m_iSecondsLeft);

		// The settle of the outcome ran before the save; only the end is left.
		if (s_ePhase == LF_EPrisonBreakPhase.OUTCOME)
		{
			LF_Debug.Info(FEATURE, string.Format("break by %1 was saved in its outcome; finishing it", s_sStarterUid));
			Finish("over");
			return s_ePhase;
		}

		if (old != s_ePhase)
			Announce(old, "resumed");

		// A resumed escape phase keeps its clock; the door itself stays locked after a restart.
		if (s_ePhase != LF_EPrisonBreakPhase.NONE)
		{
			LF_PrisonBreakExtract.RestoreSaved(row.m_sPointLabel, row.m_iDriverSecondsLeft, prisoners, now);
			// At least 1 s: a phase saved at its last second still needs its tick.
			ScheduleTick(LF_Utils.MaxInt(1, row.m_iSecondsLeft));
			LF_Debug.Info(FEATURE, string.Format("break by %1 resumed in phase %2: %3 s left, %4 prisoner(s), point '%5'", s_sStarterUid, s_ePhase, row.m_iSecondsLeft, uids.Count(), row.m_sPointLabel));
		}

		return s_ePhase;
	}

	//------------------------------------------------------------------------------------------------
	//! A saved break that cannot resume: every escapee back in the cell with no extra term, the island
	//! cooldown starts, logged and announced.
	protected static void SettleBackInCell(string starter, notnull array<string> uids, int now, string why)
	{
		int back = 0;
		foreach (string uid : uids)
		{
			if (!LF_PrisonBreak.IsEscaped(uid))
				continue;

			LF_Jail.Recapture(uid, 0, null);
			LF_PrisonBreak.ClearEscaped(uid);
			back++;
		}

		LF_PrisonBreakRules.NoteFinished(now);
		LF_Debug.Warn(FEATURE, string.Format("saved break by %1 not resumed (%2): everyone back in the cell, %3 escapee(s) retaken", starter, why, back));
		LF_NotificationManagerComponent.NotifyAll("#LF-PrisonBreakSave_Title", "#LF-PrisonBreakSave_Settled", 8.0, LF_ENotificationType.INFO);
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the running break still needs at `now`: this phase and every later one. 0 when none runs.
	static int SecondsToEnd(int now)
	{
		if (s_ePhase == LF_EPrisonBreakPhase.NONE)
			return 0;

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		int left = LF_Utils.MaxInt(0, s_iPhaseEndsAt - now);
		int phase = s_ePhase + 1;
		while (phase <= LF_EPrisonBreakPhase.OUTCOME)
		{
			left += PhaseSeconds(config, phase);
			phase++;
		}

		return left;
	}
}

//------------------------------------------------------------------------------------------------
//! The island cooldown's start, saved with the section (the big-job lock keeps no prison-break cooldown).
modded class LF_PrisonBreakRules
{
	//------------------------------------------------------------------------------------------------
	//! Unix second the last break finished, 0 when none.
	static int LastFinishAt()
	{
		return s_iLastFinishAt;
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the later of the saved and the session's finish, so a second load changes nothing.
	static void ApplyLastFinish(int unixSeconds)
	{
		if (unixSeconds > s_iLastFinishAt)
			s_iLastFinishAt = unixSeconds;
	}
}

//------------------------------------------------------------------------------------------------
//! Resume of the extraction pick and the outcomes.
modded class LF_PrisonBreakExtract
{
	//------------------------------------------------------------------------------------------------
	//! Finds the saved point by its label and restarts the driver clock; restores the outcomes.
	static void RestoreSaved(string label, int driverSecondsLeft, array<ref LF_PrisonBreakPrisonerRow> prisoners, int now)
	{
		s_mOutcomes = new map<string, string>();
		if (prisoners)
		{
			foreach (LF_PrisonBreakPrisonerRow p : prisoners)
			{
				if (p && !p.m_sKey.IsEmpty() && !p.m_sOutcome.IsEmpty())
					s_mOutcomes.Set(p.m_sKey, p.m_sOutcome);
			}
		}

		if (label.IsEmpty())
			return;

		array<IEntity> places = {};
		LF_Places.FindAll(PLACE_KIND, places);
		foreach (IEntity point : places)
		{
			if (!point || LabelOf(point) != label)
				continue;

			s_PointId = point.GetID();
			s_sPointLabel = label;
			s_iPickedAt = now;
			s_iDriverDueAt = now + LF_Utils.MaxInt(0, driverSecondsLeft);
			s_bDriverLogged = driverSecondsLeft <= 0;
			if (driverSecondsLeft > 0 && GetGame() && GetGame().GetCallqueue())
			{
				GetGame().GetCallqueue().Remove(LogDriverArrived);
				GetGame().GetCallqueue().CallLater(LogDriverArrived, driverSecondsLeft * 1000, false);
			}

			return;
		}

		LF_Debug.Error(FEATURE, string.Format("saved extraction point '%1' is not placed any more; the break runs on with no car", label));
	}
}

//------------------------------------------------------------------------------------------------
//! A running break holds the scheduled restart until it ends (LF_RestartClose caps it at 30 min).
class LF_PrisonBreakRestartHold : LF_RestartHold
{
	override string HoldName()
	{
		return "prison-break";
	}

	override int SecondsLeft(int now)
	{
		return LF_PrisonBreakEvent.SecondsToEnd(now);
	}
}

//------------------------------------------------------------------------------------------------
//! Save section "prisonbreak_event" (#5323): the running break and the 24 h bars. Applied after the
//! "prisonbreak" section (name order), so the escapees are known when a stale break settles.
class LF_PrisonBreakEventSavePayload : LF_SavePayload
{
	static const string NAME = "prisonbreak_event";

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
	override void WriteSection(notnull SaveContext context)
	{
		int now = LF_PrisonBreakEvent.Now();
		array<ref LF_PrisonBreakEventRow> rows = new array<ref LF_PrisonBreakEventRow>();
		LF_PrisonBreakEventRow row = LF_PrisonBreakEvent.ExportEvent(now);
		if (row)
			rows.Insert(row);

		array<ref LF_PrisonBreakPrisonerRow> prisoners = LF_PrisonBreakEvent.ExportPrisoners();
		array<ref LF_PrisonBreakBarRow> bars = LF_PrisonBreakEvent.ExportBars(now);
		context.WriteValue("rows", rows);
		context.WriteValue("prisoners", prisoners);
		context.WriteValue("bars", bars);
		context.WriteValue("lastFinish", LF_PrisonBreakRules.LastFinishAt());
		LF_Debug.Log("Persistence", string.Format("saved %1 prison break(s), %2 prisoner(s), %3 bar(s)", rows.Count(), prisoners.Count(), bars.Count()));
	}

	//------------------------------------------------------------------------------------------------
	override bool ReadSection(notnull LoadContext context, int savedVersion)
	{
		array<ref LF_PrisonBreakEventRow> rows = new array<ref LF_PrisonBreakEventRow>();
		array<ref LF_PrisonBreakPrisonerRow> prisoners = new array<ref LF_PrisonBreakPrisonerRow>();
		array<ref LF_PrisonBreakBarRow> bars = new array<ref LF_PrisonBreakBarRow>();
		if (!context.ReadValue("rows", rows) || !context.ReadValue("prisoners", prisoners) || !context.ReadValue("bars", bars))
		{
			LF_Debug.Warn(LF_PrisonBreakEvent.FEATURE, "prison break event failed to read; no break resumes, no bar is restored");
			return false;
		}

		int lastFinish;
		if (context.ReadValue("lastFinish", lastFinish))
			LF_PrisonBreakRules.ApplyLastFinish(lastFinish);

		int now = LF_PrisonBreakEvent.Now();
		int applied = LF_PrisonBreakEvent.ApplyBars(bars, now);
		if (!rows.IsEmpty())
			LF_PrisonBreakEvent.ResumeSaved(rows.Get(0), prisoners, now);

		LF_Debug.Info("Persistence", string.Format("prison break event: %1 saved break(s), %2 bar(s) restored", rows.Count(), applied));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A save from before the section held no running break and no bars.
	override void OnAbsent()
	{
		LF_Debug.Info(LF_PrisonBreakEvent.FEATURE, "save has no prison break event; no break resumes");
	}
}
