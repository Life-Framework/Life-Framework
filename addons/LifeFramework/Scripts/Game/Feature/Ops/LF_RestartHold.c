//------------------------------------------------------------------------------------------------
//! A reason to hold the scheduled restart (#5323, BB-9 of #5215). A feature that runs a timed server
//! event subclasses this in its own file; LF_RestartHolds finds every subclass by reflection (rule 10),
//! so Ops never names a feature. LF_RestartClose asks before it closes.
class LF_RestartHold : Managed
{
	//------------------------------------------------------------------------------------------------
	//! The log name of the hold ("prison-break").
	string HoldName()
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the event still needs at `now` (unix seconds), 0 when nothing runs.
	int SecondsLeft(int now)
	{
		return 0;
	}
}

//------------------------------------------------------------------------------------------------
//! The holds, found once by reflection, plus a test seam that adds a fixed hold.
class LF_RestartHolds
{
	protected static bool s_bDiscovered;
	protected static ref array<ref LF_RestartHold> s_aHolds;
	//! Tests only: a hold of this many seconds; 0 adds none.
	protected static int s_iTestSeconds;

	//------------------------------------------------------------------------------------------------
	protected static void EnsureDiscovered()
	{
		if (s_bDiscovered)
			return;

		s_bDiscovered = true;
		s_aHolds = new array<ref LF_RestartHold>();
		array<typename> types = {};
		typename base = LF_RestartHold;
		base.GetInheritedTypes(types);
		foreach (typename t : types)
		{
			if (t == base)
				continue;

			LF_RestartHold hold = LF_RestartHold.Cast(t.Spawn());
			if (hold)
				s_aHolds.Insert(hold);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The longest hold at `now`, 0 when none is active.
	//! \param[out] holder The name of the longest hold.
	static int Longest(int now, out string holder)
	{
		EnsureDiscovered();
		holder = string.Empty;
		int longest = 0;
		if (s_iTestSeconds > 0)
		{
			longest = s_iTestSeconds;
			holder = "test";
		}

		foreach (LF_RestartHold hold : s_aHolds)
		{
			if (!hold)
				continue;

			int left = hold.SecondsLeft(now);
			if (left > longest)
			{
				longest = left;
				holder = hold.HoldName();
			}
		}

		return longest;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: a fixed hold of `seconds`; 0 removes it.
	static void SetTestSeconds(int seconds)
	{
		s_iTestSeconds = seconds;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iTestSeconds = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_RestartHolds' test seam (LF_StaticReset finds it by reflection).
class LF_RestartHolds_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_RestartHolds";
	}

	override void Apply()
	{
		LF_RestartHolds.ResetStatics();
	}
}
