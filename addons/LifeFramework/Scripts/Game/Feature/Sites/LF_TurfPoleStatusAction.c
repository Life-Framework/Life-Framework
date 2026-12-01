//------------------------------------------------------------------------------------------------
//! The status row on a turf pole (#5682 follow-up): "Turf: unclaimed", "Turf: held by <gang>" or
//! "Turf: raising, 40%", read from the pole's replicated status (LF_TurfPoleComponent), so every player
//! can tell who holds the village and whether a raise is under way. Pressing it shows how a pole is
//! raised. Raising itself is presence (LF_TurfPoles): a gang stands at the pole, no action needed.
//! The row changes nothing, so it runs on the acting machine only.
class LF_TurfPoleStatusAction : ScriptedUserAction
{
	protected LF_TurfPoleComponent m_Pole;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		if (pOwnerEntity)
			m_Pole = LF_TurfPoleComponent.Cast(pOwnerEntity.FindComponent(LF_TurfPoleComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the row's key and its argument for a replicated status. A raise under way wins over the
	//! holder, because that is what the people at the pole are waiting on.
	static string StatusKey(string holderName, int raisePct, out string arg)
	{
		arg = "";
		if (raisePct > 0)
		{
			arg = raisePct.ToString() + "%";
			return "#LF-TurfPole_StatusRaising";
		}

		if (!holderName.IsEmpty())
		{
			arg = holderName;
			return "#LF-TurfPole_StatusHeld";
		}

		return "#LF-TurfPole_StatusUnclaimed";
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return user != null && m_Pole != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Pole)
			return false;

		string arg;
		string key = StatusKey(m_Pole.GetHolderName(), m_Pole.GetRaisePct(), arg);
		outName = LF_Terms.Text(key, arg);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity || pUserEntity != LF_Utils.GetLocalCharacter())
			return;

		LF_Utils.Notify(LF_Terms.Text("#LF-TurfPole_HowTo"), "#LF-TurfPole_Title", 6.0);
	}
}
