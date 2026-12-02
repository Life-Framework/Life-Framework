//------------------------------------------------------------------------------------------------
//! "Take a sack from the trunk" (#5397): beside "Load into the trunk" on the sold vehicles, shown while the shoulder is
//! free and the trunk holds a chain good. The first sack goes on the shoulder (LF_HaulSack.ServerTake), so a load
//! driven to a buyer or a processor walks the last metres the way it came. The server checks everything again.
class LF_VehicleUnloadAction : ScriptedUserAction
{
	protected LF_EHaulSackRefusal m_eLastRefusal;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return user && !LF_ShoulderCarry.Carried(user) && LF_HaulSack.FirstTrunkSack(GetOwner()) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_EHaulSackRefusal refusal = LF_HaulSack.CheckTake(user, GetOwner());
		if (refusal == LF_EHaulSackRefusal.NONE)
		{
			m_eLastRefusal = refusal;
			return true;
		}

		SetCannotPerformReason(LF_HaulSack.RefusalKey(refusal));
		if (refusal != m_eLastRefusal)
		{
			m_eLastRefusal = refusal;
			LF_Debug.Info(LF_HaulSack.FEATURE, "take offer refused on the client: " + typename.EnumToString(LF_EHaulSackRefusal, refusal));
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-HaulSack_Take";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_HaulSack.FEATURE, "take action performed without a vehicle or a user");
			return;
		}

		if (!Replication.IsServer())
			return;

		LF_HaulSack.ServerTake(pUserEntity, pOwnerEntity);
	}
}
