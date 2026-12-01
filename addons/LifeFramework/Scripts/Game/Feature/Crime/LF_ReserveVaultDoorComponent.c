//------------------------------------------------------------------------------------------------
//! Marks a breach target as the reserve depot's outer door (RV-5). The door prefab also carries an
//! LF_BreachTargetComponent; this component only tells LF_ReserveVault which target id is the door,
//! so core script holds no door name. The charge's fuse comes from the reserve_door safe type row.
[ComponentEditorProps(category: "LifeFramework/Feature/Crime", description: "The reserve depot's outer door: opens only in the breach phase of the reserve run.")]
class LF_ReserveVaultDoorComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_ReserveVaultDoorComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "The door's breach target id. Empty uses the entity name.")]
	protected string m_sDoorId;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		string doorId = GetDoorId();
		if (doorId.IsEmpty())
		{
			LF_Debug.Error(LF_ReserveVault.FEATURE, "reserve door has no id and the entity is unnamed");
			return;
		}

		LF_ReserveVault.RegisterDoor(doorId);
	}

	//------------------------------------------------------------------------------------------------
	string GetDoorId()
	{
		if (!m_sDoorId.IsEmpty())
			return m_sDoorId;

		if (GetOwner())
			return GetOwner().GetName();

		return "";
	}
}
