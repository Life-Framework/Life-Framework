[ComponentEditorProps(category: "LifeFramework/Jobs", description: "Supply depot: where a hauler takes the lighthouse supply crate (#5299)")]
class LF_SupplyDepotComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! The supply depot (#5299). Registers its owner with LF_Places as kind `supply_depot`, so a reader finds
//! it by component, never by name or coordinate. The prop that carries it also carries the take row.
class LF_SupplyDepotComponent : ScriptComponent
{
	[Attribute("depot", UIWidgets.EditBox, "Supply depot: the place id (unique per depot)")]
	protected string m_sPlaceId;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		LF_Places.Claim(LF_SupplyRun.DEPOT_KIND, m_sPlaceId, owner);
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Jobs", description: "Lighthouse drop spot: where a hauler hands in the supply crate (#5299)")]
class LF_SupplyDropComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! A lighthouse's drop spot (#5299). Registers its owner as kind `lighthouse_drop` under the lighthouse's
//! place id, the id of a site row in the supply run config. WW-20 places one by each keeper's cottage.
class LF_SupplyDropComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, "Lighthouse drop spot: the lighthouse's place id, as the supply run config names it")]
	protected string m_sPlaceId;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		LF_Places.Claim(LF_SupplyRun.DROP_KIND, m_sPlaceId, owner);
	}
}

//------------------------------------------------------------------------------------------------
//! "Take a supply crate" on the depot prop. Runs on the server like any world action.
class LF_SupplyRunTakeAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled(LF_CivilianJob.SYSTEM))
			return false;

		IEntity owner = GetOwner();
		return owner && owner.FindComponent(LF_SupplyDepotComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-SupplyRun_Take";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity || !LF_NetworkUtils.ShouldApplyAction(pOwnerEntity))
			return;

		string refusal = LF_SupplyRun.Take(pUserEntity, pOwnerEntity);
		if (!refusal.IsEmpty())
		{
			LF_Utils.NotifyEntity(pUserEntity, refusal, "", 4.0);
			return;
		}

		LF_Utils.NotifyEntity(pUserEntity, "#LF-SupplyRun_Took", "", 4.0);
	}
}

//------------------------------------------------------------------------------------------------
//! "Hand in the supply crate" on a lighthouse drop spot.
class LF_SupplyRunDeliverAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled(LF_CivilianJob.SYSTEM))
			return false;

		IEntity owner = GetOwner();
		return owner && owner.FindComponent(LF_SupplyDropComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-SupplyRun_Deliver";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity || !LF_NetworkUtils.ShouldApplyAction(pOwnerEntity))
			return;

		int paid;
		string siteName;
		string refusal = LF_SupplyRun.Deliver(pUserEntity, pOwnerEntity, paid, siteName);
		if (!refusal.IsEmpty())
		{
			LF_Utils.NotifyEntity(pUserEntity, refusal, "", 4.0, siteName);
			return;
		}

		LF_Utils.NotifyEntity(pUserEntity, "#LF-SupplyRun_Paid", "", 5.0, paid.ToString());
	}
}
