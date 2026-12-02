//------------------------------------------------------------------------------------------------
//! Turf notices on the gang radio (TU-4, #5681, turf chapter #5645). A gang hears its turf news on its
//! own band, one line per event and only the gang the event is about:
//!   RAISING  a rival has begun raising at the gang's held pole: 30 minutes to answer (the holder)
//!   RAISED   the gang raised a pole (the new holder)
//!   LOST     a rival raised the gang's pole (the old holder)
//!   TAX      the day's street tax landed in the gang's fund (NoticeTax, called by the tax card)
//! The raise and the loss come from LF_OnTurfPoleRaised on the bus; the start of a rival's raise has no
//! event, so a light poll reads the pole's scoring state (LF_TurfPoles.StateOf). A member who carries a gang
//! radio tuned to the band hears the squelch and the line; a member with no radio on the band hears nothing
//! (watching the channel is the radio's job). Server only. Nothing here is saved: a notice is spoken once.
//! Started by the game mode at boot (#5907: a fresh server has no band save to start it) and again,
//! idempotently, with the gang bands (LF_GangRadio.Bands).
//------------------------------------------------------------------------------------------------
class LF_GangRadioTurf
{
	static const string FEATURE = "GangRadio";
	static const string KIND_RAISING = "raising";
	static const string KIND_RAISED = "raised";
	static const string KIND_LOST = "lost";
	static const string KIND_TAX = "tax";
	static const string KEY_RAISING = "#LF-GangRadioTurf_Raising";
	static const string KEY_RAISED = "#LF-GangRadioTurf_Raised";
	static const string KEY_LOST = "#LF-GangRadioTurf_Lost";
	static const string KEY_TAX = "#LF-GangRadioTurf_Tax";
	static const string TITLE_KEY = "#LF-GangRadioTurf_Title";
	static const int POLL_MS = 5000;	// lf-fixed: as the pole sweep it reads
	static const float LINE_SECONDS = 6.0;	// lf-fixed: toast length of a radio line

	protected static ref LF_GangRadioTurfListener s_Listener;
	protected static ref array<string> s_aSent;
	protected static ref map<string, string> s_mWarned;
	protected static bool s_bPolling;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		StopPoll();
		if (s_Listener)
			LF_EventBus.Unsubscribe(LF_OnTurfPoleRaised, s_Listener);

		s_Listener = null;
		s_aSent = null;
		s_mWarned = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: subscribes the raise listener and starts the poll. Idempotent.
	static void Watch()
	{
		if (!Replication.IsServer())
			return;

		if (!s_Listener)
			s_Listener = new LF_GangRadioTurfListener();

		// The bus warns on a second Subscribe of one instance, and a bus reset drops the listener while
		// s_Listener lives on, so ask the bus.
		if (!LF_EventBus.IsSubscribed(LF_OnTurfPoleRaised, s_Listener))
			LF_EventBus.Subscribe(LF_OnTurfPoleRaised, s_Listener);

		StartPoll();
	}

