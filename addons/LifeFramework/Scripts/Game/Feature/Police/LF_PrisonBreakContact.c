//------------------------------------------------------------------------------------------------
//! The prison break contact (#5311, BB-3 of #5215): the NPC at the bar who says what is missing for a
//! break and starts its prep. The pure part and the server decision live here; the component marks the
//! NPC (LF_PrisonBreakContactComponent) and the two rows are in LF_PrisonBreakContactActions.c.
//!
//! "Ask about the cell" reads the same facts BeginPrep reads (LF_PrisonBreakEvent) without taking the
//! lock, and answers with the line for the first rule that is not met. "Start the job" calls
//! LF_PrisonBreakEvent.BeginPrep and answers with the plan, or with the line for the refusal code.
//! The lines are core string-table keys in neutral text; the pack overrides them with the contact's own
//! voice (BB-12).
class LF_PrisonBreakContact
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakRules.FEATURE
	static const float REACH = 4.0;	// lf-fixed: talking distance in metres, not a balance knob

	static const string LINE_NONE_INSIDE = "#LF-PrisonBreak_NoneInside";
	static const string LINE_SENTENCE_SHORT = "#LF-PrisonBreak_SentenceShort";
	static const string LINE_OFFICERS = "#LF-PrisonBreak_NeedOfficers";
	static const string LINE_COOLDOWN = "#LF-PrisonBreak_Cooldown";
	static const string LINE_BIG_JOB = "#LF-PrisonBreak_BigJob";
	static const string LINE_NOT_MEMBER = "#LF-PrisonBreak_NotMember";
	static const string LINE_NOT_FREE = "#LF-PrisonBreak_NotFree";
	static const string LINE_OFF = "#LF-PrisonBreak_Off";
	static const string LINE_RUNNING = "#LF-PrisonBreak_Running";
	static const string LINE_UNAVAILABLE = "#LF-PrisonBreak_Unavailable";
	static const string LINE_PLAN = "#LF-PrisonBreak_Plan";
	static const string LINE_READY = "#LF-PrisonBreak_Ready";

	//------------------------------------------------------------------------------------------------
	//! Pure: the line key for a BeginPrep refusal code. `sentenceShort` splits "no-member-inside": a
	//! member is serving but gets out in under the minimum anyway. "" (the break may start) has no
	//! refusal line: it is the plan.
	static string LineKey(string code, bool sentenceShort = false)
	{
		if (code.IsEmpty())
			return LINE_PLAN;

		if (code == LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE)
		{
			if (sentenceShort)
				return LINE_SENTENCE_SHORT;

			return LINE_NONE_INSIDE;
		}

		if (code == LF_PrisonBreakRules.REFUSE_TOO_FEW_OFFICERS)
			return LINE_OFFICERS;

		if (code == LF_PrisonBreakRules.REFUSE_COOLDOWN)
			return LINE_COOLDOWN;

		if (code == LF_PrisonBreakEvent.REFUSE_BIG_JOB_BUSY)
			return LINE_BIG_JOB;

		if (code == LF_PrisonBreakRules.REFUSE_NOT_MEMBER)
			return LINE_NOT_MEMBER;

		if (code == LF_PrisonBreakRules.REFUSE_NOT_FREE)
			return LINE_NOT_FREE;

		if (code == LF_PrisonBreakRules.REFUSE_OFF)
			return LINE_OFF;

		if (code == LF_PrisonBreakEvent.REFUSE_RUNNING)
			return LINE_RUNNING;

		return LINE_UNAVAILABLE;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether "Start the job" is offered. A free member of an organisation with a member inside.
	static bool OffersStart(bool isMember, bool free, int membersServing)
	{
		return isMember && free && membersServing > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the player is within talking distance of the contact.
	static bool InReach(float distance)
	{
		return distance <= REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whole minutes (rounded up) in `seconds`.
	static int MinutesUp(int seconds)
	{
		if (seconds <= 0)
			return 0;

		return (seconds + 59) / 60;
	}

	//------------------------------------------------------------------------------------------------
	//! Members of `uid`'s organisation (not `uid`) who serve a sentence, whether or not it counts.
	static int MembersServing(string uid)
	{
		LF_Organization org = LF_PrisonBreakEvent.OrgOf(uid);
		if (!org)
			return 0;

		array<string> ids = {};
		LF_PrisonBreakEvent.MemberKeys(org, ids);
		int serving;
		foreach (string id : ids)
		{
			if (id != uid && LF_Jail.IsServing(id))
				serving++;
		}

		return serving;
	}

	//------------------------------------------------------------------------------------------------
	//! A member of `uid`'s organisation serves, not barred, with less than the minimum left.
	protected static bool HasShortSentence(LF_PrisonBreakConfig config, string uid, int now)
	{
		LF_Organization org = LF_PrisonBreakEvent.OrgOf(uid);
		if (!org || !config)
			return false;

		array<string> ids = {};
		LF_PrisonBreakEvent.MemberKeys(org, ids);
		foreach (string id : ids)
		{
			if (id == uid || !LF_Jail.IsServing(id) || LF_PrisonBreakEvent.IsBarred(id, now))
				continue;

			if (LF_Jail.GetRemaining(id) < config.MinSecondsLeft())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: why a break cannot start for `uid` now ("" when it can), by the same rules and in the
	//! same order as BeginPrep, changing nothing (no lock, no log).
	//! \param[out] minutes Minutes left on the cooldown, for the cooldown line.
	//! \param[out] sentenceShort A member serves but gets out in under the minimum.
	static string Why(string uid, int now, out int minutes, out bool sentenceShort)
	{
		minutes = 0;
		sentenceShort = false;
		if (uid.IsEmpty())
			return LF_PrisonBreakEvent.REFUSE_BAD_INPUT;

		if (LF_PrisonBreakEvent.Phase() != LF_EPrisonBreakPhase.NONE)
			return LF_PrisonBreakEvent.REFUSE_RUNNING;

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		bool isMember;
		int inside = LF_PrisonBreakEvent.MembersInside(config, uid, now, isMember);
		string code = LF_PrisonBreakRules.Refuse(config, !LF_Jail.IsServing(uid), isMember, inside, LF_PrisonBreakEvent.PoliceWeightNow(config), now);
		if (code == LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE)
			sentenceShort = HasShortSentence(config, uid, now);

		if (code == LF_PrisonBreakRules.REFUSE_COOLDOWN)
			minutes = CooldownMinutes(config, now);

		if (!code.IsEmpty())
			return code;

		if (!LF_BigJobLock.RunningJob(LF_BigJobLock.Now()).IsEmpty())
			return LF_PrisonBreakEvent.REFUSE_BIG_JOB_BUSY;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Minutes until the next break may start: the island cooldown of the last finish, or the big-job
	//! lock's own cooldown for the key when that is longer.
	static int CooldownMinutes(LF_PrisonBreakConfig config, int now)
	{
		int seconds = LF_PrisonBreakRules.CooldownSecondsLeft(config, now);
		seconds = LF_Utils.MaxInt(seconds, LF_BigJobLock.CooldownLeft(LF_PrisonBreakEvent.JOB_KEY, LF_BigJobLock.Now()));
		return MinutesUp(seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: "Ask about the cell". \return The line key to speak; `arg` fills %1 (cooldown minutes).
	static string Ask(string uid, out string arg)
	{
		int minutes;
		bool sentenceShort;
		string code = Why(uid, LF_PrisonBreakEvent.Now(), minutes, sentenceShort);
		arg = "";
		if (minutes > 0)
			arg = minutes.ToString();

		string line = LineKey(code, sentenceShort);
		// Nothing is missing: the plan is the answer to "Start the job", so here the contact says it is on.
		if (code.IsEmpty())
			line = LINE_READY;

		LF_Debug.Info(FEATURE, string.Format("contact asked about the cell by %1: %2", uid, line));
		return line;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the contact says the recorded line voiced for `key` (an answer above) to whoever is
	//! within hearing, in the dialogue the pack names (LF_PrisonBreakConfig.m_sContactDialogue). The core
	//! names none: the answer stays a toast.
	//! Returns true when the line was sent.
	static bool Say(IEntity contact, string key)
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!contact || !config || config.m_sContactDialogue.IsEmpty())
			return false;

		// lf-spoken: #LF-PrisonBreak_Plan #LF-PrisonBreak_Ready #LF-PrisonBreak_NoneInside #LF-PrisonBreak_SentenceShort #LF-PrisonBreak_NeedOfficers #LF-PrisonBreak_Cooldown #LF-PrisonBreak_BigJob #LF-PrisonBreak_NotMember #LF-PrisonBreak_NotFree #LF-PrisonBreak_Off #LF-PrisonBreak_Running #LF-PrisonBreak_Unavailable
		return LF_Dialogue.AnnounceAs(contact, config.m_sContactDialogue, key);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: "Start the job". Begins the prep (BeginPrep takes the big-job lock).
	//! \return The line key to speak: the plan after a start, else the refusal's line.
	//! \param[out] started The prep began.
	//! \param[out] arg Fills %1: the prep minutes for the plan, the cooldown minutes for the cooldown line.
	static string Start(string uid, out bool started, out string arg)
	{
		started = false;
		arg = "";
		int minutes;
		bool sentenceShort;
		// Read the reason first: the code BeginPrep returns does not split a short sentence or carry minutes.
		string why = Why(uid, LF_PrisonBreakEvent.Now(), minutes, sentenceShort);
		string code = LF_PrisonBreakEvent.BeginPrep(uid);
		if (code.IsEmpty())
		{
			started = true;
			arg = PrepMinutesText();
			LF_Debug.Info(FEATURE, string.Format("prep started by %1", uid));
			return LINE_PLAN;
		}

		if (code != why)
			sentenceShort = false;

		if (minutes > 0 && code == LF_PrisonBreakRules.REFUSE_COOLDOWN)
			arg = minutes.ToString();

		return LineKey(code, sentenceShort);
	}

	//------------------------------------------------------------------------------------------------
	//! The prep length in whole minutes, as text for the plan line.
	static string PrepMinutesText()
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!config)
			return "";

		return MinutesUp(config.PrepSeconds()).ToString();
	}
}
