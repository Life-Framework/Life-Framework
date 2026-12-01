//------------------------------------------------------------------------------------------------
//! The reserve job's numbers (RV-11, #5707, D14). The core carries D14's numbers; a pack overlay
//! (LF_ReserveJob_<pack>.conf, listed in the mission's m_aLF_ConfigOverlays) sets its own. The rota's
//! price, tier and days live in LF_ReserveRotaConfig; the wash is the pack's launder cut. One run per
//! real day server-wide is the job's rule, not a number (LF_ReserveJob.Refuse, REFUSE_DAY).
[BaseContainerProps(configRoot: true)]
class LF_ReserveJobConfig
{
	[Attribute("4", UIWidgets.EditBox, "Crew a run needs: the starter and the armed members of their gang near them", params: "1 16")]
	int m_iMinCrew;

	[Attribute("3", UIWidgets.EditBox, "Police weight on duty a run needs (an officer counts 1, a sergeant or above 2)", params: "0 32")]
	int m_iMinPoliceWeight;

	[Attribute("4", UIWidgets.EditBox, "Armored cash boxes the depot vault holds (the depot fit places this many; the economy line prices them)", params: "1 16")]
	int m_iBoxCount;

	[Attribute("10000", UIWidgets.EditBox, "Marked notes one cash box pays when opened", params: "1 100000")]
	int m_iBoxCash;

	[Attribute("600", UIWidgets.EditBox, "Seconds the alarm's event timer runs from the call", params: "30 3600")]
	int m_iAlarmWindowSeconds;

	[Attribute("300", UIWidgets.EditBox, "Meters from the outer door every loaded getaway vehicle must be for the run to count as escaped", params: "50 3000")]
	float m_fEscapeRadius;

	[Attribute("2400", UIWidgets.EditBox, "Seconds from the start before an unfinished run ends as failed (under the big-job lock's own 2700 s net)", params: "300 2600")]
	int m_iRunTimeoutSeconds;

	//------------------------------------------------------------------------------------------------
	static LF_ReserveJobConfig Defaults()
	{
		LF_ReserveJobConfig config = new LF_ReserveJobConfig();
		config.m_iMinCrew = 4;
		config.m_iMinPoliceWeight = 3;
		config.m_iBoxCount = 4;
		config.m_iBoxCash = 10000;
		config.m_iAlarmWindowSeconds = 600;
		config.m_fEscapeRadius = 300;
		config.m_iRunTimeoutSeconds = 2400;
		return config;
	}

	//------------------------------------------------------------------------------------------------
	//! Why this config cannot be used, "" when it can.
	string Problem()
	{
		if (m_iMinCrew < 1)
			return "crew under 1";

		if (m_iMinPoliceWeight < 0)
			return "negative police weight";

		if (m_iBoxCount < 1 || m_iBoxCash < 1)
			return "no boxes or no cash in a box";

		if (m_iAlarmWindowSeconds < 30)
			return "alarm window under 30 s";

		if (m_fEscapeRadius < 50)
			return "escape radius under 50 m";

		if (m_iRunTimeoutSeconds < 300 || m_iRunTimeoutSeconds >= LF_BigJobLock.MAX_RUN_SECONDS)
			return "run timeout outside 300 s to the big-job lock's limit";

		return string.Empty;
	}
}

//------------------------------------------------------------------------------------------------
//! Loads LF_ReserveJobConfig: the last usable pack overlay, else D14's defaults.
class LF_ReserveJobSettings
{
	protected static ref LF_ReserveJobConfig s_Config;
	protected static ref LF_ReserveJobConfig s_ConfigOverride;
	protected static string s_sSource;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Config = null;
		s_ConfigOverride = null;
		s_sSource = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! The pack overlay the numbers came from; "" for D14's core defaults or a test override.
	static string Source()
	{
		if (s_ConfigOverride)
			return string.Empty;

		Get();
		return s_sSource;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: use this config (null: the pack's).
	static void SetConfigForTests(LF_ReserveJobConfig config)
	{
		s_ConfigOverride = config;
	}

	//------------------------------------------------------------------------------------------------
	static LF_ReserveJobConfig Get()
	{
		if (s_ConfigOverride)
			return s_ConfigOverride;

		if (s_Config)
			return s_Config;

		s_Config = LF_ReserveJobConfig.Defaults();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_ReserveJobConfig, LF_ReserveJob.FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_ReserveJobConfig overlay = LF_ReserveJobConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay)
				continue;

			string problem = overlay.Problem();
			if (!problem.IsEmpty())
			{
				LF_Debug.Error(LF_ReserveJob.FEATURE, string.Format("reserve job overlay %1 is unusable (%2); skipped", names[i], problem));
				continue;
			}

			s_Config = overlay;
			s_sSource = names[i];
			LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("reserve job overlay %1: crew %2, police weight %3, %4 boxes of $%5, alarm %6 s", names[i], overlay.m_iMinCrew, overlay.m_iMinPoliceWeight, overlay.m_iBoxCount, overlay.m_iBoxCash, overlay.m_iAlarmWindowSeconds));
		}

		return s_Config;
	}
}

//------------------------------------------------------------------------------------------------
class LF_ReserveJobSettings_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveJobSettings";
	}

	override void Apply()
	{
		LF_ReserveJobSettings.ResetStatics();
	}
}
