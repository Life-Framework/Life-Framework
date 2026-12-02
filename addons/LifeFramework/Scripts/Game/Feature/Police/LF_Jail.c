// Ported from LNGCLifeRP_Public (MIT), author LNGCGenetic.
// Copyright (c) 2026 LNGCGenetic
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//------------------------------------------------------------------------------------------------
//! Jail sentence. An on-duty officer arrests a wanted player at the placed cell.
//! Sentence length is config, scaled by wanted level. The door is the shared
//! breach target: a locked door returns a prisoner who leaves the volume, and an
//! open door does not. Leaving does not clear the sentence. Expiry reduces wanted
//! by the configured amount. Early release is refused.
//!
//! ONLINE TIME. The sentence counts down only while the prisoner is connected (Tick reads the
//! connected players). An offline prisoner keeps the remaining time they had at logoff, unless the
//! owner turns on disconnect.jailClockOffline (#691). Logging out cuffed starts a sentence
//! (ImprisonOnReturn, LF_DisconnectRules).
//!
//! IN THE WORLD. Sentencing hands the prisoner a sentence slip (LF_JailSlip) and the slip shows
//! the online minutes left. Release opens the cell door (the vanilla door motion and its sound),
//! places the prisoner outside the cell, stamps the slip, and then shows a short toast. A
//! prisoner seated in a vehicle is dismounted straight to the target; the vehicle stays put.
//!
//! PERSISTENCE. Export copies the remaining seconds. Apply writes them back.
//! The key is the player uid, never an EntityID. ExportAll / ApplyAll are the
//! "jail" payload of LF_PersistenceComponentSerializer (save version 5+), so a
//! sentence survives a server restart.
//------------------------------------------------------------------------------------------------
class LF_JailRecord : Managed
{
	static const int VERSION = 1;

	string m_sPlayerUid;
	float m_fRemaining;
	bool m_bServing;

	//------------------------------------------------------------------------------------------------
	static LF_JailRecord Create(string playerUid, float remaining, bool serving)
	{
		LF_JailRecord record();
		record.m_sPlayerUid = playerUid;
		record.m_fRemaining = remaining;
		record.m_bServing = serving;
		return record;
	}

	//------------------------------------------------------------------------------------------------
	bool IsValidFor(string playerUid)
	{
		if (m_sPlayerUid.IsEmpty() || playerUid.IsEmpty())
			return false;

		return m_sPlayerUid == playerUid;
	}
}

//------------------------------------------------------------------------------------------------
class LF_JailSentence : Managed
{
	string m_sPlayerUid;
	float m_fRemaining;
	bool m_bServing;

	//! Session-only: never saved. The body moved to the cell, for a body with no player (a test
	//! stand-in). A connected player is always resolved through their uid.
	EntityID m_BodyId = EntityID.INVALID;
	bool m_bPaused;
	int m_iReleases;
	//! Session-only: set when the prisoner walked out through an open door, so the escape is
	//! reported once. Cleared when they are back inside the volume.
	bool m_bEscaped;
}

//------------------------------------------------------------------------------------------------
//! How a body is moved to the cell or the release point.
enum LF_EJailMove
{
	DIRECT,
	TELEPORT_PLAYER,
	DISMOUNT
}

//------------------------------------------------------------------------------------------------
//! Pure move rule, for LOGIC tests. A seated body is always dismounted: TeleportPlayer moves
//! the vehicle of a seated player ("When in a vehicle, teleport the vehicle instead",
//! Scripts/Game/Global/Functions.c), and a server SetOrigin leaves the body in the seat.
class LF_JailMoveRules
{
	static LF_EJailMove Pick(bool seated, bool isPlayer)
	{
		if (seated)
			return LF_EJailMove.DISMOUNT;

		if (isPlayer)
			return LF_EJailMove.TELEPORT_PLAYER;

		return LF_EJailMove.DIRECT;
	}
}

//------------------------------------------------------------------------------------------------
class LF_Jail
{
	static const ResourceName DOOR_PREFAB = "{B597177F09247CE9}Prefabs/Structures/BuildingParts/Doors/Door_PrisonCell_E_A_Left_INT_ST_B.et";
	//! The system id (LF_Systems, #960). Off on a map with no cell (#1047): no arrest, no confinement.
	static const string SYSTEM = "Jail";
	//! LF_Places kind and id of the placed cell (LF_JailCellComponent; one per world).
	static const string PLACE_KIND = "JailCell";
	static const string PLACE_ID = "cell";

	static const int RELEASE_DOOR_OPEN_MS = 5000;
	// lf-fixed: UI sequencing delay (let the engine settle before the next step), not a balance value
	static const int RELEASE_TOAST_DELAY_MS = 1500;
	// lf-fixed: retry bound or retry delay of an engine-readiness wait, not a balance value
	static const int DISMOUNT_RETRY_MS = 250;
	// lf-fixed: retry bound or retry delay of an engine-readiness wait, not a balance value
	static const int DISMOUNT_MAX_TRIES = 20;
	//! Metres past the cell zone a body still counts as in the cell when the cells are blown.
	static const float FREE_MARGIN_M = 2.0; // lf-fixed: the blast reaches a prisoner at the bars

	protected static ref map<string, ref LF_JailSentence> s_mSentences;
	protected static bool s_bCellPlaced;
	protected static vector s_vCellOrigin;
	protected static vector s_vReleaseOffset;
	protected static int s_iDoorOpenings;
	protected static string s_sDoorId;
	//! The jail's outer door (LF_JailBreak layer 1), "" when the jail has only the cell door.
	protected static string s_sOuterDoorId;
	protected static int s_iSecondsPerWanted;
	protected static int s_iMaxSeconds;
	protected static int s_iWantedReduction;
	protected static float s_fZoneRadius;
	//! How many "Sentence served" toasts a release queued this session (tests read it).
	protected static int s_iReleaseToasts;

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_JailSentence> Sentences()
	{
		if (!s_mSentences)
			s_mSentences = new map<string, ref LF_JailSentence>();

		return s_mSentences;
	}

