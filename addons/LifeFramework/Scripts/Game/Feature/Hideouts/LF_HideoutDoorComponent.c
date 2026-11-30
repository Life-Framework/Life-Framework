//------------------------------------------------------------------------------------------------
//! Binds a placed door to a hideout id. Members of the owning organization unlock
//! it through the existing door action. This component does not add an action. It carries the
//! owner's name (the server writes it, clients read it) so the door can say whose it is (#934).
//------------------------------------------------------------------------------------------------
enum LF_EHideoutDoorView
{
	//! The viewer belongs to the owning organization.
	MEMBER,
	//! An organization holds the yard and the viewer is not in it.
	MEMBERS_ONLY,
	//! No organization holds the yard.
	UNOWNED
}

//------------------------------------------------------------------------------------------------
//! Pure wording rules of the hideout door: what it is to this viewer, what the prompt reads and
//! why it refuses. The door action applies them on client and server alike.
class LF_HideoutDoorRules
{
	//------------------------------------------------------------------------------------------------
	//! \param ownerOrgId The organization written on the door's lock; empty when nobody holds the yard.
	//! \param viewerOrgId The organization the viewer belongs to; empty when none.
	static LF_EHideoutDoorView View(string ownerOrgId, string viewerOrgId)
	{
		if (ownerOrgId.IsEmpty())
			return LF_EHideoutDoorView.UNOWNED;

		if (viewerOrgId == ownerOrgId)
			return LF_EHideoutDoorView.MEMBER;

		return LF_EHideoutDoorView.MEMBERS_ONLY;
	}

	//------------------------------------------------------------------------------------------------
	//! Key of the prompt on a locked door: "Open" for a member, "Members only (<org>)" for everyone else.
	static string LabelKey(LF_EHideoutDoorView view, string ownerName)
	{
		if (view == LF_EHideoutDoorView.MEMBER)
			return "#LF-Hideout_Open";

		if (view == LF_EHideoutDoorView.UNOWNED)
			return "#LF-Hideout_Unowned";

		if (ownerName.IsEmpty())
			return "#LF-Hideout_MembersOnlyPlain";

		return "#LF-Hideout_MembersOnly";
	}

	//------------------------------------------------------------------------------------------------
	//! Key of the refusal under the prompt; empty for a member.
	static string ReasonKey(LF_EHideoutDoorView view, string ownerName)
	{
		if (view == LF_EHideoutDoorView.MEMBER)
			return string.Empty;

		if (view == LF_EHideoutDoorView.UNOWNED)
			return "#LF-Hideout_UnownedReason";

		if (ownerName.IsEmpty())
			return "#EL-Hideout_NotMember";

		return "#LF-Hideout_MembersOnlyReason";
	}

	//------------------------------------------------------------------------------------------------
	//! The prompt, translated, with the organization's name filled in.
	static string Label(LF_EHideoutDoorView view, string ownerName)
	{
		return WidgetManager.Translate(LabelKey(view, ownerName), ownerName);
	}

	//------------------------------------------------------------------------------------------------
	//! The refusal, translated, with the organization's name filled in.
	static string Reason(LF_EHideoutDoorView view, string ownerName)
	{
		string key = ReasonKey(view, ownerName);
		if (key.IsEmpty())
			return key;

		return LF_Terms.Text(key, ownerName);
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Hideouts", description: "Door of an organization hideout.")]
class LF_HideoutDoorComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_HideoutDoorComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Hideout id (the layer sets it; empty uses the entity name). The owning organization id is written onto the lock.")]
	protected string m_sHideoutId;

	[Attribute("0", UIWidgets.CheckBox, desc: "A hideout an organization can lease at the desk as its base. Any number per map; the first is where contraband starts from.")]
	protected bool m_bOrganizationHideout;

	[Attribute("0", UIWidgets.ComboBox, desc: "The one perk this site offers its holder (#5291). On an organization hideout the lessee has it; on any other door (a contested site, #5322) whoever holds the site by capture has it. Never saved.", enums: ParamEnumArray.FromEnum(LF_EHideoutPerk))]
	protected LF_EHideoutPerk m_ePerk;

	//! Name of the owning organization: written by the server (LF_Hideout.PushLock), read by clients.
	[RplProp()]
	protected string m_sOwnerName;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		LF_Hideout.BindDoor(GetHideoutId(), owner);
		if (m_bOrganizationHideout)
			LF_Hideout.MarkBaseDoor(GetHideoutId(), owner, m_ePerk);
		else if (m_ePerk != LF_EHideoutPerk.NONE)
			LF_Hideout.MarkPerkDoor(GetHideoutId(), owner, m_ePerk);	// #5322: a contested site's perk, held by capture
	}

	//------------------------------------------------------------------------------------------------
	//! The perk attribute; LF_HideoutRegistry.PerkOf is the answer for a site.
	LF_EHideoutPerk GetPerk()
	{
		return m_ePerk;
	}

	//------------------------------------------------------------------------------------------------
	string GetHideoutIdAttribute()
	{
		return GetHideoutId();
	}

	//------------------------------------------------------------------------------------------------
	string GetOwnerName()
	{
		return m_sOwnerName;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only; a changed name is bumped once.
	void SetOwnerName(string name)
	{
		if (!Replication.IsServer() || m_sOwnerName == name)
			return;

		m_sOwnerName = name;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	string GetHideoutId()
	{
		if (!m_sHideoutId.IsEmpty())
			return m_sHideoutId;

		if (GetOwner())
			return GetOwner().GetName();

		return "";
	}
}
