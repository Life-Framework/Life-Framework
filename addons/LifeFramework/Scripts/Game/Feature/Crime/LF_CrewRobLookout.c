//------------------------------------------------------------------------------------------------
//! Crew robbery alarm and lookout feel (#5220, CN-2 of #5213). Two things the crew job adds to the
//! plain robbery:
//!   1. The dispatch call names the crew size ("Armed robbery in progress: 2 suspects"): the call
//!      the alarm company logs for the board carries a crew-size line instead of the bare offence.
//!   2. A lookout is warned once per approach when an on-duty officer enters the till's police
//!      radius. A lookout who carries a gang radio on the gang's band hears it as a radio call (the
//!      squelch, then "Cops coming!"); a lookout without one gets the toast. The holder hears
//!      nothing new: watching is the lookout's job.
//! The pure rules are here; LF_CrewRob wires them. LOGIC tested by LF_Test_CrewRobLookout.
//------------------------------------------------------------------------------------------------
class LF_CrewRobLookout
{
	static const string FEATURE = "CrewRob";
	static const string ROUTE_RADIO = "radio";
	static const string ROUTE_TOAST = "toast";
	//! The most crew sizes with a line of their own; a bigger crew reads as a large one.
	static const int NAMED_CREW_MAX = 4; // lf-fixed: the number of shipped suspect-count strings
	static const string KEY_MANY = "#LF-CrewRob_SuspectsMany";
	static const string RADIO_KEY = "#LF-CrewRob_PoliceRadio";
	static const float WARN_SECONDS = 4.0; // lf-fixed: toast length, as the rest of the crew job's toasts

	//------------------------------------------------------------------------------------------------
	//! The offence key the dispatch call carries for a crew of `crew`: a key per size up to
	//! NAMED_CREW_MAX, one for a larger crew, empty for a lone robber (no crew line).
	static string CrewOffenceKey(int crew)
	{
		if (crew < 2)
			return "";

		if (crew > NAMED_CREW_MAX)
			return KEY_MANY;

		if (crew == 2)
			return "#LF-CrewRob_Suspects2";

		if (crew == 3)
			return "#LF-CrewRob_Suspects3";

		return "#LF-CrewRob_Suspects4";
	}

	//------------------------------------------------------------------------------------------------
	//! How a lookout hears the warning: a radio call when a gang radio sits on the gang's band, else
	//! the toast.
	static string Route(bool onGangBand)
	{
		if (onGangBand)
			return ROUTE_RADIO;

		return ROUTE_TOAST;
	}

	//------------------------------------------------------------------------------------------------
	//! True when a radio's frequency and key are the band's. A gang with no band has nothing to be on.
	static bool OnBand(int frequency, string key, LF_GangRadioBand band)
	{
		if (!band || frequency <= 0 || key.IsEmpty())
			return false;

		return band.m_iFrequency == frequency && band.m_sKey == key;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the dispatch record names the crew size. The call has already gone out with the
	//! offence key; this puts the crew line on the record the board shows. \return True when changed.
	static bool NameCrew(LF_DispatchRecord record, int crew)
	{
		string key = CrewOffenceKey(crew);
		if (!record || key.IsEmpty())
			return false;

		record.m_sOffence = key;
		LF_Debug.Info(FEATURE, string.Format("dispatch call #%1 names the crew: %2 suspects", record.m_iSequence, crew));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: true when `body` carries a gang radio tuned to its gang's band. Finds the radio by its
	//! component, not by prefab, so a pack's radio counts the same.
	static bool HasGangRadioOnBand(IEntity body)
	{
		if (!body)
			return false;

		string characterId = LF_OrganizationPlayer.CharacterId(body);
		if (characterId.IsEmpty())
			return false;

		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
			return false;

		LF_GangRadioBand band = LF_GangRadio.Find(org.GetId());
		if (!band)
			return false;

		array<BaseRadioComponent> radios = {};
		LF_ServiceRadio.FindCarried(body, radios);
		foreach (BaseRadioComponent radio : radios)
		{
			if (LF_GangRadioTune.IsOnBand(radio, band))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: warn one lookout that an officer is coming, by radio or by toast.
	static void Warn(IEntity body)
	{
		if (!body)
			return;

		string route = Route(HasGangRadioOnBand(body));
		if (route == ROUTE_RADIO && DeliverRadio(body))
		{
			LF_Debug.Info(FEATURE, "lookout warned by gang radio: an officer is near the till");
			return;
		}

		LF_Utils.NotifyEntity(body, "#LF-CrewRob_PoliceNear", "#LF-CrewRob_Title", WARN_SECONDS);
		LF_Debug.Info(FEATURE, "lookout warned by toast: an officer is near the till");
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the squelch on the lookout's own client, then the "Cops coming!" line. False when the
	//! lookout has no controller to reach (the toast then takes over).
	protected static bool DeliverRadio(IEntity body)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return false;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
		if (playerId <= 0)
			return false;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!controller)
			return false;

		controller.LF_DeliverLookoutSquelch();
		LF_Utils.NotifyEntity(body, RADIO_KEY, "#LF-CrewRob_Title", WARN_SECONDS);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The squelch of the lookout's radio call, on the lookout's own controller: an Owner RPC reaches
//! that client only.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Server: play the radio squelch to this controller's player.
	void LF_DeliverLookoutSquelch()
	{
		if (GetGame().GetPlayerController() == this)
		{
			RpcDo_LF_LookoutSquelch();
			return;
		}

		Rpc(RpcDo_LF_LookoutSquelch);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the radio's chirp from the lookout's body, the same sound the officers' dispatch uses.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_LookoutSquelch()
	{
		IEntity body = GetControlledEntity();
		ResourceName project = LF_PoliceConfig.RadioSoundProject();
		string soundEvent = LF_PoliceConfig.RadioSoundEvent();
		if (!body || project.IsEmpty() || soundEvent.IsEmpty())
		{
			LF_Debug.Warn(LF_CrewRobLookout.FEATURE, "lookout squelch skipped: no body or no radio sound configured");
			return;
		}

		SCR_AudioSourceConfiguration config = new SCR_AudioSourceConfiguration();
		config.m_sSoundProject = project;
		config.m_sSoundEventName = soundEvent;
		config.m_vOffset = "0 1.2 0";
		SCR_SoundManagerModule.CreateAndPlayAudioSource(body, config);
	}
}
