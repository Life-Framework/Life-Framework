//------------------------------------------------------------------------------------------------
//! A marked landing pad (WW-13, #5290): registers its prop in LF_Places under kind "LandingPad", one id per
//! entity, so the landing rule finds pads by component and never by coordinates (a pack on another map places
//! the prop where it likes). The first pad placed starts the rule's server tick.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Vehicles", description: "Marks this prop as a landing pad: a helicopter may land within 20 m of it inside a town zone.")]
class LF_LandingPadComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_LandingPadComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!owner)
			return;

		LF_Places.Register(LF_LandingRule.KIND_PAD, owner.GetID().ToString(), owner);
		LF_LandingRule.Ensure();
	}
}
