//------------------------------------------------------------------------------------------------
//! Prison break rules (#3420, #798, D3 in #5215), pure logic with no world, entity or UI. A break is
//! rare and player-started: it needs a free member of an organisation that has a member inside with
//! enough of a sentence left, enough police on duty (a Sergeant or above counts double), and the
//! island cooldown spent since the last break finished. The event (LF_PrisonBreakEvent) runs the
//! phases; these are the numbers and the decision. The core ships it off (m_bEnabled 0); the pack
//! turns it on. Callers pass the facts and the clock (unix seconds).
[BaseContainerProps(configRoot: true)]
class LF_PrisonBreakConfig
{
	static const ResourceName CONFIG_PATH = "{9F139D3FBF6AE924}Configs/Police/LF_PrisonBreak.conf";
	//! The name pack overlay log lines use; there is no owner section.
	static const string OVERLAY_NAME = "prisonbreak";

	static const int DEFAULT_MIN_OFFICERS = 2;	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf
	static const string DEFAULT_DOUBLE_RANK_ID = "sergeant";	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf
	static const int DEFAULT_MIN_SECONDS_LEFT = 300;	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf
	static const int DEFAULT_COOLDOWN_SECONDS = 5400;	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf
	static const int DEFAULT_PREP_SECONDS = 600;	// lf-fixed: the shipped default, mirrors the attribute and the conf
	static const int DEFAULT_WINDOW_SECONDS = 90;	// lf-fixed: the shipped default, mirrors the attribute and the conf
	static const int DEFAULT_EXTRACTION_SECONDS = 900;	// lf-fixed: the shipped default, mirrors the attribute and the conf
	static const int DEFAULT_OUTCOME_SECONDS = 30;	// lf-fixed: the shipped default, mirrors the attribute and the conf
	static const int DEFAULT_ESCAPE_TERM_SECONDS = 600;	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf
	static const int DEFAULT_BAR_SECONDS = 86400;	// lf-fixed: the shipped default (D3), mirrors the attribute and the conf

	static const int OFFICERS_MIN = 0;	// lf-fixed: the schema limit, mirrors the attribute params
	static const int OFFICERS_MAX = 32;	// lf-fixed: the schema limit, mirrors the attribute params
	static const int MIN_SECONDS_LEFT_MAX = 7200;	// lf-fixed: the schema limit, two hours
	static const int COOLDOWN_MAX = 86400;	// lf-fixed: the schema limit, one day
	static const int PHASE_MIN = 10;	// lf-fixed: the schema limit, a phase shorter than this cannot be played
	// The phase maxima add up to 2640 s, under LF_BigJobLock.MAX_RUN_SECONDS (2700): the lock never
	// expires under a run that is still going.
	static const int PREP_MAX = 900;	// lf-fixed: the schema limit, fifteen minutes
	static const int WINDOW_MIN = 10;	// lf-fixed: the schema limit, a door shorter than this cannot be used
	static const int WINDOW_MAX = 600;	// lf-fixed: the schema limit, ten minutes
	static const int EXTRACTION_MAX = 1080;	// lf-fixed: the schema limit, eighteen minutes
	static const int OUTCOME_MAX = 60;	// lf-fixed: the schema limit, one minute
	static const int ESCAPE_TERM_MAX = 7200;	// lf-fixed: the schema limit, two hours
	static const int BAR_MAX = 604800;	// lf-fixed: the schema limit, one week

	[Attribute("0", UIWidgets.CheckBox, "Prison breaks are allowed. Off by default: the owner turns the feature on")]
	bool m_bEnabled;

	[Attribute("2", UIWidgets.Auto, "Police weight that must be on duty before a break can start: an officer counts 1, an officer at the double rank or above counts 2", params: "0 32")]
	int m_iMinOfficersOnDuty;

	[Attribute("sergeant", UIWidgets.EditBox, "Police rank id (LF_PoliceConfig m_aRanks) from which an officer on duty counts double; empty or unknown: nobody counts double")]
	string m_sDoubleRankId;

