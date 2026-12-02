//------------------------------------------------------------------------------------------------
//! LF_TurfPoleComponent.c: marks a gang's turf pole on a village square (#5678, turf chapter #5645).
//! The pole registers with LF_Places under kind `turf-pole` and its village id, and starts the server
//! sweep (LF_TurfPoles). No coordinates live in script: the pack's pole prop carries the id and radius.
//! The sweep publishes the pole's status to every machine (#5682 follow-up): the holder's name and a
//! raise's progress in steps of 10%, two RplProps bumped only when one changes, so the status row
//! (LF_TurfPoleStatusAction) and the police take-down row (LF_TurfTakeDownAction) read them on a client
//! and a late joiner gets them from the initial state. The holder's gang flag rides the same bump (m_iFlag):
//! each rendering machine hides the prefab's plain cloth and stands the gang flag (LF_SiteFlagCloth).
[ComponentEditorProps(category: "LifeFramework/Feature/Sites", description: "A turf pole a gang raises and holds on a village square.")]
class LF_TurfPoleComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_TurfPoleComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Turf id of this pole, usually the village id (meaux, levie). Saved; never rename a shipped one.")]
	protected string m_sPoleId;

	[Attribute("30", UIWidgets.Slider, desc: "Metres around the pole in which a gang's members raise or hold it.", params: "5 150 1")]
	protected float m_fRadius;

	[Attribute("200", UIWidgets.Slider, desc: "Metres around the pole that are its village: an illicit sale inside pays the holder street tax (LF_StreetTax).", params: "10 600 5")]
	protected float m_fTaxRadius;

	//! The holding organisation's name, "" while the pole is unheld. Server-set by the sweep.
	[RplProp()]
	protected string m_sHolderName;

	//! A rival's raise progress in percent, in steps of 10 (0 while nobody raises). Server-set.
	[RplProp()]
	protected int m_iRaisePct;

	//! The holder's flag, 1 to LF_OrgFlags.COUNT, LF_OrgFlags.NONE while unheld (the plain white cloth). Server-set.
	[RplProp(onRplName: "OnFlagReplicated")]
	protected int m_iFlag;

	//! The pole's cloth on this machine: the holder's flag, or the prefab's plain cloth for NONE. Local decoration.
	protected ref LF_SiteFlagCloth m_Cloth = new LF_SiteFlagCloth();

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
		if (m_sPoleId.IsEmpty())
		{
			LF_Debug.Error(LF_TurfPoles.FEATURE, "turf pole without an id: not registered");
			return;
		}

		if (!LF_Places.Register(LF_TurfPoles.PLACE_KIND, m_sPoleId, owner))
			return;

		LF_TurfPoles.Start();
	}

	//------------------------------------------------------------------------------------------------
	//! After the world places the pole's cloth child: a machine that joins late reads the replicated flag
	//! from the initial state and shows it here (the callback may have run before the cloth existed).
	override void EOnInit(IEntity owner)
	{
		if (!GetGame() || !GetGame().InPlayMode())
			return;

		if (GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(ShowCloth, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(ShowCloth);

		m_Cloth.Clear();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! A client: the replicated flag arrived or changed.
	protected void OnFlagReplicated()
	{
		ShowCloth();
	}

	//------------------------------------------------------------------------------------------------
	//! Fly the current flag on this machine's pole; a dedicated server has no cloth to show.
	protected void ShowCloth()
	{
		if (RplSession.Mode() == RplMode.Dedicated || !GetGame() || !GetGame().GetWorkspace())
			return;

		if (m_Cloth.GetShown() != m_iFlag)
			LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("turf pole %1 cloth shows flag %2", m_sPoleId, m_iFlag));

		m_Cloth.Show(GetOwner(), m_iFlag);
	}

	//------------------------------------------------------------------------------------------------
	string GetPoleId()
	{
		return m_sPoleId;
	}

	//------------------------------------------------------------------------------------------------
	//! The pole's radius: the pack's pole table row for this id (LF_SitesConfig rule keyed by the
	//! pole id) when it has one, else the prop's attribute.
	float GetRadius()
	{
		LF_SiteSettings settings = LF_SitesConfig.For(m_sPoleId);
		if (settings.m_bConfigured)
			return settings.m_iRadius;

		return m_fRadius;
	}

	//------------------------------------------------------------------------------------------------
	//! Metres of the pole's village for the street tax (LF_StreetTax).
	float GetTaxRadius()
	{
		return m_fTaxRadius;
	}

	//------------------------------------------------------------------------------------------------
	//! Replicated: the holder's name, "" while unheld.
	string GetHolderName()
	{
		return m_sHolderName;
	}

	//------------------------------------------------------------------------------------------------
	//! Replicated: a raise's progress in percent (steps of 10), 0 while nobody raises.
	int GetRaisePct()
	{
		return m_iRaisePct;
	}

	//------------------------------------------------------------------------------------------------
	//! Replicated: the flag the pole flies, LF_OrgFlags.NONE while unheld.
	int GetFlag()
	{
		return m_iFlag;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure over the register: the flag of a hold state's holder, NONE for no state, no holder or a holder
	//! that is not on the register.
	static int FlagOfState(LF_SiteHoldState state)
	{
		if (!state || state.m_sHolderOrgId.IsEmpty())
			return LF_OrgFlags.NONE;

		return LF_OrgFlags.FlagOf(state.m_sHolderOrgId);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the raise progress of a hold state in percent, floored to a step of 10, so a 30-minute
	//! raise bumps the pole ten times, not every sweep. 0 while nobody but the holder is there.
	static int RaisePctOf(LF_SiteHoldState state, float raiseSeconds)
	{
		if (!state || state.m_sCapturerOrgId.IsEmpty() || state.m_sCapturerOrgId == state.m_sHolderOrgId || raiseSeconds <= 0)
			return 0;

		int tenths = Math.Floor(state.m_fCaptureProgress * 10 / raiseSeconds);
		return LF_Utils.ClampInt(tenths * 10, 0, 100);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: publish the pole's status from its hold state; bumps only when it changed.
	void PublishState(LF_SiteHoldState state)
	{
		if (!Replication.IsServer())
			return;

		string holderName;
		if (state && !state.m_sHolderOrgId.IsEmpty())
		{
			LF_Organization org = LF_OrganizationManager.Get(state.m_sHolderOrgId);
			if (org)
				holderName = org.GetName();
		}

		int pct = RaisePctOf(state, LF_TurfPoles.RAISE_SECONDS);
		// A gang founded in this session has no flag row until a load or a pick at the wall: it takes the
		// first free one now, so its pole never flies the plain cloth for a holder.
		if (state && !holderName.IsEmpty())
			LF_OrgFlags.Ensure(state.m_sHolderOrgId);

		int flag = FlagOfState(state);
		if (holderName == m_sHolderName && pct == m_iRaisePct && flag == m_iFlag)
			return;

		m_sHolderName = holderName;
		m_iRaisePct = pct;
		m_iFlag = flag;
		Replication.BumpMe();
		LF_Debug.Info(LF_TurfPoles.FEATURE, string.Format("turf pole %1 status holder='%2' raise=%3 pct flag=%4", m_sPoleId, holderName, pct, flag));
		// A RplProp callback never runs on the server: a listen host's own player shows the cloth here.
		ShowCloth();
	}
}
