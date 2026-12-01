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

		// The settled view: retaken (the tracker) or escaped (the tracker or the extraction).
		foreach (string uid : s_aPrisoners)
		{
			rows.Insert(LF_PrisonBreakPrisonerRow.Create(uid, LF_PrisonBreakOutcome.OutcomeOf(uid)));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Everyone who walked out in the running break's window (empty when none runs).
	static array<string> ExportWalkedOut()
	{
		array<string> uids = {};
		if (s_ePhase != LF_EPrisonBreakPhase.NONE && s_aWalkedOut)
			uids.Copy(s_aWalkedOut);

		return uids;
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
	//! Adds the saved bars still running at `now`; a bar the session already holds keeps the later end,
	//! so a second load (or a live re-apply after a settle) never shortens or drops one.
	//! \return The number of saved bars applied.
	static int ApplyBars(array<ref LF_PrisonBreakBarRow> rows, int now)
	{
		if (!s_mBars)
			s_mBars = new map<string, int>();

		if (!rows)
			return 0;

		int applied = 0;
		foreach (LF_PrisonBreakBarRow row : rows)
		{
			if (!row || row.m_sKey.IsEmpty() || row.m_iUntil <= now)
				continue;

			int held;
			if (s_mBars.Find(row.m_sKey, held) && held >= row.m_iUntil)
			{
				applied++;
				continue;
			}

			s_mBars.Set(row.m_sKey, row.m_iUntil);
			applied++;
		}

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Resumes a saved break at `now`: the phase with its seconds left, the starter, the prisoners, their
	//! outcomes and the extraction pick, under the big-job lock again. A break saved longer ago than
	//! MAX_RUN_SECONDS, or one that cannot take the lock, settles as everyone back in the cell. Applying
	//! the same save twice changes nothing.
	//! \param walkedOut Everyone who walked out in the saved break's window (crew or not); null for none.
	//! \return The phase after the call.
	//! \param doorOpen The jail door was held open by a breach when the save was written.
	//! \param site The saved site (LF_PrisonBreakCompound.SITE_*); "" (an older save) is the cell.
	static LF_EPrisonBreakPhase ResumeSaved(LF_PrisonBreakEventRow row, array<ref LF_PrisonBreakPrisonerRow> prisoners, int now, array<string> walkedOut = null, bool doorOpen = false, string site = "")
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

		// Back in the cell covers everyone who walked out in this break, not only the crew.
		array<string> walkers = {};
		if (walkedOut)
		{
			foreach (string walker : walkedOut)
			{
				if (!walker.IsEmpty() && !walkers.Contains(walker))
					walkers.Insert(walker);
			}
		}

		int age = now - row.m_iSavedAt;
		if (age >= MAX_RUN_SECONDS)
		{
			SettleBackInCell(row, prisoners, uids, walkers, now, string.Format("saved %1 s ago, past the %2 s limit", age, MAX_RUN_SECONDS));
			return s_ePhase;
		}

		// The lock: a live re-apply already holds it; a fresh boot takes it again.
		int lockNow = LF_BigJobLock.Now();
		if (LF_BigJobLock.RunningJob(lockNow) != JOB_KEY && LF_BigJobLock.TryBegin(JOB_KEY, row.m_sStarter, 0, lockNow) != LF_EBigJobLock.OK)
		{
			SettleBackInCell(row, prisoners, uids, walkers, now, "the big-job lock is taken");
			return s_ePhase;
		}

		LF_EPrisonBreakPhase old = s_ePhase;
		s_sStarterUid = row.m_sStarter;
		s_aPrisoners = uids;
		s_aWalkedOut = walkers;
		s_ePhase = row.m_iPhase;
		s_iPhaseEndsAt = now + LF_Utils.MaxInt(0, row.m_iSecondsLeft);

		// The settle of the outcome ran before the save (its bars are in the save); only the end is
		// left, and Finish must not settle (and pay) a second time.
		if (s_ePhase == LF_EPrisonBreakPhase.OUTCOME)
		{
			LF_PrisonBreakOutcome.SetSettledForResume(true);
			LF_Debug.Info(FEATURE, string.Format("break by %1 was saved in its outcome; finishing it", s_sStarterUid));
			Finish("over");
			return s_ePhase;
		}

		// Saved before its outcome: whichever way it ends from here, it settles once.
		LF_PrisonBreakOutcome.SetSettledForResume(false);

		// The saved point and outcomes first, then the phase change, which then picks no new point.
		LF_PrisonBreakExtract.SetResuming(true);
		LF_PrisonBreakExtract.RestoreSaved(row.m_sPointLabel, row.m_iDriverSecondsLeft, prisoners, now);
		// The site before the phase change: a compound escape opens its gate and holds the window there.
		LF_PrisonBreakCompound.RestoreSaved(site);
		if (old != s_ePhase)
			Announce(old, "resumed");

		LF_PrisonBreakExtract.SetResuming(false);
		// After the phase change: a resume into prep clears the tracker for a new break.
		LF_PrisonBreakTrack.RestoreSaved(prisoners);
		if (s_ePhase == LF_EPrisonBreakPhase.NONE)
			return s_ePhase;

		// A resumed escape phase has its window for the rest of the phase, as the live phase has; the
		// door opens again only when a breach held it open at the save (an unbreached door stays shut,
		// and the two-layer jail's charges free the cell themselves).
		if (s_ePhase == LF_EPrisonBreakPhase.ESCAPE)
		{
			LF_PrisonBreakRules.OpenWindowUntil(s_iPhaseEndsAt);
			if (doorOpen && !LF_JailBreak.IsTwoLayer())
				LF_PrisonBreak.ReopenAfterRestart(s_iPhaseEndsAt, now);
		}

		// At least 1 s: a phase saved at its last second still needs its tick.
		ScheduleTick(LF_Utils.MaxInt(1, row.m_iSecondsLeft));
		LF_Debug.Info(FEATURE, string.Format("break by %1 resumed in phase %2 at the %3: %4 s left, %5 prisoner(s), %6 walked out, point '%7'", s_sStarterUid, s_ePhase, LF_PrisonBreakCompound.Site(), row.m_iSecondsLeft, uids.Count(), walkers.Count(), row.m_sPointLabel));
		return s_ePhase;
	}

	//------------------------------------------------------------------------------------------------
	//! A saved break that cannot resume: everyone who walked out (crew or not) back in the cell with
	//! no extra term, a saved retake still earns its 24 h bar, the island cooldown starts, logged and
	//! announced. No recapture pay: nobody is on duty at the boot that settles it.
	protected static void SettleBackInCell(notnull LF_PrisonBreakEventRow row, array<ref LF_PrisonBreakPrisonerRow> prisoners, notnull array<string> uids, notnull array<string> walkers, int now, string why)
	{
		array<string> everyone = {};
		everyone.Copy(uids);
		foreach (string walker : walkers)
		{
			if (!everyone.Contains(walker))
				everyone.Insert(walker);
		}

		int back = 0;
		foreach (string uid : everyone)
		{
			if (!LF_PrisonBreak.IsEscaped(uid))
				continue;

			LF_Jail.Recapture(uid, 0, null);
			LF_PrisonBreak.ClearEscaped(uid);
			back++;
		}

		// A break saved in its outcome was settled before the save; its bars are already back.
		int barred = 0;
		if (prisoners && row.m_iPhase != LF_EPrisonBreakPhase.OUTCOME)
		{
			foreach (LF_PrisonBreakPrisonerRow p : prisoners)
			{
				if (!p || p.m_sKey.IsEmpty() || p.m_sOutcome != LF_PrisonBreakTrack.OUTCOME_RETAKEN)
					continue;

				Bar(p.m_sKey, now + LF_PrisonBreakOutcome.BAR_SECONDS);
				barred++;
			}
		}

		LF_PrisonBreakRules.NoteFinished(now);
		LF_Debug.Warn(FEATURE, string.Format("saved break by %1 not resumed (%2): everyone back in the cell, %3 escapee(s) retaken, %4 barred", row.m_sStarter, why, back, barred));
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

	//------------------------------------------------------------------------------------------------
	//! A resumed escape phase: the window runs to the phase's saved end, not a fresh full window.
	static void OpenWindowUntil(int endsAtUnix)
	{
		s_iWindowEndsAt = endsAtUnix;
	}
}

//------------------------------------------------------------------------------------------------
//! The door of a resumed escape phase.
modded class LF_PrisonBreak
{
	//------------------------------------------------------------------------------------------------
	//! Whether a breach holds the jail door open for the running window (the save writes it). A window
	//! held on the compound gate (#5677) is not the jail door: a resume must never open the station cell.
	static bool HoldsDoor()
	{
		return !s_sWindowDoor.IsEmpty() && s_sWindowDoor == LF_Jail.DoorTargetId();
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the resume of a break saved in its escape phase with the door breached open: the
	//! window opens until the phase's end and the jail door opens again (a restart left it locked), so
	//! a prisoner who walks out now is an escapee. The end of the escape phase locks it again (Close).
	//! \return True when the window and the door are open.
	static bool ReopenAfterRestart(int endsAtUnix, int now)
	{
		if (endsAtUnix <= now)
			return false;

		LF_PrisonBreakRules.OpenWindowUntil(endsAtUnix);
		string doorId = LF_Jail.DoorTargetId();
		if (doorId.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "resumed escape phase: no jail door target is set, the door stays shut");
			return false;
		}

		if (!LF_Breach.IsOpen(doorId) && !LF_Breach.Apply(LF_BreachRecord.Create(doorId, true)))
		{
			LF_Debug.Error(FEATURE, string.Format("resumed escape phase: door %1 could not be opened again", doorId));
			return false;
		}

		// Held only once open: a door that failed to open leaves a later breach its record and dispatch.
		s_sWindowDoor = doorId;
		LF_Debug.Info(FEATURE, string.Format("break window open again after the restart: door %1, %2 s left", doorId, endsAtUnix - now));
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The tracker's retakes of a resumed break.
modded class LF_PrisonBreakTrack
{
	//------------------------------------------------------------------------------------------------
	//! Puts the saved "retaken" outcomes back, so the settle bars them and pays for them.
	static void RestoreSaved(array<ref LF_PrisonBreakPrisonerRow> prisoners)
	{
		if (!prisoners)
			return;

		foreach (LF_PrisonBreakPrisonerRow p : prisoners)
		{
			if (p && !p.m_sKey.IsEmpty() && p.m_sOutcome == OUTCOME_RETAKEN)
				RecordOutcome(p.m_sKey, OUTCOME_RETAKEN, "");
		}
	}
}

//------------------------------------------------------------------------------------------------
//! Resume of the extraction pick and the outcomes.
modded class LF_PrisonBreakExtract
{
	//------------------------------------------------------------------------------------------------
	//! Finds the saved point by its label, restarts the driver clock and announces that point (never a
	//! new pick); restores the escaped outcomes (the retakes are the tracker's).
	static void RestoreSaved(string label, int driverSecondsLeft, array<ref LF_PrisonBreakPrisonerRow> prisoners, int now)
	{
		ResetBreak();
		s_mOutcomes = new map<string, string>();
		if (prisoners)
		{
			foreach (LF_PrisonBreakPrisonerRow p : prisoners)
			{
				if (p && !p.m_sKey.IsEmpty() && p.m_sOutcome == OUTCOME_ESCAPED)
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

			LF_Debug.Info(FEATURE, string.Format("extraction point %1 restored from the save; the driver is there at %2", s_sPointLabel, s_iDriverDueAt));
			LF_EventBus.Publish(LF_OnPrisonBreakExtractPicked.Create(s_sPointLabel, point.GetOrigin(), s_iDriverDueAt));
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

#ifdef LF_E2E_HOST_STOP
	protected static ref LF_PrisonBreakEventRow s_E2ESeed;
	protected static ref array<ref LF_PrisonBreakPrisonerRow> s_aE2ESeedPrisoners;
	protected static string s_sE2ESeedSite;

	//------------------------------------------------------------------------------------------------
	//! wt e2e pass 1 only: a running break the shutdown save writes when no real break runs, at `site`.
	static void SeedForE2E(LF_PrisonBreakEventRow row, array<ref LF_PrisonBreakPrisonerRow> prisoners, string site = "")
	{
		s_E2ESeed = row;
		s_aE2ESeedPrisoners = prisoners;
		s_sE2ESeedSite = site;
	}

	protected static ref array<ref LF_PrisonBreakBarRow> s_aE2EBarSeeds;

	//------------------------------------------------------------------------------------------------
	//! wt e2e pass 1 only: bars the shutdown save writes beside the session's own, so a later test of
	//! pass 1 that resets the break statics cannot drop them before the save (#5651).
	static void SeedBarsForE2E(array<ref LF_PrisonBreakBarRow> bars)
	{
		s_aE2EBarSeeds = bars;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsShutdownSave()
	{
		if (!GetGame())
			return false;

		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode)
			return false;

		LF_PersistenceManagerComponent manager = LF_PersistenceManagerComponent.Cast(gameMode.FindComponent(LF_PersistenceManagerComponent));
		return manager && manager.IsSessionEnding();
	}
#endif

	//------------------------------------------------------------------------------------------------
	override string Name()
	{
		return NAME;
	}

	//------------------------------------------------------------------------------------------------
	//! The version of this section the boot's first read met (0 before any read): a pass-2 e2e check of
	//! the saved site asks it, since a save from before v2 holds no site.
	protected static int s_iFirstReadVersion;

	//------------------------------------------------------------------------------------------------
	static int FirstReadVersion()
	{
		return s_iFirstReadVersion;
	}

	//------------------------------------------------------------------------------------------------
	//! 2 (#5677 split): the "site" value, the running break's site (cell or compound).
	override int Version()
	{
		return 2;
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
		array<string> walkedOut = LF_PrisonBreakEvent.ExportWalkedOut();
		// "" when no break runs; the site of the running one otherwise.
		string site = LF_PrisonBreakCompound.Site();
#ifdef LF_E2E_HOST_STOP
		// wt e2e pass 1: the SHUTDOWN save carries a running break for the reload boot to resume. It
		// lives only in that save, so no later test of pass 1 (many reload every section) meets it.
		if (rows.IsEmpty() && s_E2ESeed && IsShutdownSave())
		{
			s_E2ESeed.m_iSavedAt = now;
			rows.Insert(s_E2ESeed);
			if (s_aE2ESeedPrisoners)
				prisoners = s_aE2ESeedPrisoners;

			site = s_sE2ESeedSite;
		}
#endif
		array<ref LF_PrisonBreakBarRow> bars = LF_PrisonBreakEvent.ExportBars(now);
#ifdef LF_E2E_HOST_STOP
		if (s_aE2EBarSeeds && IsShutdownSave())
		{
			foreach (LF_PrisonBreakBarRow seed : s_aE2EBarSeeds)
			{
				if (seed && seed.m_iUntil > now)
					bars.Insert(seed);
			}
		}
#endif
		context.WriteValue("rows", rows);
		context.WriteValue("prisoners", prisoners);
		context.WriteValue("bars", bars);
		context.WriteValue("lastFinish", LF_PrisonBreakRules.LastFinishAt());
		context.WriteValue("walkedOut", walkedOut);
		bool doorOpen = false;
		if (row)
			doorOpen = LF_PrisonBreak.HoldsDoor();

		context.WriteValue("doorOpen", doorOpen);
		context.WriteValue("site", site);
		LF_Debug.Log("Persistence", string.Format("saved %1 prison break(s) at '%2', %3 prisoner(s), %4 bar(s)", rows.Count(), site, prisoners.Count(), bars.Count()));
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

		// Absent in a save from before #5407: nobody outside the crew is known to have walked out.
		array<string> walkedOut = {};
		context.ReadValue("walkedOut", walkedOut);
		// Absent in an older save: the door is treated as shut (never opened for free).
		bool doorOpen = false;
		context.ReadValue("doorOpen", doorOpen);
		if (s_iFirstReadVersion == 0)
			s_iFirstReadVersion = savedVersion;

		// v2 (#5677 split): the break's site. A v1 save never ran a break at the compound it knew of:
		// its break resumes at the cell.
		string site = LF_PrisonBreakCompound.SITE_CELL;
		if (savedVersion >= 2 && !context.ReadValue("site", site))
		{
			LF_Debug.Warn(LF_PrisonBreakEvent.FEATURE, "prison break event v2 has no site; a saved break resumes at the cell");
			site = LF_PrisonBreakCompound.SITE_CELL;
		}

		int now = LF_PrisonBreakEvent.Now();
		int applied = LF_PrisonBreakEvent.ApplyBars(bars, now);
		if (!rows.IsEmpty())
			LF_PrisonBreakEvent.ResumeSaved(rows.Get(0), prisoners, now, walkedOut, doorOpen, site);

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