	[Attribute("300", UIWidgets.Auto, "Seconds a member must have left to serve to count as inside", params: "0 7200")]
	int m_iMinSecondsLeft;

	[Attribute("5400", UIWidgets.Auto, "Seconds after a break finishes before the next one may start, island wide", params: "0 86400")]
	int m_iCooldownSeconds;

	[Attribute("600", UIWidgets.Auto, "Seconds of the prep phase", params: "10 900")]
	int m_iPrepSeconds;

	[Attribute("90", UIWidgets.Auto, "Seconds of the escape phase: the door stays open this long after a good start", params: "10 600")]
	int m_iWindowSeconds;

	[Attribute("900", UIWidgets.Auto, "Seconds of the extraction phase", params: "10 1080")]
	int m_iExtractionSeconds;

	[Attribute("30", UIWidgets.Auto, "Seconds the outcome is shown before the event finishes", params: "10 60")]
	int m_iOutcomeSeconds;

	[Attribute("600", UIWidgets.Auto, "Seconds added to the rest of the sentence when an escapee is arrested again", params: "0 7200")]
	int m_iEscapeTermSeconds;

	[Attribute("86400", UIWidgets.Auto, "Seconds a recaptured escapee is barred from counting for a break", params: "0 604800")]
	int m_iBarSeconds;

	[Attribute("", UIWidgets.Auto, "Place ids of the extraction points (kind prison-break-extract) this server names; the pack writes them with a name string each (key PrisonBreakPoint_<id>). Core names none")]
	ref array<string> m_aExtractPointIds;

	[Attribute("", UIWidgets.EditBox, "Breach target id of the prison compound gate the escape phase opens at a compound break (#5677, LF_PrisonBreakCompound). Empty: the zone line is the wall")]
	string m_sCompoundGateTargetId;

	[Attribute("", UIWidgets.Auto, "Place ids (kind prison-break-extract) that are the compound's own extraction points: a compound break picks only these, a cell break never does (#5677). Empty: every break picks from all points")]
	ref array<string> m_aCompoundExtractPointIds;

	[Attribute("", UIWidgets.EditBox, "Dialogue id (the registry's) whose recorded lines the getaway driver says at the extraction point: the line voiced for #LF-PrisonBreakExtract_Done when an escapee gets in and for #LF-PrisonBreakExtract_NotEscapee when someone else asks. Empty (core): the point is silent")]
	string m_sDriverDialogue;

	[Attribute("", UIWidgets.EditBox, "Dialogue id (the registry's) whose recorded lines the break contact says aloud when he answers a row: the line voiced for each answer the contact gives. Empty (core): the contact only toasts")]
	string m_sContactDialogue;

	[Attribute("", UIWidgets.EditBox, "Dialogue id (the registry's) whose recorded lines the police radio says over the break: #LF-PrisonBreakCast_RadioStart when the escape begins and #LF-PrisonBreakCast_RadioOver when the break ends, to on-duty officers and the break's crew. Empty (core): the radio is silent")]
	string m_sRadioDialogue;

	protected static ref LF_PrisonBreakConfig s_Config;
	protected static bool s_bLoadAttempted;

	//------------------------------------------------------------------------------------------------
	//! The loaded config, or null (logged once) when the file does not resolve.
	static LF_PrisonBreakConfig Get()
	{
		if (s_bLoadAttempted)
			return s_Config;

		s_bLoadAttempted = true;
		Resource container = BaseContainerTools.LoadContainer(CONFIG_PATH);
		if (!container || !container.GetResource())
		{
			LF_Debug.Error(LF_PrisonBreakRules.FEATURE, string.Format("prison break config does not resolve, breaks stay off: %1", CONFIG_PATH));
			return null;
		}

		s_Config = LF_PrisonBreakConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(container.GetResource().ToBaseContainer()));
		if (!s_Config)
		{
			LF_Debug.Error(LF_PrisonBreakRules.FEATURE, string.Format("prison break config has an unexpected root class, breaks stay off: %1", CONFIG_PATH));
			return null;
		}

