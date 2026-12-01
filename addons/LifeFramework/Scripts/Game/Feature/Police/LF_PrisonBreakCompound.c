//------------------------------------------------------------------------------------------------
//! The prison break at the Correctional Center compound (#5677, DT-24 of #5644; decision D12 of the
//! 0.5.0 plan). The 0.4.0 break event (LF_PrisonBreakEvent) runs at one of two sites: the station
//! cell, as it always has, or the compound (LF_PrisonZone). The site is decided when the prep phase
//! starts: where most of the crew's counted members serve. A member on the PRISON custody tier serves
//! in the compound, any other tier in the station cell; a tie, or no zone placed, is the cell.
//!
//! At the compound the escape phase opens the compound gate (the breach target the pack names in
//! m_sCompoundGateTargetId) and holds the break window on it: the end of the phase locks it again
//! (LF_PrisonBreak.Close resets the window door). A PRISON-tier prisoner who stands outside every placed
//! zone while the window is open has walked out: the escaped status, the "Escaped custody" report and
//! the event's walked-out list, exactly as a cell prisoner walking out of the open door
//! (LF_Jail.NoteEscape asks NoteWalkOut). With no gate named the zone line is the wall and the window
//! still opens.
//!
//! The extraction is the compound's own: the points named in m_aCompoundExtractPointIds. A cell break
//! never picks them; a compound break picks only them, and falls back to the island points (logged)
//! when none of its own is placed. Everything after the walk-out (the extraction hold, the retake, the
//! bar, the officers' pay, the summary notice) is the event's and matches the cell's.
//!
//! A cell door forced in a compound break's prep makes it a cell break: the door the crew opened wins.
//!
//! Server only. The site is saved with the break (section "prisonbreak_event" v2): a resume puts it back
//! before the phase replays (RestoreSaved), so a compound break resumed in its escape phase opens the
//! gate and holds the window again. A save from before v2 resumes as a cell break.
class LF_PrisonBreakCompound
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakRules.FEATURE
	static const string SITE_CELL = "cell";
	static const string SITE_COMPOUND = "compound";
	//! The window door when no gate is named: the zone line is the wall.
	static const string ZONE_WINDOW = "prison-compound-zone";

	//! The running break's site; "" when no break runs.
	protected static string s_sSite;
	//! A resume restored the site: the resumed prep phase keeps it instead of picking again.
	protected static bool s_bRestored;

	//------------------------------------------------------------------------------------------------
	//! The site of the running break: SITE_COMPOUND or SITE_CELL ("" when no break runs).
	static string Site()
	{
		if (LF_PrisonBreakEvent.Phase() == LF_EPrisonBreakPhase.NONE)
			return "";

		if (s_sSite.IsEmpty())
			return SITE_CELL;

		return s_sSite;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsCompoundBreak()
	{
		return Site() == SITE_COMPOUND;
	}

	//------------------------------------------------------------------------------------------------
	//! The breach target id of the compound gate, "" when the server names none.
	static string GateTargetId()
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!config)
			return "";

		return config.m_sCompoundGateTargetId;
	}

	//------------------------------------------------------------------------------------------------
	//! The site for a break whose counted members are `prisoners`: the compound when a zone is placed and
	//! more of them serve on the PRISON tier than elsewhere, else the cell.
	static string SiteFor(notnull array<string> prisoners)
	{
		if (!LF_PrisonZone.IsPlaced())
			return SITE_CELL;

		int compound = 0;
		foreach (string uid : prisoners)
		{
			if (LF_Custody.GetTier(uid) == LF_ECustodyTier.PRISON)
				compound++;
		}

		if (compound * 2 > prisoners.Count())
			return SITE_COMPOUND;

		return SITE_CELL;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the phase pair: prep picks the site, the escape phase opens the compound gate, the
	//! end of the break forgets the site.
	static void OnPhase(int phase)
	{
		if (!Replication.IsServer())
			return;

		bool restored = s_bRestored;
		s_bRestored = false;
		if (phase == LF_EPrisonBreakPhase.NONE)
		{
			s_sSite = "";
			return;
		}

		if (phase == LF_EPrisonBreakPhase.PREP)
		{
			if (!restored)
				s_sSite = SiteFor(LF_PrisonBreakEvent.Prisoners());

			LF_Debug.Info(FEATURE, string.Format("break by %1 runs at the %2", LF_PrisonBreakEvent.StarterUid(), s_sSite));
			return;
		}

		if (phase == LF_EPrisonBreakPhase.ESCAPE && s_sSite == SITE_COMPOUND)
			OpenGate();
	}

	//------------------------------------------------------------------------------------------------
	//! The compound's escape: the gate opens and the break window holds on it. A cell door the crew
	//! already forced (LF_PrisonBreak.Start, a single-layer jail) makes this a cell break instead.
	protected static void OpenGate()
	{
		string cellDoor = LF_Jail.DoorTargetId();
		if (!cellDoor.IsEmpty() && LF_Breach.IsOpen(cellDoor))
		{
			s_sSite = SITE_CELL;
			LF_Debug.Info(FEATURE, string.Format("the cell door %1 was forced: the break runs at the cell", cellDoor));
			return;
		}

		string gate = GateTargetId();
		string windowDoor = ZONE_WINDOW;
		if (!gate.IsEmpty())
		{
			windowDoor = gate;
			if (LF_Breach.IsLocked(gate) && !LF_Breach.Apply(LF_BreachRecord.Create(gate, true)))
				LF_Debug.Error(FEATURE, string.Format("compound gate %1 is not a placed breach target: the zone line is the wall", gate));
		}

		LF_PrisonBreak.HoldCompoundWindow(windowDoor);
		LF_Debug.Info(FEATURE, string.Format("compound escape: gate %1 open, window on %2", gate, windowDoor));
	}

	//------------------------------------------------------------------------------------------------
	//! The compound rules this prisoner: a zone is placed and they serve on the PRISON tier. The station
	//! cell door, open or not, is never their way out.
	static bool Judges(string playerUid)
	{
		return LF_PrisonZone.IsPlaced() && LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Jail.NoteEscape: a PRISON-tier prisoner outside every zone while the compound's
	//! window is open has walked out (the escaped status, the event's list, "Escaped custody").
	//! \return True when this call set the status.
	static bool NoteWalkOut(string playerUid, vector position, IEntity body, float remaining, int now)
	{
		if (!IsCompoundBreak() || !LF_PrisonBreak.IsWindowOpen(now))
			return false;

		if (!Judges(playerUid) || LF_PrisonZone.Contains(position))
			return false;

		if (!LF_PrisonBreak.OnWalkedOut(playerUid, remaining, now))
			return false;

		LF_PrisonEscape.OnEscaped(playerUid, body);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_PrisonBreakExtract.PickPoint: keeps the points of this break's site. A compound
	//! break keeps the compound's own; a cell break drops them. A compound break with none of its own
	//! placed keeps the island points (logged).
	static void FilterPoints(notnull array<IEntity> places)
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!config || !config.m_aCompoundExtractPointIds || config.m_aCompoundExtractPointIds.IsEmpty())
			return;

		array<IEntity> ownPoints = {};
		foreach (string id : config.m_aCompoundExtractPointIds)
		{
			IEntity ownPoint = LF_Places.Find(LF_PrisonBreakExtract.PLACE_KIND, id);
			if (ownPoint)
				ownPoints.Insert(ownPoint);
		}

		bool compound = IsCompoundBreak();
		array<IEntity> kept = {};
		foreach (IEntity place : places)
		{
			if (!place)
				continue;

			bool own = ownPoints.Contains(place);
			if (own == compound)
				kept.Insert(place);
		}

		if (kept.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("no extraction point of the %1 is placed: the break picks from all %2", Site(), places.Count()));
			return;
		}

		places.Clear();
		foreach (IEntity place : kept)
		{
			places.Insert(place);
		}
	}

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	//! Server, from LF_PrisonBreakEvent.ResumeSaved just before the resumed phase is announced: the
	//! saved site comes back, so that phase change opens the compound gate (escape) and a resumed prep
	//! keeps it. Anything but SITE_COMPOUND ("" from an older save, an unknown value) is the cell.
	static void RestoreSaved(string site)
	{
		s_sSite = SITE_CELL;
		if (site == SITE_COMPOUND)
			s_sSite = SITE_COMPOUND;
		else if (!site.IsEmpty() && site != SITE_CELL)
			LF_Debug.Error(FEATURE, string.Format("saved break site '%1' is unknown: the break resumes at the cell", site));

		s_bRestored = true;
		LF_Debug.Info(FEATURE, string.Format("saved break site restored: the %1", s_sSite));
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_sSite = "";
		s_bRestored = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakCompound's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakCompound_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakCompound";
	}

	override void Apply()
	{
		LF_PrisonBreakCompound.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The compound gate holds the break window.
modded class LF_PrisonBreak
{
	//------------------------------------------------------------------------------------------------
	//! Server, from LF_PrisonBreakCompound: the window holds on `doorId` (the gate, or the zone line);
	//! leaving the escape phase resets it like the cell door.
	static void HoldCompoundWindow(string doorId)
	{
		s_sWindowDoor = doorId;
	}
}
