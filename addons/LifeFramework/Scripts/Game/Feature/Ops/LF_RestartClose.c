//------------------------------------------------------------------------------------------------
//! Scheduled-restart close (Ops O8, #1267). Subscribes to LF_OnRestartDue; when the restart time
//! comes it writes MARKER_FILE into the server profile, then asks the engine for a normal close
//! like LF_HostStop, so the SHUTDOWN save runs and the host watchdog (the marker says "restart me",
//! not "stay stopped") boots the server again. Server only; nothing persists here.
//! Register() is called by whoever starts the schedule (LF_RestartWarner, O6T); it is idempotent.
class LF_RestartClose
{
	static const string FEATURE = "Ops";
	//! Read by the host watchdog (docs/roadmap/m4-slices/plan-1006.md, O8 and the watchdog card).
	static const string MARKER_FILE = "$profile:lf-host-restart";

	//! A running event holds the restart at most this long (#5323).
	static const int MAX_HOLD_SECONDS = 1800;	// lf-fixed: the decided cap, never past 30 min
	static const int HOLD_POLL_SECONDS = 10;	// lf-fixed: how often a held restart checks its holds

	protected static ref LF_RestartCloseSubscriber s_Subscriber;
	protected static bool s_bClosing;
	//! The restart was held once already (a second due goes straight to the close).
	protected static bool s_bHeld;
	protected static bool s_bHolding;
	protected static int s_iHoldUntil;
	protected static int s_iTestNow = -1;

	// Test seam: record the close instead of closing, and write the marker to a test path.
	protected static bool s_bSeam;
	protected static string s_sSeamMarker;
	protected static int s_iCloseRequests;
	protected static bool s_bMarkerAtClose;

