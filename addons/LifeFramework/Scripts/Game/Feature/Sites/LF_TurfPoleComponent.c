//------------------------------------------------------------------------------------------------
//! LF_TurfPoleComponent.c: marks a gang's turf pole on a village square (#5678, turf chapter #5645).
//! The pole registers with LF_Places under kind `turf-pole` and its village id, and starts the server
//! sweep (LF_TurfPoles). No coordinates live in script: the pack's pole prop carries the id and radius.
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

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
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
}
