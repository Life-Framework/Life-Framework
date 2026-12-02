//------------------------------------------------------------------------------------------------
//! Police events on the server bus (docs/architecture/events.md). Fields are plain values: uids and
//! ints, never IEntity or EntityID. Published on the server only, after the state change happened.
//! A new event of this feature is appended to this file, not to a central list.

//! A jail sentence started.
class LF_OnArrested : LF_Event
{
	string m_sPlayerUid;
	int m_iSentenceSeconds;
	int m_iWantedLevel;

	static LF_OnArrested Create(string playerUid, int seconds, int wanted)
	{
		LF_OnArrested e = new LF_OnArrested();
		e.m_sPlayerUid = playerUid;
		e.m_iSentenceSeconds = seconds;
		e.m_iWantedLevel = wanted;
		return e;
	}
}

//! A character's wanted level changed (a crime, a fine, a sentence, an admin, a load). The wanted
//! board's posters read it.
class LF_OnWantedChanged : LF_Event
{
	//! The character key the reports use (#331).
	string m_sPlayerUid;
	int m_iOldLevel;
	int m_iNewLevel;

	static LF_OnWantedChanged Create(string playerUid, int oldLevel, int newLevel)
	{
		LF_OnWantedChanged e = new LF_OnWantedChanged();
		e.m_sPlayerUid = playerUid;
		e.m_iOldLevel = oldLevel;
		e.m_iNewLevel = newLevel;
		return e;
	}
}

//! A crime report was stored for a character (#2516). Published by LF_WantedReports.Add, so it comes
//! after the wanted level rose in the crime paths that raise the level first.
class LF_OnWantedReportFiled : LF_Event
{
	//! The character key the reports use (#331).
	string m_sPlayerUid;
	int m_iSequence;
	//! The report's place text (a sign title key or "grid X-Z"), never a coordinate.
	string m_sPlace;
	//! Where the crime was filed (#2578), when the report knows it: a place text that is only a map
	//! label has no point to mark otherwise. A runtime value, never a coded coordinate.
	vector m_vPosition;
	bool m_bHasPosition;

	static LF_OnWantedReportFiled Create(string playerUid, int sequence, string place, bool hasPosition = false, vector position = vector.Zero)
	{
		LF_OnWantedReportFiled e = new LF_OnWantedReportFiled();
		e.m_sPlayerUid = playerUid;
		e.m_iSequence = sequence;
		e.m_sPlace = place;
		e.m_bHasPosition = hasPosition;
		e.m_vPosition = position;
		return e;
	}
}

//! A suspect's open reports were marked identified: their name goes on the posters.
class LF_OnSuspectIdentified : LF_Event
{
	string m_sPlayerUid;
	//! How: "id check", "caught in the act", ...
	string m_sHow;
	int m_iReports;

	static LF_OnSuspectIdentified Create(string playerUid, string how, int reports)
	{
		LF_OnSuspectIdentified e = new LF_OnSuspectIdentified();
		e.m_sPlayerUid = playerUid;
		e.m_sHow = how;
		e.m_iReports = reports;
		return e;
	}
}

//! A player left while cuffed, escorted, downed, wanted or jailed (#691): what they were and what
//! the disconnect rules did. The incident log records it as kind "logout".
class LF_OnFlaggedLogout : LF_Event
{
	string m_sPlayerUid;
	//! LF_DisconnectState.Describe: "cuffed,wanted2".
	string m_sState;
	//! LF_DisconnectDecision.Describe: "jail min=300s, wanted+1, warrant kept".
	string m_sOutcome;
	vector m_vPosition;
	//! Sentence seconds or fine taken; 0 otherwise.
	int m_iAmount;

	static LF_OnFlaggedLogout Create(string playerUid, string state, string outcome, vector position, int amount)
	{
		LF_OnFlaggedLogout e = new LF_OnFlaggedLogout();
		e.m_sPlayerUid = playerUid;
		e.m_sState = state;
		e.m_sOutcome = outcome;
		e.m_vPosition = position;
		e.m_iAmount = amount;
		return e;
	}
}

