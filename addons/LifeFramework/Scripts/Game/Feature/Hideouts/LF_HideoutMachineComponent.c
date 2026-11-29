//------------------------------------------------------------------------------------------------
//! Marks a station as a hideout machine. An ItemProcessor (LF_ProcessAction) or a chain station
//! (LF_ChainStationComponent) runs only when LF_HideoutPerkStation.Allows says so: with no required perk
//! the player's organization owns this hideout and has the processing upgrade; with PRESS (HO-6, #5302)
//! any member of the holding organization works it, no upgrade bought, when the hideout's perk is PRESS.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Hideouts", description: "Processing machine of an organization hideout.")]
class LF_HideoutMachineComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_HideoutMachineComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Hideout id (the layer sets it; empty uses the organization hideout) this machine belongs to.")]
	protected string m_sHideoutId;

	[Attribute("0", UIWidgets.ComboBox, "Perk the hideout must offer for this machine to run on it. NONE keeps the processing-upgrade rule; PRESS opens it to every holder and refuses everyone else.", "", ParamEnumArray.FromEnum(LF_EHideoutPerk))]
	protected LF_EHideoutPerk m_eRequiredPerk;

	//------------------------------------------------------------------------------------------------
	string GetHideoutId()
	{
		if (!m_sHideoutId.IsEmpty())
			return m_sHideoutId;

		return LF_Hideout.OrgHideoutId();
	}

	//------------------------------------------------------------------------------------------------
	LF_EHideoutPerk GetRequiredPerk()
	{
		return m_eRequiredPerk;
	}

	//------------------------------------------------------------------------------------------------
	//! Test and setup seam: a machine built from a fixture prefab has no layer to fill the attributes.
	void Configure(string hideoutId, LF_EHideoutPerk requiredPerk)
	{
		m_sHideoutId = hideoutId;
		m_eRequiredPerk = requiredPerk;
	}
}
