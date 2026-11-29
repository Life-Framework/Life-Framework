//------------------------------------------------------------------------------------------------
//! "Take back to cell" (#5319, BB-7). The escort row on Character_Roleplay.et (LF_JailEscortArrestAction)
//! becomes this row on a body the server tracks as an escapee (LF_PrisonBreakTrack.IsEscapeeBody, the
//! replicated RplId list): the same officer, wanted and cuffed checks, then the server puts the
//! escapee straight back in the cell (LF_PrisonBreakTrack.TakeBackBody) instead of starting a walk.
//! Any other body keeps the plain escort.
modded class LF_JailEscortArrestAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity || !LF_PrisonBreakTrack.IsEscapeeBody(pOwnerEntity))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}

		if (LF_Systems.Refuses("Police", "LF_JailEscortArrestAction"))
			return;

		string refusal = LF_PrisonBreakTrack.TakeBackBody(pUserEntity, pOwnerEntity);
		if (refusal == LF_PrisonBreakTrack.REFUSE_NOT_ESCAPEE)
			super.PerformAction(pOwnerEntity, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (LF_PrisonBreakTrack.IsEscapeeBody(GetOwner()))
		{
			outName = "#LF-PrisonBreak_TakeBack";
			return true;
		}

		return super.GetActionNameScript(outName);
	}
}
