//------------------------------------------------------------------------------------------------
//! Plain record of a save point's type mask and playthrough, so the autosave
//! overwrite selection can be tested headlessly without constructing the native
//! SaveGame class.
class LF_SaveInfo
{
	//! ESaveGameType as int. It is a bitmask, so a combined type carries more than one flag.
	int m_iType;
	int m_iPlaythrough;
	//! SaveGame.GetSavePointCreatedUnix(): whole seconds, the stamp -loadSessionSave orders by.
	int m_iCreatedUnix;
	//! SaveGame.GetSavePointNumber(): a new save point gets a higher one; an overwrite keeps its own.
	int m_iSavePointNumber;

	//------------------------------------------------------------------------------------------------
	static LF_SaveInfo Create(int type, int playthrough)
	{
		LF_SaveInfo info();
		info.m_iType = type;
		info.m_iPlaythrough = playthrough;
		return info;
	}

	//------------------------------------------------------------------------------------------------
	static LF_SaveInfo CreateStamped(int type, int playthrough, int createdUnix, int savePointNumber)
	{
		LF_SaveInfo info = Create(type, playthrough);
		info.m_iCreatedUnix = createdUnix;
		info.m_iSavePointNumber = savePointNumber;
		return info;
	}
}

//------------------------------------------------------------------------------------------------
//! Decides which existing AUTO save an autosave should overwrite.
//!
//! Two lessons the base game paid for, encoded here so a test owns them
//! (SCR_SaveSessionToolbarAction.c:56-67):
//!  1. ESaveGameType is a BITMASK, not an ordinal. An equality test matches a
//!     single-flag save and silently matches nothing for a combined one, so the
//!     membership test must be `(type & AUTO) != 0`.
//!  2. GetSaves() returns every save for the mission across all playthroughs.
//!     Overwriting the latest AUTO without checking whose playthrough it
//!     belongs to would let a fresh campaign scribble over the previous one.
class LF_SaveSelection
{
	//------------------------------------------------------------------------------------------------
	//! \return Index of the newest AUTO save for the given playthrough, or -1
	//!         when none exists (caller should create a new save instead).
	static int FindLatestAutoSaveIndex(array<ref LF_SaveInfo> saves, int currentPlaythrough)
	{
		if (!saves)
			return -1;

		for (int i = saves.Count() - 1; i >= 0; i--)
		{
			LF_SaveInfo save = saves[i];
			if (!save)
				continue;

if ((save.m_iType & ESaveGameType.AUTO) == 0)
			continue;

			if (save.m_iPlaythrough != currentPlaythrough)
				continue;

			return i;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! The saves an engine reload could pick instead of the save just written (#5211).
	//! The engine stamps a save point in whole seconds and `-loadSessionSave` (bare or `latest`)
	//! continues the newest by that stamp; two save points of one playthrough in the same second
	//! tie, and the reload sometimes took the older one (a manual or autosave instead of the
	//! shutdown save after it), losing that second's progress. The save just written holds the
	//! newest data, so every other save of its playthrough with the same stamp is stale and goes.
	//! \param saves Save points of the mission, any order.
	//! \param newestIndex Index of the save point just written.
	//! \return Indices of the tied older saves, empty when the newest is alone in its second.
	static array<int> FindTiedOlderSaves(array<ref LF_SaveInfo> saves, int newestIndex)
	{
		array<int> tied = {};
		if (!saves || newestIndex < 0 || newestIndex >= saves.Count())
			return tied;

		LF_SaveInfo newest = saves[newestIndex];
		if (!newest || newest.m_iCreatedUnix <= 0)
			return tied;

		for (int i = 0; i < saves.Count(); i++)
		{
			if (i == newestIndex)
				continue;

			LF_SaveInfo save = saves[i];
			if (!save || save.m_iPlaythrough != newest.m_iPlaythrough)
				continue;

			// A higher save point number was created after the newest: never delete a newer save.
			if (save.m_iCreatedUnix == newest.m_iCreatedUnix && save.m_iSavePointNumber < newest.m_iSavePointNumber)
				tied.Insert(i);
		}

		return tied;
	}
}

//------------------------------------------------------------------------------------------------
//! When the last save point was written, so a graceful stop never puts the engine's SHUTDOWN save
//! in the same whole second (#5211). Deleting the older tied save does not help there: after the
//! SHUTDOWN save the engine's async save callbacks never run again before the process exits.
class LF_SaveTie
{
	protected static int s_iLastSaveUnix;

	//------------------------------------------------------------------------------------------------
	//! \param[in] unix Second a save point was written in (the later of its stamp and the clock).
	static void NoteSave(int unix)
	{
		s_iLastSaveUnix = LF_Utils.MaxInt(s_iLastSaveUnix, unix);
	}

	//------------------------------------------------------------------------------------------------
	static int LastSaveUnix()
	{
		return s_iLastSaveUnix;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when a close now would write the SHUTDOWN save in a second a save point already has.
	static bool StopMustWait(int nowUnix, int lastSaveUnix)
	{
		return lastSaveUnix > 0 && nowUnix <= lastSaveUnix;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iLastSaveUnix = 0;
	}
}

//------------------------------------------------------------------------------------------------
class LF_SaveTie_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_SaveTie";
	}

	override void Apply()
	{
		LF_SaveTie.ResetStatics();
	}
}