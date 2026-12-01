//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Police", description: "The prison zone (#5655): a circle the prisoners may not leave outside a break. The map draws it as a Restricted area")]
class LF_PrisonZoneComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! A placed prison zone (#5655). Registers its owner under the `prison` place kind (LF_Places), gives
//! the circle to LF_PrisonZone (the escape rule) and to the map as a gated area, which reads `Restricted`.
//! Core holds no coordinate: the pack's layer places the entity and sets the radius.
class LF_PrisonZoneComponent : ScriptComponent
{
	[Attribute("compound", UIWidgets.EditBox, "Place id of this zone (unique per prison)")]
	protected string m_sPlaceId;

	[Attribute("120", UIWidgets.EditBox, "Radius in metres, measured flat from the entity", params: "5 1000")]
	protected float m_fRadius;

	protected string m_sAreaName;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!LF_Places.Claim(LF_PrisonZone.PLACE_KIND, m_sPlaceId, owner))
			LF_Debug.Warn(LF_PrisonZone.FEATURE, string.Format("zone '%1' is not the first of its id; the first one stands", m_sPlaceId));

		LF_PrisonZone.AddZone(m_sPlaceId, owner.GetOrigin(), m_fRadius);

		LF_MapArea area = new LF_MapArea();
		area.m_sName = "prison-" + m_sPlaceId;
		area.m_eStyle = LF_MapAreaStyle.GATED;
		if (!LF_MapAreas.CircleOutline(owner.GetOrigin(), m_fRadius, LF_MapAreas.DEFAULT_SEGMENTS, area.m_aOutline))
		{
			LF_Debug.Error(LF_PrisonZone.FEATURE, string.Format("zone '%1' has no usable circle for the map (radius %2)", m_sPlaceId, m_fRadius));
			return;
		}

		LF_MapAreas.Register(area);
		m_sAreaName = area.m_sName;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		LF_PrisonZone.RemoveZone(m_sPlaceId);
		LF_Places.Unregister(LF_PrisonZone.PLACE_KIND, m_sPlaceId);
		if (!m_sAreaName.IsEmpty())
			LF_MapAreas.Unregister(m_sAreaName);

		super.OnDelete(owner);
	}
}