	//------------------------------------------------------------------------------------------------
	static void Configure(int secondsPerWanted, int maxSeconds, int wantedReduction, float zoneRadius)
	{
		if (secondsPerWanted < 0)
		{
			LF_Debug.Error("Jail", "configure clamped: negative seconds per wanted");
			secondsPerWanted = 0;
		}

		if (maxSeconds < 0)
		{
			LF_Debug.Error("Jail", "configure clamped: negative max seconds");
			maxSeconds = 0;
		}

		if (wantedReduction < 0)
		{
			LF_Debug.Error("Jail", "configure clamped: negative wanted reduction");
			wantedReduction = 0;
		}

		if (zoneRadius < 0)
		{
			LF_Debug.Error("Jail", "configure clamped: negative zone radius");
			zoneRadius = 0;
		}

		s_iSecondsPerWanted = secondsPerWanted;
		s_iMaxSeconds = maxSeconds;
		s_iWantedReduction = wantedReduction;
		s_fZoneRadius = zoneRadius;
		LF_Debug.Log("Jail", string.Format("configured per=%1 max=%2 reduction=%3 radius=%4", secondsPerWanted, maxSeconds, wantedReduction, zoneRadius));
	}

	//------------------------------------------------------------------------------------------------
	static void SetCellOrigin(vector origin)
	{
		s_vCellOrigin = origin;
		s_bCellPlaced = true;
		LF_Debug.Log("Jail", string.Format("cell placed at %1 %2 %3", origin[0], origin[1], origin[2]));
	}

	//------------------------------------------------------------------------------------------------
	//! Where a released prisoner stands, relative to the cell origin in world axes. Zero keeps
	//! them on the cell origin.
	static void SetReleaseOffset(vector worldOffset)
	{
		s_vReleaseOffset = worldOffset;
		LF_Debug.Log("Jail", string.Format("release offset %1 %2 %3", worldOffset[0], worldOffset[1], worldOffset[2]));
	}

	//------------------------------------------------------------------------------------------------
	static vector GetReleasePoint()
	{
		return s_vCellOrigin + s_vReleaseOffset;
	}

	//------------------------------------------------------------------------------------------------
	//! The release point moved onto the floor under it (a building floor or the terrain, characters
	//! seen through). With no world or no floor found the point is returned unchanged.
	static vector GroundedReleasePoint()
	{
		vector point = GetReleasePoint();
		if (!GetGame() || !GetGame().GetWorld())
			return point;

		BaseWorld world = GetGame().GetWorld();
		float top = point[1] + 1.5;
		float bottom = point[1] - 3;
		array<IEntity> exclude = {};
		for (int i = 0; i < 4; i++)
		{
			TraceParam trace = new TraceParam();
			trace.Start = Vector(point[0], top, point[2]);
			trace.End = Vector(point[0], bottom, point[2]);
			trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			trace.LayerMask = EPhysicsLayerPresets.Projectile;
			trace.ExcludeArray = exclude;
			float fraction = world.TraceMove(trace, null);
			if (fraction >= 1)
				break;

			IEntity hit = trace.TraceEnt;
			if (!ChimeraCharacter.Cast(hit))
				return Vector(point[0], top - fraction * (top - bottom), point[2]);

			exclude.Insert(hit);
		}

		LF_Debug.Warn("Jail", string.Format("no floor under the release point %1; it is used as placed", point));
		return point;
	}

	//------------------------------------------------------------------------------------------------
	//! The jail's outer door (the first jailbreak layer). Empty clears it: the cell door alone.
	static void SetOuterDoorTarget(string doorId)
	{
		s_sOuterDoorId = doorId;
		if (!doorId.IsEmpty())
			LF_Debug.Log("Jail", string.Format("outer door target %1", doorId));
	}