	//------------------------------------------------------------------------------------------------
	protected static void StartPoll()
	{
		if (s_bPolling || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bPolling = true;
		GetGame().GetCallqueue().CallLater(Poll, POLL_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void StopPoll()
	{
		if (s_bPolling && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Poll);

		s_bPolling = false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Poll()
	{
		s_bPolling = false;
		array<IEntity> poles = {};
		LF_Places.FindAll(LF_TurfPoles.PLACE_KIND, poles);
		foreach (IEntity pole : poles)
		{
			LF_TurfPoleComponent component = LF_TurfPoleComponent.Cast(pole.FindComponent(LF_TurfPoleComponent));
			if (component)
				CheckPole(component.GetPoleId());
		}

		StartPoll();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: reads one pole's state; the first sweep a rival gang's raise has progress against the
	//! holder tells the holder, once per challenger until the progress is gone. \return True when a line went out.
	static bool CheckPole(string poleId)
	{
		if (poleId.IsEmpty())
			return false;

		if (!s_mWarned)
			s_mWarned = new map<string, string>();

		LF_SiteHoldState state = LF_TurfPoles.StateOf(poleId);
		if (!state || state.m_sCapturerOrgId.IsEmpty() || state.m_fCaptureProgress <= 0 || state.m_sCapturerOrgId == state.m_sHolderOrgId)
		{
			s_mWarned.Remove(poleId);
			return false;
		}

		if (state.m_sHolderOrgId.IsEmpty() || s_mWarned.Get(poleId) == state.m_sCapturerOrgId)
			return false;

		s_mWarned.Set(poleId, state.m_sCapturerOrgId);
		return Notice(state.m_sHolderOrgId, KIND_RAISING, poleId);
	}

	//------------------------------------------------------------------------------------------------
	//! The key of the line for an event kind; "" for an unknown kind.
	static string KeyFor(string kind)
	{
		if (kind == KIND_RAISING)
			return KEY_RAISING;

		if (kind == KIND_RAISED)
			return KEY_RAISED;

		if (kind == KIND_LOST)
			return KEY_LOST;

		if (kind == KIND_TAX)
			return KEY_TAX;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the raise listener's work. The new holder hears RAISED; the old holder, when there was
	//! one and it is another gang, hears LOST.
	static void OnRaised(string poleId, string fromOrgId, string toOrgId)
	{
		if (!toOrgId.IsEmpty())
			Notice(toOrgId, KIND_RAISED, poleId);

		if (!fromOrgId.IsEmpty() && fromOrgId != toOrgId)
			Notice(fromOrgId, KIND_LOST, poleId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the day's street tax landed in the gang's fund. Called by the street tax once a day per held
	//! pole with what it paid. \return True when the line went out.
	static bool NoticeTax(string orgId, string poleId, int amount)
	{
		if (amount <= 0)
			return false;

		return Notice(orgId, KIND_TAX, poleId, amount.ToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one line of `kind` to the gang `orgId` and no other. Records it, then speaks it to every
	//! online member with a radio on the band. \return True when the line was sent (known kind and gang).
	static bool Notice(string orgId, string kind, string poleId, string arg = "")
	{
		string key = KeyFor(kind);
		if (orgId.IsEmpty() || key.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("turf notice refused org=%1 kind=%2", orgId, kind));
			return false;
		}

		if (!s_aSent)
			s_aSent = {};

		s_aSent.Insert(Row(orgId, kind, poleId));
		if (arg.IsEmpty() && kind == KIND_RAISING)
			arg = (LF_TurfPoles.RAISE_SECONDS / 60).ToString();

		int heard = Speak(orgId, key, arg);
		LF_Debug.Info(FEATURE, string.Format("turf notice org=%1 kind=%2 pole=%3 heard=%4", orgId, kind, poleId, heard));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Row(string orgId, string kind, string poleId)
	{
		return orgId + "|" + kind + "|" + poleId;
	}

	//------------------------------------------------------------------------------------------------
	//! Lines sent to `orgId` of `kind` (any pole) since the last reset; an empty kind counts them all.
	static int SentTo(string orgId, string kind = "")
	{
		if (!s_aSent)
			return 0;

		int count = 0;
		foreach (string row : s_aSent)
		{
			array<string> parts = {};
			row.Split("|", parts, false);
			if (parts.Count() < 2 || parts[0] != orgId)
				continue;

			if (kind.IsEmpty() || parts[1] == kind)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Every line sent since the last reset.
	static int SentTotal()
	{
		if (!s_aSent)
			return 0;

		return s_aSent.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the squelch and the toast to each online member of the gang who carries a radio on the band.
	//! \return How many members heard it.
	protected static int Speak(string orgId, string key, string arg)
	{
		LF_Organization org = LF_OrganizationManager.Get(orgId);
		LF_GangRadioBand band = LF_GangRadio.Find(orgId);
		if (!org || !band)
			return 0;

		LF_OrganizationRecord snapshot = org.ToRecord();
		if (!snapshot || !snapshot.m_aMembers)
			return 0;

		int heard = 0;
		foreach (LF_OrganizationMemberRecord member : snapshot.m_aMembers)
		{
			if (!member)
				continue;

			IEntity body = LF_OrgReplication.FindOnline(member.m_sCharacterId);
			if (!body || !OnBand(body, band))
				continue;

			Squelch(body);
			LF_Utils.NotifyEntity(body, key, TITLE_KEY, LINE_SECONDS, arg);
			heard++;
		}

		return heard;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool OnBand(IEntity body, LF_GangRadioBand band)
	{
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
	//! The radio chirp on the member's own client (the lookout's squelch). Quiet when no controller.
	protected static void Squelch(IEntity body)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
		if (playerId <= 0)
			return;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (controller)
			controller.LF_DeliverLookoutSquelch();
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber: a pole changed holder, so the gangs it concerns hear it.
class LF_GangRadioTurfListener : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnTurfPoleRaised raised = LF_OnTurfPoleRaised.Cast(busEvent);
		if (!raised)
			return false;

		LF_GangRadioTurf.OnRaised(raised.m_sPoleId, raised.m_sFromOrgId, raised.m_sToOrgId);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_GangRadioTurf's statics (LF_StaticReset finds it by reflection).
class LF_GangRadioTurf_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_GangRadioTurf";
	}

	override void Apply()
	{
		LF_GangRadioTurf.ResetStatics();
	}
}