//! An officer wrote a fine ticket to a player (#2478). Police calls complete on it at the site.
class LF_OnFineIssued : LF_Event
{
	string m_sOfficerUid;
	//! The fined player's character key.
	string m_sHolderUid;
	//! Where the officer stood when the ticket was written.
	vector m_vOfficerPosition;
	int m_iTicketNumber;
	int m_iAmount;

	static LF_OnFineIssued Create(string officerUid, string holderUid, vector officerPosition, int ticketNumber, int amount)
	{
		LF_OnFineIssued e = new LF_OnFineIssued();
		e.m_sOfficerUid = officerUid;
		e.m_sHolderUid = holderUid;
		e.m_vOfficerPosition = officerPosition;
		e.m_iTicketNumber = ticketNumber;
		e.m_iAmount = amount;
		return e;
	}
}

//! The prison break event changed phase (#5308): prep, escape, extraction, outcome, and NONE when it
//! finished. One per change, after the change (LF_PrisonBreakEvent).
class LF_OnPrisonBreakPhase : LF_Event
{
	//! LF_EPrisonBreakPhase values.
	int m_iOldPhase;
	int m_iPhase;
	//! Unix second the new phase ends, 0 for NONE.
	int m_iEndsAt;
	string m_sStarterUid;
	//! Why it finished ("over", ...), empty on any other change.
	string m_sReason;

	static LF_OnPrisonBreakPhase Create(int oldPhase, int phase, int endsAt, string starterUid, string reason)
	{
		LF_OnPrisonBreakPhase e = new LF_OnPrisonBreakPhase();
		e.m_iOldPhase = oldPhase;
		e.m_iPhase = phase;
		e.m_iEndsAt = endsAt;
		e.m_sStarterUid = starterUid;
		e.m_sReason = reason;
		return e;
	}
}

//! The prison break picked its extraction point (#5317, BB-6): the map marks it for the crew and the
//! escapees. Server bus event, once per break at the start of the escape phase.
class LF_OnPrisonBreakExtractPicked : LF_Event
{
	string m_sPointId;
	vector m_vPosition;
	//! Unix second the driver is at the point.
	int m_iDriverAt;

	static LF_OnPrisonBreakExtractPicked Create(string pointId, vector position, int driverAt)
	{
		LF_OnPrisonBreakExtractPicked e = new LF_OnPrisonBreakExtractPicked();
		e.m_sPointId = pointId;
		e.m_vPosition = position;
		e.m_iDriverAt = driverAt;
		return e;
	}
}

//! A prison break was settled (#5245, the Courier's break column): how many walked out and how many
//! were taken back inside. Counts only, never who. Published once per break by LF_PrisonBreakOutcome.Settle.
class LF_OnPrisonBreakSettled : LF_Event
{
	//! Escapees who got away, including any still out when the break ended.
	int m_iAway;
	//! Escapees taken back inside.
	int m_iBack;

	static LF_OnPrisonBreakSettled Create(int away, int back)
	{
		LF_OnPrisonBreakSettled e = new LF_OnPrisonBreakSettled();
		e.m_iAway = away;
		e.m_iBack = back;
		return e;
	}
}

//! A vehicle stop search found contraband (#5245): units found and the class listing the officer's toast
//! reads ("2 tobacco, 1 alcohol"). No car, driver or place: the Courier prints the goods only.
class LF_OnContrabandFound : LF_Event
{
	int m_iUnits;
	string m_sListing;

	static LF_OnContrabandFound Create(int units, string listing)
	{
		LF_OnContrabandFound e = new LF_OnContrabandFound();
		e.m_iUnits = units;
		e.m_sListing = listing;
		return e;
	}
}

//! A prisoner was transferred to the Correctional Center (LF_Custody.StartTransfer, the van run or a load
//! that completes one). The Courier's prison column counts these (#5741): no prisoner, no officer, no
//! sentence, because the page prints a head count and nothing else.
class LF_OnPrisonTransferred : LF_Event
{
	static LF_OnPrisonTransferred Create()
	{
		return new LF_OnPrisonTransferred();
	}
}