	//------------------------------------------------------------------------------------------------
	//! Server: subscribes the close to LF_OnRestartDue. \return false when already subscribed.
	static bool Register()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Subscriber)
			s_Subscriber = new LF_RestartCloseSubscriber();

		if (!LF_EventBus.Subscribe(LF_OnRestartDue, s_Subscriber))
			return false;

		// A fresh bus is a fresh world: a close flag or hold from an earlier world in this process is stale.
		s_bClosing = false;
		s_bHeld = false;
		s_bHolding = false;
		s_iHoldUntil = 0;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(CheckHoldLive);

		// A marker left from a crashed run would make a later host stop look like a scheduled restart.
		string marker = MarkerPath();
		if (FileIO.FileExists(marker))
		{
			FileIO.DeleteFile(marker);
			LF_Debug.Warn(FEATURE, string.Format("removed a stale %1 from an earlier run", marker));
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The restart time came: marker first, then the normal close. \return false on a broken marker.
	static bool OnRestartDue()
	{
		if (s_bClosing)
		{
			LF_Debug.Info(FEATURE, "restart due again while closing; ignored");
			return true;
		}

		if (s_bHolding)
		{
			LF_Debug.Info(FEATURE, "restart due again while held; ignored");
			return true;
		}

		// A running event (LF_RestartHold) holds the restart once, up to MAX_HOLD_SECONDS.
		if (!s_bHeld)
		{
			int now = NowSeconds();
			string holder;
			int left = LF_RestartHolds.Longest(now, holder);
			if (left > 0)
			{
				s_bHeld = true;
				s_bHolding = true;
				// The holds end it; the cap is the only clock (a break running late still holds).
				s_iHoldUntil = now + MAX_HOLD_SECONDS;
				LF_Debug.Info(FEATURE, string.Format("restart held by %1: %2 s left, at most until %3", holder, left, s_iHoldUntil));
				if (!s_bSeam)
				{
					LF_NotificationManagerComponent.NotifyAll("#LF-RestartHold_Title", "#LF-RestartHold_Held", 8.0, LF_ENotificationType.WARNING);
					if (GetGame() && GetGame().GetCallqueue())
						GetGame().GetCallqueue().CallLater(CheckHoldLive, HOLD_POLL_SECONDS * 1000, true);
				}

				return true;
			}
		}

		string marker = MarkerPath();
		FileHandle handle = FileIO.OpenFile(marker, FileMode.WRITE);
		if (!handle)
		{
			// Without the marker the watchdog would leave the server down; staying up is safer.
			LF_Debug.Error(FEATURE, string.Format("cannot write %1; not closing, the server runs on past the scheduled restart", marker));
			return false;
		}
		handle.WriteLine("scheduled restart");
		handle.Close();

		s_bClosing = true;
		LF_Debug.Info(FEATURE, string.Format("restart due: wrote %1, closing the game (engine shutdown save follows)", marker));
		RequestClose();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The held restart goes ahead once every hold has cleared or the cap at s_iHoldUntil is reached.
	//! \return True when the hold ended in this call (the close follows).
	static bool CheckHold(int now)
	{
		if (!s_bHolding)
			return false;

		string holder;
		int left = LF_RestartHolds.Longest(now, holder);
		if (left > 0 && now < s_iHoldUntil)
			return false;

		s_bHolding = false;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(CheckHoldLive);

		if (left > 0)
			LF_Debug.Warn(FEATURE, string.Format("restart hold by %1 reached its %2 s cap; closing anyway", holder, MAX_HOLD_SECONDS));
		else
			LF_Debug.Info(FEATURE, "restart hold cleared; the scheduled restart goes ahead");

		OnRestartDue();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The call-queue poll of a held restart.
	static void CheckHoldLive()
	{
		CheckHold(NowSeconds());
	}

	//------------------------------------------------------------------------------------------------
	static bool IsHolding()
	{
		return s_bHolding;
	}

	//------------------------------------------------------------------------------------------------
	//! Unix seconds now, or the test clock.
	protected static int NowSeconds()
	{
		if (s_iTestNow >= 0)
			return s_iTestNow;

		return System.GetUnixTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fix the hold clock; negative goes back to the real clock.
	static void SetTestClock(int unixSeconds)
	{
		s_iTestNow = unixSeconds;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RequestClose()
	{
		if (s_bSeam)
		{
			s_iCloseRequests++;
			s_bMarkerAtClose = FileIO.FileExists(s_sSeamMarker);
			return;
		}

		if (!GetGame())
			return;

		// #5211: a SHUTDOWN save in the last save's whole second ties with it, and the restart can
		// continue the older save. Close a little over a second later instead.
		if (LF_SaveTie.StopMustWait(System.GetUnixTime(), LF_SaveTie.LastSaveUnix()) && GetGame().GetCallqueue())
		{
			LF_Debug.Info(FEATURE, "close waits 1.1 s: a save point was written this second");
			GetGame().GetCallqueue().CallLater(CloseNow, 1100);
			return;
		}

		GetGame().RequestClose();
	}

	//------------------------------------------------------------------------------------------------
	protected static void CloseNow()
	{
		if (GetGame())
			GetGame().RequestClose();
	}

	//------------------------------------------------------------------------------------------------
	protected static string MarkerPath()
	{
		if (s_bSeam)
			return s_sSeamMarker;

		return MARKER_FILE;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: record close requests instead of closing, and write the marker to markerPath.
	static void SetTestSeam(string markerPath)
	{
		s_bSeam = true;
		s_sSeamMarker = markerPath;
	}

	//------------------------------------------------------------------------------------------------
	static int GetCloseRequests()
	{
		return s_iCloseRequests;
	}

	//------------------------------------------------------------------------------------------------
	static bool WasMarkerPresentAtClose()
	{
		return s_bMarkerAtClose;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: drops the seam, the counters and the subscriber (call LF_EventBus.ResetStatics too).
	static void ResetStatics()
	{
		s_Subscriber = null;
		s_bClosing = false;
		s_bSeam = false;
		s_sSeamMarker = "";
		s_iCloseRequests = 0;
		s_bMarkerAtClose = false;
		s_bHeld = false;
		s_bHolding = false;
		s_iHoldUntil = 0;
		s_iTestNow = -1;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(CheckHoldLive);
	}
}

//------------------------------------------------------------------------------------------------
class LF_RestartCloseSubscriber : LF_EventSubscriber
{
	override string GetName()
	{
		return "RestartClose";
	}

	override bool Handle(notnull LF_Event busEvent)
	{
		if (!LF_OnRestartDue.Cast(busEvent))
			return true;

		return LF_RestartClose.OnRestartDue();
	}
}
