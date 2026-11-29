//------------------------------------------------------------------------------------------------
//! The shed of a hideout with the GARAGE perk (HO-5, #5300): its hideout id and the pad id of the
//! LF_VehicleSpawnPointComponent the parked car comes out on. The kit prefab (HO-9) carries it with an
//! RplComponent and the two action rows below.
class LF_HideoutGarageComponentClass : ScriptComponentClass
{
}

class LF_HideoutGarageComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, desc: "Hideout id of the site this shed belongs to (its door's hideout id).")]
	protected string m_sHideoutId;

	[Attribute("", UIWidgets.EditBox, desc: "Pad id of the vehicle spawn point the parked car comes out on.")]
	protected string m_sPadId;

	//------------------------------------------------------------------------------------------------
	string GetHideoutId()
	{
		return m_sHideoutId;
	}

	//------------------------------------------------------------------------------------------------
	string GetPadId()
	{
		return m_sPadId;
	}
}

//------------------------------------------------------------------------------------------------
enum LF_EHideoutGarageRow
{
	PARK,
	TAKE_OUT
}

//------------------------------------------------------------------------------------------------
//! "Park in the hidden garage" / "Take out" on the shed. The server decides; the player gets a toast.
class LF_HideoutGarageAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, "Which row this is", enums: ParamEnumArray.FromEnum(LF_EHideoutGarageRow))]
	protected LF_EHideoutGarageRow m_eRow;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled(LF_Hideout.SYSTEM))
			return false;

		return LF_Component<LF_HideoutGarageComponent>.Find(GetOwner()) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (m_eRow == LF_EHideoutGarageRow.TAKE_OUT)
			outName = "#LF-HideoutGarage_RowTakeOut";
		else
			outName = "#LF-HideoutGarage_RowPark";

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		LF_HideoutGarageComponent shed = LF_Component<LF_HideoutGarageComponent>.Find(pOwnerEntity);
		if (!shed)
		{
			LF_Debug.Error(LF_HideoutGarage.FEATURE, "garage row refused: the prop has no LF_HideoutGarageComponent");
			return;
		}

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn(LF_HideoutGarage.FEATURE, "garage row refused: the player is not at the shed");
			return;
		}

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		string characterId = LF_Hideout.CharacterIdOf(pUserEntity);
		string reasonKey;
		bool ok;
		if (m_eRow == LF_EHideoutGarageRow.TAKE_OUT)
		{
			string vehicleId;
			ok = LF_HideoutGarage.TakeOut(shed.GetHideoutId(), characterId, uid, pUserEntity, vehicleId, reasonKey);
		}
		else
		{
			string carId = LF_HideoutGarage.CarNear(pOwnerEntity, uid);
			ok = LF_HideoutGarage.Park(shed.GetHideoutId(), characterId, uid, carId, shed.GetPadId(), reasonKey);
		}

		LF_ENotificationType type = LF_ENotificationType.WARNING;
		if (ok)
			type = LF_ENotificationType.SUCCESS;

		PlayerManager players = GetGame().GetPlayerManager();
		if (players)
			LF_NotificationManagerComponent.NotifyPlayer(players.GetPlayerIdFromControlledEntity(pUserEntity), LF_HideoutGarage.TITLE, reasonKey, 5.0, type);
	}
}
