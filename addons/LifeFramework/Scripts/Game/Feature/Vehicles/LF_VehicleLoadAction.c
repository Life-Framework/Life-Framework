//------------------------------------------------------------------------------------------------
//! "Load into the trunk" (#5268): shown on a vehicle while the player carries a chain good on the shoulder.
//! The client check only words the offer; PerformAction runs on the server, which checks everything again
//! (LF_VehicleLoad.ServerLoad) and says a refusal in a toast.
class LF_VehicleLoadAction : ScriptedUserAction
{
	protected LF_EVehicleLoadRefusal m_eLastRefusal;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_VehicleLoad.IsChainGood(LF_ShoulderCarry.Carried(user));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_EVehicleLoadRefusal refusal = LF_VehicleLoad.Check(user, GetOwner());
		if (refusal == LF_EVehicleLoadRefusal.NONE)
		{
			m_eLastRefusal = refusal;
			return true;
		}

		SetCannotPerformReason(LF_VehicleLoad.RefusalKey(refusal));
		if (refusal != m_eLastRefusal)
		{
			m_eLastRefusal = refusal;
			LF_Debug.Info(LF_VehicleLoad.FEATURE, "offer refused on the client: " + LF_VehicleLoad.RefusalText(refusal, GetOwner()));
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-VehicleLoad_Load";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_VehicleLoad.FEATURE, "load action performed without a vehicle or a user");
			return;
		}

		if (!Replication.IsServer())
			return;

		LF_VehicleLoad.ServerLoad(pUserEntity, pOwnerEntity);
	}
}
