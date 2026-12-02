//------------------------------------------------------------------------------------------------
//! The prison zone (#5655, DT-3 of #5644; decisions D5 and D9 of the 0.5.0 plan). The core knows a
//! `Prison` place kind and nothing else about the compound: the name "Everon Correctional Center" is a
//! pack string, and no coordinate lives in script. A placed LF_PrisonZoneComponent registers its owner
//! with LF_Places (kind PLACE_KIND), keeps its circle here, and draws it on the map as a gated area,
//! which the map labels `Restricted` (LF-Map_AreaGated).
//!
//! The rule: a serving prisoner on the PRISON custody tier who stands outside every placed zone, with no break window open, has
//! escaped. They get the escaped status of the break (LF_PrisonBreak) and the "Escaped custody" report
//! (LF_PrisonEscape.OnEscaped), so the sampler of LF_PrisonBreakTrack marks them for on-duty officers and
//! "Take back to cell" returns them, exactly as for a break escapee. A prisoner inside the zone is fine, a
//! released player is not a prisoner, and a break window keeps its own rule (LF_Jail.NoteEscape). With no
//! zone placed (a map with no prison compound) the rule does nothing and the cell volume stays the line.
//!
//! The verdict is asked from LF_Jail.NoteEscape on the server tick. Session state only: the escaped
//! status is the "prisonbreak" save section, the zone comes back with the placed component.
//------------------------------------------------------------------------------------------------
enum LF_EPrisonZoneVerdict
{
	NOT_APPLICABLE,	//!< No zone, a break window open, not serving, or not on the PRISON tier: the old rule decides.
	INSIDE,	//!< Inside a zone: fine, nothing reported.
	ESCAPED_NEW,	//!< Outside every zone just now: the escaped status was set and the escape reported.
	ESCAPED_ALREADY	//!< Outside and already flagged: nothing more to report.
}

//------------------------------------------------------------------------------------------------
class LF_PrisonZone
{
	static const string FEATURE = "PrisonZone";
	static const string PLACE_KIND = "prison";

	//! Zone id to its centre and its flat radius in metres.
	protected static ref map<string, vector> s_mCentres;
	protected static ref map<string, float> s_mRadii;
	//! Uids this rule flagged, so the sampler can mark them outside a break. Read through IsEscaped.
	protected static ref array<string> s_aFlagged;

	//------------------------------------------------------------------------------------------------
	//! A placed component adds its circle. The same id again replaces it.
	//! \return false for an empty id or a radius that is not positive.
	static bool AddZone(string id, vector centre, float radius)
	{
		if (id.IsEmpty() || radius <= 0)
		{
			LF_Debug.Error(FEATURE, string.Format("zone refused: id '%1' radius %2", id, radius));
			return false;
		}

		if (!s_mCentres)
		{
			s_mCentres = new map<string, vector>();
			s_mRadii = new map<string, float>();
		}

		s_mCentres.Set(id, centre);
		s_mRadii.Set(id, radius);
		LF_Debug.Log(FEATURE, string.Format("zone '%1' placed radius %2", id, radius));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The component left the world.
	static void RemoveZone(string id)
	{
		if (!s_mCentres || !s_mCentres.Contains(id))
			return;

		s_mCentres.Remove(id);
		s_mRadii.Remove(id);
	}

	//------------------------------------------------------------------------------------------------
	//! A zone is placed on this map.
	static bool IsPlaced()
	{
		return s_mCentres && !s_mCentres.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! Where a prisoner on the Correctional Center term spawns (#5658): the origin of the zone the
	//! pack placed, which stands inside its own circle. With several zones, the first id in order.
	//! \return False when no zone is placed.
	static bool ArrivalPoint(out vector point)
	{
		if (!IsPlaced())
			return false;

		string first;
		foreach (string id, vector centre : s_mCentres)
		{
			if (first.IsEmpty() || id.Compare(first) < 0)
			{
				first = id;
				point = centre;
			}
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Flat (XZ) test against every placed zone. False when none is placed.
	static bool Contains(vector position)
	{
		if (!s_mCentres)
			return false;

		foreach (string id, vector centre : s_mCentres)
		{
			float dx = position[0] - centre[0];
			float dz = position[2] - centre[2];
			if (Math.Sqrt(dx * dx + dz * dz) <= s_mRadii.Get(id))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Jail.NoteEscape: where does this serving prisoner stand against the zone?
	//! A break window open at `now`, or a prisoner not on the PRISON custody tier, keeps the old rule
	//! (NOT_APPLICABLE). Outside every zone the prisoner is flagged escaped once (ESCAPED_NEW) and reported
	//! as "Escaped custody"; asked again they read ESCAPED_ALREADY.
	static LF_EPrisonZoneVerdict Judge(string playerUid, vector position, IEntity body, float remaining, int now)
	{
		if (playerUid.IsEmpty() || !IsPlaced() || !LF_Jail.IsServing(playerUid) || LF_PrisonBreak.IsWindowOpen(now))
			return LF_EPrisonZoneVerdict.NOT_APPLICABLE;

		// Only the PRISON tier serves inside the zone. A CELL or TRANSFER_PENDING prisoner stands in the
		// station cell, outside every zone; the cell volume stays their line (#5814).
		if (LF_Custody.GetTier(playerUid) != LF_ECustodyTier.PRISON)
			return LF_EPrisonZoneVerdict.NOT_APPLICABLE;

		if (Contains(position))
			return LF_EPrisonZoneVerdict.INSIDE;

		if (!LF_PrisonBreak.OnLeftZone(playerUid, remaining))
			return LF_EPrisonZoneVerdict.ESCAPED_ALREADY;

		if (!s_aFlagged)
			s_aFlagged = new array<string>();

		if (s_aFlagged.Find(playerUid) == -1)
			s_aFlagged.Insert(playerUid);

		LF_Debug.Warn(FEATURE, string.Format("%1 left the prison zone outside a break remaining=%2: escapee", playerUid, remaining));
		LF_PrisonEscape.OnEscaped(playerUid, body);
		return LF_EPrisonZoneVerdict.ESCAPED_NEW;
	}

	//------------------------------------------------------------------------------------------------
	//! Someone this rule flagged is still an escapee, so the sampler marks them outside a break phase.
	static bool HasEscapees()
	{
		if (!s_aFlagged)
			return false;

		foreach (string uid : s_aFlagged)
		{
			if (LF_PrisonBreak.IsEscaped(uid))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mCentres = null;
		s_mRadii = null;
		s_aFlagged = null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonZone's statics (LF_StaticReset finds it by reflection).
class LF_PrisonZone_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonZone";
	}

	override void Apply()
	{
		LF_PrisonZone.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The escaped status set by leaving the zone (the status lives in LF_PrisonBreak).
modded class LF_PrisonBreak
{
	//------------------------------------------------------------------------------------------------
	//! Server, from LF_PrisonZone: sets the escaped status and keeps the seconds left.
	//! \return True when this call set it; false when the prisoner already had it.
	static bool OnLeftZone(string playerUid, float remaining)
	{
		if (playerUid.IsEmpty() || Escaped().Contains(playerUid))
			return false;

		Escaped().Set(playerUid, remaining);
		return true;
	}
}