		s_Config.ApplyLayers();
		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! Lays each pack overlay of this class over the core values, in load order (LF_ConfigOverlay).
	void ApplyLayers()
	{
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(CONFIG_PATH, LF_PrisonBreakConfig, OVERLAY_NAME, resources, names);
		foreach (int i, Resource resource : resources)
		{
			int changed = ApplyPackContainer(resource.GetResource().ToBaseContainer());
			LF_Debug.Info(LF_PrisonBreakRules.FEATURE, string.Format("prison break: pack overlay %1 changed %2 fields", names[i], changed));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Copies the fields one pack overlay writes directly; the getters clamp each to its schema limit.
	//! \return Fields changed.
	int ApplyPackContainer(notnull BaseContainer root)
	{
		int changed;
		bool flag;
		int value;
		string text;
		if (root.IsVariableSetDirectly("m_bEnabled") && root.Get("m_bEnabled", flag))
		{
			m_bEnabled = flag;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_iMinOfficersOnDuty") && root.Get("m_iMinOfficersOnDuty", value))
		{
			m_iMinOfficersOnDuty = value;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_sDoubleRankId") && root.Get("m_sDoubleRankId", text))
		{
			m_sDoubleRankId = text;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_iMinSecondsLeft") && root.Get("m_iMinSecondsLeft", value))
		{
			m_iMinSecondsLeft = value;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_iCooldownSeconds") && root.Get("m_iCooldownSeconds", value))
		{
			m_iCooldownSeconds = value;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_iEscapeTermSeconds") && root.Get("m_iEscapeTermSeconds", value))
		{
			m_iEscapeTermSeconds = value;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_iBarSeconds") && root.Get("m_iBarSeconds", value))
		{
			m_iBarSeconds = value;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_sDriverDialogue") && root.Get("m_sDriverDialogue", text))
		{
			m_sDriverDialogue = text;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_sContactDialogue") && root.Get("m_sContactDialogue", text))
		{
			m_sContactDialogue = text;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_sRadioDialogue") && root.Get("m_sRadioDialogue", text))
		{
			m_sRadioDialogue = text;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_aExtractPointIds"))
		{
			array<string> ids = {};
			if (root.Get("m_aExtractPointIds", ids))
			{
				m_aExtractPointIds = new array<string>();
				m_aExtractPointIds.Copy(ids);
				changed++;
			}
		}

		if (root.IsVariableSetDirectly("m_sCompoundGateTargetId") && root.Get("m_sCompoundGateTargetId", text))
		{
			m_sCompoundGateTargetId = text;
			changed++;
		}

		if (root.IsVariableSetDirectly("m_aCompoundExtractPointIds"))
		{
			array<string> compoundIds = {};
			if (root.Get("m_aCompoundExtractPointIds", compoundIds))
			{
				m_aCompoundExtractPointIds = new array<string>();
				m_aCompoundExtractPointIds.Copy(compoundIds);
				changed++;
			}
		}

		return changed;
	}

	//------------------------------------------------------------------------------------------------
	//! The place ids of the extraction points this server names, in file order; empty when none.
	//! Each has a pack name string, key PrisonBreakPoint_<id> under the LF- prefix (BB-13 places them).
	void ExtractPointIds(notnull array<string> ids)
	{
		if (!m_aExtractPointIds)
			return;

		foreach (string id : m_aExtractPointIds)
		{
			if (!id.IsEmpty())
				ids.Insert(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Drops the cached instance so the next Get() loads the file again.
	static void Reload()
	{
		s_Config = null;
		s_bLoadAttempted = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: makes `config` the one Get returns until Reload.
	static void UseForTest(LF_PrisonBreakConfig config)
	{
		s_Config = config;
		s_bLoadAttempted = true;
	}

	//------------------------------------------------------------------------------------------------
	//! The shipped values in code, for tests; the members carry no initializers (#1077).
	static LF_PrisonBreakConfig CreateDefault()
	{
		LF_PrisonBreakConfig config = new LF_PrisonBreakConfig();
		config.m_bEnabled = false;
		config.m_iMinOfficersOnDuty = DEFAULT_MIN_OFFICERS;
		config.m_sDoubleRankId = DEFAULT_DOUBLE_RANK_ID;
		config.m_iMinSecondsLeft = DEFAULT_MIN_SECONDS_LEFT;
		config.m_iCooldownSeconds = DEFAULT_COOLDOWN_SECONDS;
		config.m_iPrepSeconds = DEFAULT_PREP_SECONDS;
		config.m_iWindowSeconds = DEFAULT_WINDOW_SECONDS;
		config.m_iExtractionSeconds = DEFAULT_EXTRACTION_SECONDS;
		config.m_iOutcomeSeconds = DEFAULT_OUTCOME_SECONDS;
		config.m_iEscapeTermSeconds = DEFAULT_ESCAPE_TERM_SECONDS;
		config.m_iBarSeconds = DEFAULT_BAR_SECONDS;
		return config;
	}

	//------------------------------------------------------------------------------------------------
	int MinOfficers()
	{
		return Math.ClampInt(m_iMinOfficersOnDuty, OFFICERS_MIN, OFFICERS_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int MinSecondsLeft()
	{
		return Math.ClampInt(m_iMinSecondsLeft, 0, MIN_SECONDS_LEFT_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int CooldownSeconds()
	{
		return Math.ClampInt(m_iCooldownSeconds, 0, COOLDOWN_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int PrepSeconds()
	{
		return Math.ClampInt(m_iPrepSeconds, PHASE_MIN, PREP_MAX);
	}

	//------------------------------------------------------------------------------------------------
	//! The escape phase: the door stays open this long.
	int WindowSeconds()
	{
		return Math.ClampInt(m_iWindowSeconds, WINDOW_MIN, WINDOW_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int ExtractionSeconds()
	{
		return Math.ClampInt(m_iExtractionSeconds, PHASE_MIN, EXTRACTION_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int OutcomeSeconds()
	{
		return Math.ClampInt(m_iOutcomeSeconds, PHASE_MIN, OUTCOME_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int EscapeTermSeconds()
	{
		return Math.ClampInt(m_iEscapeTermSeconds, 0, ESCAPE_TERM_MAX);
	}

	//------------------------------------------------------------------------------------------------
	int BarSeconds()
	{
		return Math.ClampInt(m_iBarSeconds, 0, BAR_MAX);
	}

	//------------------------------------------------------------------------------------------------
	//! The police rank index from which an officer counts double, read from the police config (never
	//! a coded index). -1 when the id is empty or no rank has it: nobody counts double.
	int DoubleRankIndex()
	{
		if (m_sDoubleRankId.IsEmpty())
			return -1;

		LF_PoliceConfig police = LF_PoliceConfig.Get();
		if (!police || !police.m_aRanks)
			return -1;

		foreach (int i, LF_PoliceRank rank : police.m_aRanks)
		{
			if (rank && rank.m_sId == m_sDoubleRankId)
				return i;
		}

		return -1;
	}
}

//------------------------------------------------------------------------------------------------
class LF_PrisonBreakRules
{
	static const string FEATURE = "PrisonBreak";

	// Refusal codes: a machine-readable reason, not player text. "" means the break may start.
	static const string REFUSE_OFF = "off";
	static const string REFUSE_NOT_FREE = "starter-not-free";
	static const string REFUSE_NOT_MEMBER = "starter-not-member";
	static const string REFUSE_NO_MEMBER_INSIDE = "no-member-inside";
	static const string REFUSE_TOO_FEW_OFFICERS = "too-few-officers";
	static const string REFUSE_COOLDOWN = "cooldown";

	//! Unix time the last break finished, 0 for none; the island has one cooldown.
	protected static int s_iLastFinishAt;
	//! Unix time the open window ends, 0 for none.
	protected static int s_iWindowEndsAt;

	//------------------------------------------------------------------------------------------------
	//! Why a break cannot start now, or "" when it can. Pure: changes nothing.
	//! \param config The rules; null refuses (a missing file keeps breaks off).
	//! \param starterFree The player who starts it is free: not cuffed, jailed or downed.
	//! \param starterIsMember The starter belongs to an organisation.
	//! \param membersInside Members of the starter's organisation that count (MemberCounts).
	//! \param policeWeight PoliceWeight of the officers on duty now.
	//! \param now Unix seconds.
	static string Refuse(LF_PrisonBreakConfig config, bool starterFree, bool starterIsMember, int membersInside, int policeWeight, int now)
	{
		if (!config || !config.m_bEnabled)
			return REFUSE_OFF;

		if (!starterFree)
			return REFUSE_NOT_FREE;

		if (!starterIsMember)
			return REFUSE_NOT_MEMBER;

		if (membersInside < 1)
			return REFUSE_NO_MEMBER_INSIDE;

		if (policeWeight < config.MinOfficers())
			return REFUSE_TOO_FEW_OFFICERS;

		if (CooldownSecondsLeft(config, now) > 0)
			return REFUSE_COOLDOWN;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! A member inside counts for a break when enough of the sentence is left and they are not barred.
	static bool MemberCounts(LF_PrisonBreakConfig config, float secondsLeft, bool barred)
	{
		if (!config || barred)
			return false;

		return secondsLeft >= config.MinSecondsLeft();
	}

	//------------------------------------------------------------------------------------------------
	//! The police weight of the officers on duty: 1 each, 2 at `doubleFromRank` or above (-1: nobody
	//! counts double).
	static int PoliceWeight(notnull array<int> ranksOnDuty, int doubleFromRank)
	{
		int weight = 0;
		foreach (int rank : ranksOnDuty)
		{
			if (doubleFromRank >= 0 && rank >= doubleFromRank)
				weight += 2;
			else
				weight += 1;
		}

		return weight;
	}

	//------------------------------------------------------------------------------------------------
	//! The escape phase began: the door is open for the configured window.
	static void OpenWindow(notnull LF_PrisonBreakConfig config, int now)
	{
		s_iWindowEndsAt = now + config.WindowSeconds();
	}

	//------------------------------------------------------------------------------------------------
	//! The break finished: the island cooldown starts at `now`.
	static void NoteFinished(int now)
	{
		s_iLastFinishAt = now;
		s_iWindowEndsAt = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the door is still open at `now`.
	static bool IsWindowOpen(int now)
	{
		return s_iWindowEndsAt > 0 && now < s_iWindowEndsAt;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the door stays open from `now`, 0 when it is shut.
	static int WindowSecondsLeft(int now)
	{
		if (!IsWindowOpen(now))
			return 0;

		return s_iWindowEndsAt - now;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds until the next break may start, 0 when the cooldown is spent.
	static int CooldownSecondsLeft(LF_PrisonBreakConfig config, int now)
	{
		if (!config || s_iLastFinishAt <= 0)
			return 0;

		return LF_Utils.MaxInt(0, s_iLastFinishAt + config.CooldownSeconds() - now);
	}

	//------------------------------------------------------------------------------------------------
	//! Closes the window early (the door is shut again). The cooldown is not touched.
	static void CloseWindow()
	{
		s_iWindowEndsAt = 0;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iLastFinishAt = 0;
		s_iWindowEndsAt = 0;
		LF_PrisonBreakConfig.Reload();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakRules' statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakRules_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakRules";
	}

	override void Apply()
	{
		LF_PrisonBreakRules.ResetStatics();
	}
}
