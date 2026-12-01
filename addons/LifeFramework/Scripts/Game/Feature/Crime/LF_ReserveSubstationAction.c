//------------------------------------------------------------------------------------------------
//! The substation switch's action row (RV-15, #5711): "Pull the breakers" on the breaker cabinet
//! calls LF_ReserveSubstation.Cut on the server. The cut itself (prep only, once per run) and its
//! refusals live in LF_ReserveSubstation; this class only carries the press and tells the player
//! why nothing happened.
//------------------------------------------------------------------------------------------------
class LF_ReserveSubstationCutAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	//! The toast key for a refusal code from LF_ReserveSubstation.Refuse; "" for an unknown code.
	static string RefusalKey(string refusal)
	{
		if (refusal == LF_ReserveSubstation.REFUSE_NOT_PREP)
			return "#LF-ReserveSubstation_NotPrep";

		if (refusal == LF_ReserveSubstation.REFUSE_CUT)
			return "#LF-ReserveSubstation_AlreadyCut";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one press of the switch at \p now. Returns the toast key to show the user: the
	//! success line when the line was cut, the refusal line when it was not.
	static string Press(int now)
	{
		string refusal = LF_ReserveSubstation.Refuse(now);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(LF_ReserveSubstation.FEATURE, string.Format("substation switch pressed, refused: %1", refusal));
			return RefusalKey(refusal);
		}

		if (!LF_ReserveSubstation.Cut(now))
			return string.Empty;

		return "#LF-ReserveSubstation_Cut";
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Crime");
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-ReserveSubstation_Action";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Crime", "LF_ReserveSubstationCutAction"))
			return;

		if (!Replication.IsServer())
			return;

		string key = Press(LF_BigJobLock.Now());
		if (!key.IsEmpty())
			LF_Utils.NotifyEntity(pUserEntity, key, "#LF-ReserveSubstation_Title", 5.0);
	}
}