	//------------------------------------------------------------------------------------------------
	static string OuterDoorTargetId()
	{
		return s_sOuterDoorId;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOuterDoorTarget(string targetId)
	{
		return !targetId.IsEmpty() && targetId == s_sOuterDoorId;
	}

	//------------------------------------------------------------------------------------------------
	//! The cells were blown (LF_JailBreak): every prisoner in custody whose body stands in the cell
	//! (the zone plus FREE_MARGIN_M) is freed where they stand. The sentence ends with no release
	//! move, no door motion and no wanted reduction; the slip is stamped. An offline prisoner (no
	//! body) is not in the cell and serves on.
	//! \param[out] outUids Uids freed. \param[out] outBodies Their bodies, same order.
	static void FreeInside(notnull array<string> outUids, notnull array<IEntity> outBodies)
	{
		array<string> ids = {};
		foreach (string uid, LF_JailSentence sentence : Sentences())
		{
			if (IsInCustody(uid))
				ids.Insert(uid);
		}

		foreach (string uid : ids)
		{
			IEntity body = FindBody(uid);
			if (!body || vector.Distance(body.GetOrigin(), s_vCellOrigin) > s_fZoneRadius + FREE_MARGIN_M)
				continue;

			LF_JailSentence freed = Sentences().Get(uid);
			freed.m_bServing = false;
			freed.m_fRemaining = 0;
			freed.m_bEscaped = false;
			LF_Commissary.OnReleased(uid); // #5664: a jailbreak ends the sentence without Complete
			LF_PrisonPhone.OnReleased(uid); // #5665: the next stay gets its call back
			LF_JailSlipComponent slip = LF_JailSlip.FindFor(body, uid);
			if (slip && slip.GetHolderUid() == uid)
				slip.Stamp();

			outUids.Insert(uid);
			outBodies.Insert(body);
			LF_Debug.Warn("Jail", string.Format("%1 freed by a jailbreak: sentence ended in the cell", uid));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Bail is paid (LF_JailBail): the sentence ends the way a served one does (release at the exit
	//! spot, wanted reduced). \return False when the prisoner is not serving.
	static bool EndOnBail(string playerUid)
	{
		if (!IsServing(playerUid))
			return false;

		LF_Debug.Info("Jail", string.Format("%1 released on bail remaining=%2", playerUid, GetRemaining(playerUid)));
		// LF_JailBail's own toast says the bail was paid and they are free; "Sentence served" would contradict it.
		Complete(playerUid, false);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void SetDoorTarget(string doorId)
	{
		if (doorId.IsEmpty())
		{
			LF_Debug.Error("Jail", "door target refused: empty id");
			return;
		}

		s_sDoorId = doorId;
		LF_Debug.Log("Jail", string.Format("door target %1", doorId));
	}

	//------------------------------------------------------------------------------------------------
	//! The breach target id of the jail door, "" when none is set.
	static string DoorTargetId()
	{
		return s_sDoorId;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDoorTarget(string targetId)
	{
		return !targetId.IsEmpty() && targetId == s_sDoorId;
	}

	//------------------------------------------------------------------------------------------------
	//! Points the sentence back at the placed cell (the entity carrying LF_JailCellComponent)
	//! and the jail door that cell names. Tests call this after a reset.
	static void SyncPlacedCell()
	{
		if (!LF_JailCellComponent.ReapplyPlaced())
			LF_Debug.Error("Jail", "placed cell missing: no entity carries LF_JailCellComponent");
	}

	//------------------------------------------------------------------------------------------------
	//! Drops sentences, the cell, the door, and the sentence config. Called on game-mode start/end
	//! (LF_StaticReset) so a world reload does not inherit the previous world's jail.
	static void ResetStatics()
	{
		s_mSentences = null;
		s_bCellPlaced = false;
		s_vCellOrigin = "0 0 0";
		s_vReleaseOffset = "0 0 0";
		s_iDoorOpenings = 0;
		s_sDoorId = "";
		s_sOuterDoorId = "";
		s_iSecondsPerWanted = 0;
		s_iMaxSeconds = 0;
		s_iWantedReduction = 0;
		s_fZoneRadius = 0;
		s_iReleaseToasts = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! How many "Sentence served" toasts releases have queued since the statics were reset.
	static int ReleaseToastsQueued()
	{
		return s_iReleaseToasts;
	}

	//------------------------------------------------------------------------------------------------
	static bool HasCell()
	{
		return s_bCellPlaced;
	}

	//------------------------------------------------------------------------------------------------
	static vector GetCellOrigin()
	{
		return s_vCellOrigin;
	}

	//------------------------------------------------------------------------------------------------
	static int SentenceSeconds(int wantedLevel)
	{
		return LF_PoliceUtils.SentenceSeconds(wantedLevel, s_iSecondsPerWanted, s_iMaxSeconds);
	}

	//------------------------------------------------------------------------------------------------
	static int GetWantedReduction()
	{
		if (s_iWantedReduction < 0)
			return 0;

		return s_iWantedReduction;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a sentence for a wanted prisoner and moves standIn (or their connected
	//! body) to the placed cell. A zero-length config releases in the same call.
	//! `percent` is the booking option (LF_JailBooking.Scaled): 100 the full sentence, less a reduced one.
	//! \return False when the officer is not on duty, the prisoner is clean, the cell
	//! is missing, or the prisoner is already serving.
	static bool Arrest(string officerUid, string prisonerUid, IEntity standIn, int percent = 100)
	{
		if (officerUid.IsEmpty() || prisonerUid.IsEmpty())
		{
			LF_Debug.Error("Jail", "arrest refused: officer or prisoner uid is empty");
			return false;
		}

		if (LF_Systems.Refuses(SYSTEM, "arrest of " + prisonerUid))
			return false;

		if (!s_bCellPlaced)
		{
			LF_Debug.Error("Jail", "arrest refused: no cell is placed");
			return false;
		}

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
		{
			LF_Debug.Error("Jail", "arrest refused: no account manager");
			return false;
		}

		// An officer never jails themself: every arrest path (action, menu, escort) meets here.
		if (officerUid == prisonerUid)
		{
			LF_Debug.Warn("Jail", string.Format("arrest refused: %1 cannot arrest themself", officerUid));
			return false;
		}

		LF_PlayerAccount officer = accounts.GetAccount(officerUid);
		if (!LF_PoliceUtils.IsOnDutyOfficer(officer))
		{
			LF_Debug.Log("Jail", string.Format("arrest refused: %1 is not an on-duty officer", officerUid));
			return false;
		}

		// One server gate for every arrest path (action, menu, escort to the cell).
		if (!LF_PoliceRanks.CanArrestRank(officer.GetPoliceRank()))
		{
			LF_Debug.Warn("Jail", string.Format("arrest refused: rank %1 is below the arrest rank %2", officer.GetPoliceRank(), LF_PoliceConfig.ArrestMinRank()));
			return false;
		}

		LF_PlayerAccount prisoner = accounts.GetAccount(prisonerUid);
		if (!prisoner)
		{
			LF_Debug.Error("Jail", string.Format("arrest refused: no account for %1", prisonerUid));
			return false;
		}

		// An escapee (#3422) is still serving but out on the run: the arrest puts them back in the cell.
		bool escapee = LF_PrisonBreak.IsEscaped(prisonerUid);
		if (prisoner.GetWantedLevel() <= 0 && !escapee)
		{
			LF_Debug.Log("Jail", string.Format("arrest refused: %1 is not wanted", prisonerUid));
			return false;
		}

		if (IsServing(prisonerUid) && !escapee)
		{
			LF_Debug.Log("Jail", string.Format("arrest refused: %1 is already serving", prisonerUid));
			return false;
		}

		if (escapee)
		{
			if (!Recapture(prisonerUid, LF_PrisonEscape.TermSeconds(), standIn))
				return false;

			LF_Restraint.OnJailed(prisonerUid, officerUid, standIn);
			return true;
		}

		int fullSeconds = LF_CrimeCatalog.SentenceFor(prisonerUid, SentenceSeconds(prisoner.GetWantedLevel()));
		if (!Imprison(prisonerUid, LF_JailBooking.Scaled(fullSeconds, percent), prisoner.GetWantedLevel(), standIn))
			return false;

		// The cuffs come off in the cell and go back to the arresting officer.
		LF_Restraint.OnJailed(prisonerUid, officerUid, standIn);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a sentence of `seconds` and moves standIn (or the prisoner's connected body) to the
	//! placed cell. Arrest checks who may do this and for how long; the playtest board
	//! (LF_DebugJailMe) calls it directly. Returns false when no cell is placed, the uid is empty
	//! or the prisoner is already serving.
	static bool Imprison(string prisonerUid, int seconds, int wantedLevel, IEntity standIn)
	{
		if (prisonerUid.IsEmpty() || !s_bCellPlaced || IsServing(prisonerUid))
		{
			LF_Debug.Log("Jail", string.Format("imprison refused: uid=%1 cell=%2", prisonerUid, s_bCellPlaced));
			return false;
		}

		LF_JailSentence sentence = new LF_JailSentence();
		sentence.m_sPlayerUid = prisonerUid;
		sentence.m_fRemaining = seconds;
		sentence.m_bServing = false;
		if (seconds > 0)
			sentence.m_bServing = true;
		Sentences().Set(prisonerUid, sentence);
		// The escort ends at the cell door, whichever path made the arrest. A hold left active
		// outlives the sentence and turns the freed player's next logout into a custody escape.
		LF_JailEscort.Drop(prisonerUid);
		IEntity body = MoveToCell(prisonerUid, standIn);
		if (body)
			sentence.m_BodyId = body.GetID();

		LF_Debug.Log("Jail", string.Format("sentence started %1 seconds=%2 wanted=%3", prisonerUid, seconds, wantedLevel));
		LF_EventBus.Publish(LF_OnArrested.Create(prisonerUid, seconds, wantedLevel));
		if (seconds > 0)
		{
			// Prison clothes first (#5331): the slip goes into the outfit's pocket.
			if (body)
				LF_PrisonProperty.Book(prisonerUid, body);

			HandSlip(prisonerUid, body);
		}

		if (seconds <= 0)
		{
			LF_Debug.Log("Jail", string.Format("zero-duration release %1", prisonerUid));
			Complete(prisonerUid);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Serving and held: a sentence with time left whose prisoner is not out on the run after a break.
	//! The escort checks this instead of IsServing, so an escapee can be walked back to the cell.
	static bool IsInCustody(string playerUid)
	{
		return IsServing(playerUid) && !LF_PrisonBreak.IsEscaped(playerUid);
	}

	//------------------------------------------------------------------------------------------------
	//! An escapee is caught (#3422): the rest of the sentence plus `extraSeconds`, the escaped status
	//! cleared, the body back in the cell and the slip refreshed. Arrest checks who may do this.
	//! Returns false when the prisoner has no running sentence.
	static bool Recapture(string prisonerUid, int extraSeconds, IEntity standIn)
	{
		LF_JailSentence sentence = Sentences().Get(prisonerUid);
		if (!sentence || !sentence.m_bServing)
		{
			LF_Debug.Log("Jail", string.Format("recapture refused: %1 has no running sentence", prisonerUid));
			return false;
		}

		if (extraSeconds < 0)
			extraSeconds = 0;

		sentence.m_fRemaining = sentence.m_fRemaining + extraSeconds;
		sentence.m_bEscaped = false;
		LF_PrisonBreak.ClearEscaped(prisonerUid);
		LF_JailEscort.Drop(prisonerUid);
		IEntity body = MoveToCell(prisonerUid, standIn);
		if (body)
			sentence.m_BodyId = body.GetID();

		RefreshSlip(prisonerUid);
		LF_Debug.Warn("Jail", string.Format("%1 recaptured: back in the cell remaining=%2 (escape term %3)", prisonerUid, sentence.m_fRemaining, extraSeconds));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Always refuses while a sentence still has time left.
	static bool ReleaseEarly(string playerUid)
	{
		if (!IsServing(playerUid))
		{
			LF_Debug.Log("Jail", string.Format("early release refused: %1 is not serving", playerUid));
			return false;
		}

		LF_Debug.Log("Jail", string.Format("early release refused: %1 has time left", playerUid));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves a running sentence forward. At zero, wanted drops and the prisoner is free.
	//! \return Remaining seconds after the step. Zero when the sentence is over.
	static float Advance(string playerUid, float elapsedSeconds)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence || !sentence.m_bServing)
			return 0;

		if (elapsedSeconds < 0)
			elapsedSeconds = 0;

		sentence.m_fRemaining = sentence.m_fRemaining - elapsedSeconds;
		if (sentence.m_fRemaining <= 0)
		{
			sentence.m_fRemaining = 0;
			Complete(playerUid);
			return 0;
		}

		return sentence.m_fRemaining;
	}

	//------------------------------------------------------------------------------------------------
	//! Jail work (#127): takes seconds off a serving prisoner's remaining time and refreshes their
	//! slip. At zero the sentence ends like any other (Advance). The caller owns the rules.
	//! \return Remaining seconds after the credit. Zero when not serving or the sentence is over.
	static float Credit(string playerUid, float seconds)
	{
		if (!IsServing(playerUid))
			return 0;

		float left = Advance(playerUid, seconds);
		if (left > 0)
			RefreshSlip(playerUid);

		return left;
	}

	//------------------------------------------------------------------------------------------------
	static float GetRemaining(string playerUid)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence || !sentence.m_bServing)
			return 0;

		return sentence.m_fRemaining;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsServing(string playerUid)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence)
			return false;

		return sentence.m_bServing && sentence.m_fRemaining > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! True when this prisoner still has time and the jail door is locked.
	static bool Confines(string playerUid)
	{
		if (!IsServing(playerUid))
			return false;

		// On a transfer run (#5657): the van takes them out of the cell.
		if (LF_PrisonTransfer.IsRunning(playerUid))
			return false;

		// At the Correctional Center (#5657): the prison zone is the line, not the station cell.
		if (LF_PrisonZone.IsPlaced() && LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON)
			return false;

		// Out in a break window (#3421): the status keeps them out after the door locks again.
		if (LF_PrisonBreak.IsEscaped(playerUid))
			return false;

		return DoorIsLocked();
	}

	//------------------------------------------------------------------------------------------------
	//! Locked door: a position outside the volume becomes the cell origin.
	//! Open door, or no time left: the position is unchanged. Remaining time is not touched.
	static vector ResolvePosition(string playerUid, vector current)
	{
		if (!Confines(playerUid))
			return current;

		// A map with no cell switched the jail off at game start, with its one line (#1047).
		if (!LF_Systems.IsEnabled(SYSTEM))
			return current;

		if (!s_bCellPlaced)
		{
			LF_Debug.Error("Jail", "confine skipped: no cell is placed");
			return current;
		}

		if (vector.Distance(current, s_vCellOrigin) <= s_fZoneRadius)
			return current;

		LF_Debug.Log("Jail", string.Format("returned %1 to the cell", playerUid));
		return s_vCellOrigin;
	}

	//------------------------------------------------------------------------------------------------
	//! Confine check and sentence clock for placed cells. Only connected prisoners serve time.
	static void Tick(float elapsedSeconds)
	{
		array<string> online = {};
		CollectOnlineUids(online);
		TickOnline(elapsedSeconds, online);
	}

	//------------------------------------------------------------------------------------------------
	//! The sentence clock with the connected uids given. A prisoner not in onlineUids is paused:
	//! the remaining time does not move. Public so a LOGIC test drives both sides.
	static void TickOnline(float elapsedSeconds, notnull array<string> onlineUids)
	{
		array<string> ids = {};
		array<string> offlineIds = {};
		bool clockOffline = LF_DisconnectRules.JailClockOffline();
		foreach (string playerUid, LF_JailSentence sentence : Sentences())
		{
			if (!sentence)
				continue;

			if (!sentence.m_bServing)
				continue;

			// Out on the run after a break (#3421): the clock holds, so the rest is served after a
			// recapture rather than run out (and released at the gate) while they roam.
			if (LF_PrisonBreak.IsEscaped(playerUid))
				continue;

			bool online = onlineUids.Find(playerUid) >= 0;
			// Owner rule (#691): the clock may run while the prisoner is away; only the online one is confined.
			if (!online && clockOffline)
			{
				offlineIds.Insert(playerUid);
				continue;
			}

			if (online == sentence.m_bPaused)
			{
				sentence.m_bPaused = !online;
				if (online)
					LF_Debug.Info("Jail", string.Format("sentence resumed %1 remaining=%2", playerUid, sentence.m_fRemaining));
				else
					LF_Debug.Info("Jail", string.Format("sentence paused %1 (offline) remaining=%2", playerUid, sentence.m_fRemaining));
			}

			if (online)
				ids.Insert(playerUid);
		}

		foreach (string playerUid : offlineIds)
		{
			if (Advance(playerUid, elapsedSeconds) <= 0)
				LF_Debug.Info("Jail", string.Format("sentence served offline %1 (jailClockOffline)", playerUid));
		}

		foreach (string playerUid : ids)
		{
			Advance(playerUid, elapsedSeconds);
			if (!IsServing(playerUid))
				continue;

			PullBack(playerUid);
			CheckEscape(playerUid);
			RefreshSlip(playerUid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The uid of every connected player. A disconnected player is not listed.
	static void CollectOnlineUids(notnull array<string> outUids)
	{
		outUids.Clear();
		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			string uid = LF_Utils.GetPlayerUID(playerId);
			if (!uid.IsEmpty())
				outUids.Insert(uid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Disconnect rules (#691): a player who logs out in custody gets a sentence that starts now and
	//! is served from the rejoin. Nothing is moved and no slip is handed: the leaving body is about to
	//! go, and OnPlayerSpawned puts the rejoined body in the cell with the slip. The sentence is the
	//! jail payload, so it survives a restart. Refused (logged) with no cell, an empty uid, a
	//! sentence already running, or no time.
	static bool ImprisonOnReturn(string prisonerUid, int seconds, int wantedLevel)
	{
		if (prisonerUid.IsEmpty() || !s_bCellPlaced || IsServing(prisonerUid) || seconds <= 0)
		{
			LF_Debug.Warn("Jail", string.Format("sentence on return refused: uid=%1 cell=%2 seconds=%3", prisonerUid, s_bCellPlaced, seconds));
			return false;
		}

		if (LF_Systems.Refuses(SYSTEM, "sentence on return of " + prisonerUid))
			return false;

		LF_JailSentence sentence = new LF_JailSentence();
		sentence.m_sPlayerUid = prisonerUid;
		sentence.m_fRemaining = seconds;
		sentence.m_bServing = true;
		sentence.m_bPaused = true;
		Sentences().Set(prisonerUid, sentence);
		LF_Debug.Info("Jail", string.Format("sentence started on logout %1 seconds=%2 wanted=%3: served from the rejoin", prisonerUid, seconds, wantedLevel));
		LF_EventBus.Publish(LF_OnArrested.Create(prisonerUid, seconds, wantedLevel));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Where a serving prisoner spawns: the station cell, or inside the prison place for one on the
	//! Correctional Center term (#5658: a restart mid-transfer completes the run, and a cell spawn
	//! would put them outside the zone, an escapee). An escapee keeps the station cell until recaptured.
	static vector SpawnTarget(string playerUid)
	{
		vector arrival;
		if (LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON && !LF_PrisonBreak.IsEscaped(playerUid) && LF_PrisonZone.ArrivalPoint(arrival))
			return arrival;

		return s_vCellOrigin;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_SpawnLogic.GetCreationPosition: a serving prisoner's body is created at their
	//! SpawnTarget, not at the spawn point and moved after (#5938). The move in OnPlayerSpawned ran on
	//! the server before the hand-over, so the owning client took the body at the spawn point and its
	//! movement put it back there: a Correctional Center prisoner came back in the town square after a
	//! restart and the zone judged them an escapee.
	//! \return False when the player is not serving, the jail is off, or no cell is placed.
	static bool ResolveSpawn(string playerUid, out vector position)
	{
		if (playerUid.IsEmpty() || !IsServing(playerUid) || !s_bCellPlaced || !LF_Systems.IsEnabled(SYSTEM))
			return false;

		position = SpawnTarget(playerUid);
		LF_Debug.Info("Jail", string.Format("serving prisoner %1 spawns at %2", playerUid, position));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A respawned or rejoined prisoner with time left goes back to the cell with their slip.
	//! Called on every spawn path (LF_SpawnLogic).
	static void OnPlayerSpawned(string playerUid, IEntity body)
	{
		if (playerUid.IsEmpty() || !body)
			return;

		// Freed while away, or out through a break (#5331): their own clothes come back now.
		if (!IsServing(playerUid))
		{
			LF_PrisonProperty.Restore(playerUid, body);
			return;
		}

		if (!LF_Systems.IsEnabled(SYSTEM))
			return;

		if (!s_bCellPlaced)
		{
			LF_Debug.Error("Jail", string.Format("spawned prisoner %1 not returned: no cell is placed", playerUid));
			return;
		}

		// A body created by ResolveSpawn already stands there; a second, server-side move is not needed.
		vector target = SpawnTarget(playerUid);
		if (vector.DistanceXZ(body.GetOrigin(), target) > 2)
			MoveBody(body, target);

		// Jailed while logged out (ImprisonOnReturn): booked at the rejoin. A held bag is never booked twice.
		if (IsInCustody(playerUid))
			LF_PrisonProperty.Book(playerUid, body);

		HandSlip(playerUid, body);
		LF_Debug.Info("Jail", string.Format("spawned prisoner %1 returned to the cell remaining=%2", playerUid, GetRemaining(playerUid)));
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many times this prisoner's sentence has released (door, placement, slip stamp).
	static int GetReleaseCount(string playerUid)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence)
			return 0;

		return sentence.m_iReleases;
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many times a release opened the placed cell door this session.
	static int GetDoorOpenings()
	{
		return s_iDoorOpenings;
	}

	//------------------------------------------------------------------------------------------------
	static LF_JailRecord Export(string playerUid)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence)
		{
			LF_Debug.Error("Jail", string.Format("export refused: %1 has no sentence", playerUid));
			return null;
		}

		return LF_JailRecord.Create(playerUid, sentence.m_fRemaining, sentence.m_bServing);
	}

	//------------------------------------------------------------------------------------------------
	//! Writes a saved remaining time back onto the prisoner. Idempotent.
	//! A record with an empty uid is rejected. A missing live sentence is created.
	static bool Apply(LF_JailRecord record)
	{
		if (!record)
		{
			LF_Debug.Error("Jail", "apply refused: record is null");
			return false;
		}

		if (record.m_sPlayerUid.IsEmpty() || !record.IsValidFor(record.m_sPlayerUid))
		{
			LF_Debug.Error("Jail", "apply refused: record has no player uid");
			return false;
		}

		LF_JailSentence sentence = Sentences().Get(record.m_sPlayerUid);
		if (!sentence)
		{
			sentence = new LF_JailSentence();
			sentence.m_sPlayerUid = record.m_sPlayerUid;
			Sentences().Set(record.m_sPlayerUid, sentence);
		}

		sentence.m_fRemaining = record.m_fRemaining;
		sentence.m_bServing = record.m_bServing;
		int serving = 0;
		if (record.m_bServing)
			serving = 1;

		LF_Debug.Log("Jail", string.Format("apply-save %1 remaining=%2 serving=%3", record.m_sPlayerUid, record.m_fRemaining, serving));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Persistence seam: every sentence that still has time left, for the game-mode serializer.
	//! Finished sentences are not saved; a restart must not re-jail a released prisoner.
	//! \return Records (never null), one per serving prisoner.
	static array<ref LF_JailRecord> ExportAll()
	{
		array<ref LF_JailRecord> records = new array<ref LF_JailRecord>();
		foreach (string playerUid, LF_JailSentence sentence : Sentences())
		{
			if (!sentence || playerUid.IsEmpty())
				continue;

			if (!sentence.m_bServing || sentence.m_fRemaining <= 0)
				continue;

			records.Insert(LF_JailRecord.Create(playerUid, sentence.m_fRemaining, sentence.m_bServing));
		}

		return records;
	}

	//------------------------------------------------------------------------------------------------
	//! Persistence seam: the save is a complete snapshot of serving sentences. Live sentences
	//! absent from it are dropped and every record is applied, so a second pass ends on the
	//! same state (idempotent on a live session). A bad record is skipped and logged.
	static void ApplyAll(notnull array<ref LF_JailRecord> records)
	{
		Sentences().Clear();

		int applied = 0;
		foreach (LF_JailRecord record : records)
		{
			if (Apply(record))
				applied++;
		}

		LF_Debug.Log("Jail", string.Format("apply-save restored %1 sentence(s)", applied));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool DoorIsLocked()
	{
		if (s_sDoorId.IsEmpty())
			return false;

		return LF_Breach.IsLocked(s_sDoorId);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The body that was moved, or null when the prisoner has none.
	protected static IEntity MoveToCell(string prisonerUid, IEntity standIn)
	{
		IEntity target = standIn;
		if (!target)
		{
			LF_PlayerAccount account;
			target = LF_PoliceUtils.FindPlayerEntityByUid(prisonerUid, account);
		}

		if (!target)
		{
			LF_Debug.Log("Jail", string.Format("no body to move for %1", prisonerUid));
			return null;
		}

		// A recaptured prison-term prisoner goes back inside the compound, not to the station cell (#5658).
		MoveBody(target, SpawnTarget(prisonerUid));
		LF_Debug.Log("Jail", string.Format("moved %1 to the cell", prisonerUid));
		return target;
	}

	//------------------------------------------------------------------------------------------------
	//! The connected body of a prisoner, else the session body recorded at arrest (a stand-in).
	protected static IEntity FindBody(string playerUid)
	{
		LF_PlayerAccount account;
		IEntity body = LF_PoliceUtils.FindPlayerEntityByUid(playerUid, account);
		if (body)
			return body;

		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence || sentence.m_BodyId == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(sentence.m_BodyId);
	}

	//------------------------------------------------------------------------------------------------
	//! A player's character is owned by their client, which simulates its movement: a server-only
	//! SetOrigin is overwritten by the next owner update and the prisoner snaps back. A connected
	//! player is moved through SCR_Global.TeleportPlayer, the vanilla server-side player teleport
	//! that reaches the owning client. A body with no player (a test stand-in) is set directly.
	//! A seated body is dismounted first: TeleportPlayer moves the vehicle when the player sits
	//! in one ("When in a vehicle, teleport the vehicle instead", Scripts/Game/Global/Functions.c).
	static void MoveBody(IEntity body, vector position)
	{
		Move(body, position, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	//! MoveBody, and the body ends up looking along yaw (degrees, 0 looks along +Z). A body in a vehicle
	//! is only dismounted: its heading is left alone.
	static void MoveBodyFacing(IEntity body, vector position, float yaw)
	{
		Move(body, position, yaw, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Move(IEntity body, vector position, float yaw, bool facing)
	{
		if (!body)
			return;

		int playerId = 0;
		if (GetGame() && GetGame().GetPlayerManager())
			playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);

		LF_EJailMove how = LF_JailMoveRules.Pick(IsSeated(body), playerId > 0);
		if (how == LF_EJailMove.DISMOUNT)
		{
			DismountTo(body, position);
			return;
		}

		if (how == LF_EJailMove.TELEPORT_PLAYER)
		{
			bool teleported = SCR_Global.TeleportPlayer(playerId, position);
			if (facing && teleported)
				body.SetYawPitchRoll(Vector(yaw, 0, 0));

			// On a dedicated server TeleportPlayer alone moved the body on the server only: the
			// owning client's next movement update put the prisoner back where they were arrested
			// (M1 RC QA: "moved ... to the cell" logged, the client never left the garage). The
			// owner has to make the move itself.
			if (AskOwnerToMove(body, position, yaw, facing))
				return;

			if (teleported)
				return;

			LF_Debug.Warn("Jail", string.Format("player teleport refused for player %1; setting the origin on the server", playerId));
		}

		body.SetOrigin(position);
		if (facing)
			body.SetYawPitchRoll(Vector(yaw, 0, 0));
	}

	//------------------------------------------------------------------------------------------------
	//! A body a remote client owns is moved by that client, through the vanilla Game Master path
	//! (SCR_EditableCharacterComponent.SetTransform asks the owner). False for a body this machine
	//! owns (a listen host, a test stand-in): the caller's server move is enough there.
	protected static bool AskOwnerToMove(IEntity body, vector position, float yaw = 0, bool facing = false)
	{
		RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
		if (!rpl || rpl.IsOwner())
			return false;

		SCR_EditableCharacterComponent editable = SCR_EditableCharacterComponent.Cast(body.FindComponent(SCR_EditableCharacterComponent));
		if (!editable)
		{
			LF_Debug.Error("Jail", "prisoner not moved on their client: no SCR_EditableCharacterComponent to ask the owner");
			return false;
		}

		vector transform[4];
		body.GetWorldTransform(transform);
		if (facing)
			Math3D.AnglesToMatrix(Vector(yaw, 0, 0), transform);

		transform[3] = position;
		editable.SetTransform(transform);
		LF_Debug.Info("Jail", string.Format("asked the owning client to move the prisoner to %1", position));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A seated body leaves the vehicle straight at position (GetOutVehicle_NoDoor). The owner
	//! does it: a server-owned body here, a client-owned player through the vanilla Game Master
	//! path SCR_EditableCharacterComponent.SetTransform, which asks the owning client.
	//! \return False when the body is not seated (the caller moves it). True when the dismount
	//! was started or refused; the vehicle is never moved.
	protected static bool IsSeated(IEntity body)
	{
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;

		return access.IsInCompartment();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool DismountTo(IEntity body, vector position)
	{
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access || !access.IsInCompartment())
			return false;

		vector transform[4];
		body.GetWorldTransform(transform);
		transform[3] = position;

		RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
		if (!rpl || rpl.IsOwner())
		{
			access.GetOutVehicle_NoDoor(transform, false, true);
			LF_Debug.Info("Jail", "seated prisoner dismounted on the server; the vehicle stays put");
		}
		else
		{
			SCR_EditableCharacterComponent editable = SCR_EditableCharacterComponent.Cast(body.FindComponent(SCR_EditableCharacterComponent));
			if (!editable)
			{
				LF_Debug.Error("Jail", "seated prisoner not moved: no SCR_EditableCharacterComponent to ask the owner to dismount");
				return true;
			}

			editable.SetTransform(transform);
			LF_Debug.Info("Jail", "seated prisoner asked to dismount at the target; the vehicle stays put");
		}

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(FinishDismount, DISMOUNT_RETRY_MS, false, body, position, 1);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The escort's take-out: a seated prisoner steps out at position, the vehicle stays put.
	//! \return False when the body is not seated.
	static bool DismountPrisoner(IEntity body, vector position)
	{
		if (!body)
			return false;

		return DismountTo(body, position);
	}

	//------------------------------------------------------------------------------------------------
	//! Waits for the dismount, then makes sure the body stands at position. A body still seated
	//! after DISMOUNT_MAX_TRIES is left where it is (logged) rather than moving the vehicle.
	static void FinishDismount(IEntity body, vector position, int attempt)
	{
		if (!body)
		{
			LF_Debug.Warn("Jail", "dismount check skipped: the body is gone");
			return;
		}

		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (access && access.IsInCompartment())
		{
			if (attempt >= DISMOUNT_MAX_TRIES)
			{
				LF_Debug.Error("Jail", "prisoner still seated after the dismount request; not moved so the vehicle stays put");
				return;
			}

			GetGame().GetCallqueue().CallLater(FinishDismount, DISMOUNT_RETRY_MS, false, body, position, attempt + 1);
			return;
		}

		if (vector.Distance(body.GetOrigin(), position) > 1.0)
			MoveBody(body, position);
	}

	//------------------------------------------------------------------------------------------------
	//! Prints the sentence on the slip the prisoner carries, or hands them one.
	protected static void HandSlip(string playerUid, IEntity body)
	{
		if (!body)
		{
			LF_Debug.Warn("Jail", string.Format("no slip for %1: no body", playerUid));
			return;
		}

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
			return;

		LF_PlayerAccount account = accounts.GetAccount(playerUid);
		if (!account)
			return;

		string name; // never the uid: the slip replicates it to every client (#2416); empty prints "unknown"
		LF_PlayerCharacter character = account.GetActiveCharacter();
		if (character)
			name = character.GetFirstName() + " " + character.GetLastName();

		LF_JailClock.Sync(body, GetRemaining(playerUid));
		if (!LF_JailSlip.Grant(body, playerUid, name, account.GetWantedLevel(), GetRemaining(playerUid)))
			return;

		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
		if (playerId > 0)
			LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", "#LF-Jail_SlipHanded", 4.0);
	}

	//------------------------------------------------------------------------------------------------
	protected static void RefreshSlip(string playerUid)
	{
		IEntity body = FindBody(playerUid);
		if (!body)
			return;

		LF_JailClock.Sync(body, GetRemaining(playerUid));
		LF_JailSlipComponent slip = LF_JailSlip.FindFor(body, playerUid);
		if (slip && slip.GetHolderUid() == playerUid)
			slip.Refresh(GetRemaining(playerUid));
	}

	//------------------------------------------------------------------------------------------------
	//! Release in the world: the cell door swings open (its vanilla door sound), the prisoner
	//! stands outside the cell, the slip is stamped, and the toast follows.
	protected static void Release(string playerUid, bool servedToast = true)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (sentence)
			sentence.m_iReleases++;

		OpenCellDoor();

		IEntity body = FindBody(playerUid);
		if (body)
		{
			LF_JailClock.Sync(body, 0);
			MoveBody(body, GroundedReleasePoint());
			LF_JailSlipComponent slip = LF_JailSlip.FindFor(body, playerUid);
			if (slip && slip.GetHolderUid() == playerUid)
				slip.Stamp();
		}
		else
		{
			LF_Debug.Info("Jail", string.Format("released %1 with no body in the world", playerUid));
		}

		// A normal release swaps the clothes back at once; an escapee keeps the prison clothes and gets the bag at
		// the next spawn (#5331). Only the connected player's own body gets it; a logout or dead body leaves the bag
		// for the next spawn too.
		if (body && !LF_PrisonBreak.IsEscaped(playerUid))
		{
			LF_PlayerAccount owner;
			if (body == LF_PoliceUtils.FindPlayerEntityByUid(playerUid, owner) || LF_PrisonProperty.TakesStandIns())
				LF_PrisonProperty.Restore(playerUid, body);
		}

		if (servedToast && GetGame() && GetGame().GetCallqueue())
		{
			s_iReleaseToasts++;
			GetGame().GetCallqueue().CallLater(NotifyReleased, RELEASE_TOAST_DELAY_MS, false, playerUid);
		}

		LF_Debug.Info("Jail", string.Format("released %1 outside the cell", playerUid));
	}

	//------------------------------------------------------------------------------------------------
	protected static DoorComponent FindCellDoor()
	{
		if (!GetGame() || !GetGame().GetWorld())
			return null;

		if (s_sDoorId.IsEmpty())
			return null;

		IEntity door = LF_Places.Find(LF_Breach.PLACE_KIND, s_sDoorId);
		if (!door)
			return null;

		return DoorComponent.Cast(door.FindComponent(DoorComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected static void OpenCellDoor()
	{
		DoorComponent door = FindCellDoor();
		if (!door)
		{
			LF_Debug.Warn("Jail", "release door not opened: no placed door with a DoorComponent");
			return;
		}

		door.SetControlValue(1, RplId.Invalid());
		s_iDoorOpenings++;
		if (GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(CloseCellDoor);
			GetGame().GetCallqueue().CallLater(CloseCellDoor, RELEASE_DOOR_OPEN_MS, false);
		}

		LF_Debug.Info("Jail", "release door opened");
	}

	//------------------------------------------------------------------------------------------------
	static void CloseCellDoor()
	{
		DoorComponent door = FindCellDoor();
		if (!door)
			return;

		door.SetControlValue(0, RplId.Invalid());
		LF_Debug.Info("Jail", "release door closed");
	}

	//------------------------------------------------------------------------------------------------
	protected static void PullBack(string playerUid)
	{
		LF_PlayerAccount account;
		IEntity entity = LF_PoliceUtils.FindPlayerEntityByUid(playerUid, account);
		if (!entity)
			return;

		vector resolved = ResolvePosition(playerUid, entity.GetOrigin());
		if (vector.Distance(resolved, entity.GetOrigin()) < 0.05)
			return;

		MoveBody(entity, resolved);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a serving prisoner standing outside the cell volume while the door is open has
	//! escaped. The escape is reported once as a crime (dispatch and the bus) and the sentence
	//! is left alone, so a recapture continues it. Back inside the volume re-arms the check.
	protected static void CheckEscape(string playerUid)
	{
		LF_PlayerAccount account;
		IEntity entity = LF_PoliceUtils.FindPlayerEntityByUid(playerUid, account);
		if (!entity)
			return;

		NoteEscape(playerUid, entity.GetOrigin(), entity);
	}

	//------------------------------------------------------------------------------------------------
	//! The escape rule with the position given. Public so a LOGIC test drives it.
	//! \return True when this call reported a new escape.
	static bool NoteEscape(string playerUid, vector current, IEntity body)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (!sentence || !IsServing(playerUid))
			return false;

		// A transfer run (#5657) is a prisoner in an officer's van, not an escapee.
		if (LF_PrisonTransfer.IsRunning(playerUid))
			return false;

		// A placed prison zone (#5655) is the line outside a break: inside is fine, outside is an escapee.
		LF_EPrisonZoneVerdict verdict = LF_PrisonZone.Judge(playerUid, current, body, sentence.m_fRemaining, System.GetUnixTime());
		if (verdict == LF_EPrisonZoneVerdict.ESCAPED_NEW)
		{
			sentence.m_bEscaped = true;
			return true;
		}

		if (verdict == LF_EPrisonZoneVerdict.INSIDE || verdict == LF_EPrisonZoneVerdict.ESCAPED_ALREADY)
			return false;

		// A compound prisoner (#5677) never walks out of the station cell door: only a compound break window frees them.
		if (LF_PrisonBreakCompound.Judges(playerUid))
		{
			if (!LF_PrisonBreakCompound.NoteWalkOut(playerUid, current, body, sentence.m_fRemaining, System.GetUnixTime()))
				return false;

			sentence.m_bEscaped = true;
			return true;
		}

		if (!s_bCellPlaced)
			return false;

		if (vector.Distance(current, s_vCellOrigin) <= s_fZoneRadius)
		{
			sentence.m_bEscaped = false;
			return false;
		}

		if (DoorIsLocked() || sentence.m_bEscaped)
			return false;

		sentence.m_bEscaped = true;
		bool firstEscape = LF_PrisonBreak.OnWalkedOut(playerUid, sentence.m_fRemaining, System.GetUnixTime());
		LF_Debug.Warn("Jail", string.Format("%1 escaped the cell through the open door remaining=%2", playerUid, sentence.m_fRemaining));
		// One report per escape: the first walk in a break window is "Escaped custody" (#3422); a walk
		// out of an open door with no window (or a second walk) stays the plain jailbreak report.
		if (firstEscape)
			LF_PrisonEscape.OnEscaped(playerUid, body);
		else
			LF_Dispatch.Report(playerUid, body, LF_WantedReports.OFFENCE_JAILBREAK, vector.Zero);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Complete(string playerUid, bool servedToast = true)
	{
		LF_JailSentence sentence = Sentences().Get(playerUid);
		if (sentence)
		{
			sentence.m_bServing = false;
			sentence.m_fRemaining = 0;
		}

		LF_Commissary.OnReleased(playerUid); // #5664: commissary tokens are only good inside
		LF_PrisonPhone.OnReleased(playerUid); // #5665: the next stay gets its call back
		Release(playerUid, servedToast);

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
		{
			LF_Debug.Error("Jail", "sentence complete skipped wanted: no account manager");
			return;
		}

		LF_PlayerAccount account = accounts.GetAccount(playerUid);
		if (!account)
		{
			LF_Debug.Error("Jail", string.Format("sentence complete skipped wanted: no account for %1", playerUid));
			return;
		}

		int before = account.GetWantedLevel();
		account.IncreaseWantedLevel(-GetWantedReduction());
		accounts.SaveAndReleaseAccount(account);
		LF_Debug.Log("Jail", string.Format("sentence complete %1 wanted %2 -> %3", playerUid, before, account.GetWantedLevel()));
	}

	//------------------------------------------------------------------------------------------------
	static void NotifyReleased(string playerUid)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		LF_PlayerAccount account;
		IEntity entity = LF_PoliceUtils.FindPlayerEntityByUid(playerUid, account);
		if (!entity)
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(entity);
		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#EL-Police_Title", "#EL-Jail_Released", 3.0, LF_ENotificationType.SUCCESS);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Jail's statics (LF_StaticReset finds it by reflection).
class LF_Jail_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Jail";
	}

	override void Apply()
	{
		LF_Jail.ResetStatics();
	}
}
