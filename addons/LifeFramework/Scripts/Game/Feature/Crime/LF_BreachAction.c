//------------------------------------------------------------------------------------------------
//! Player actions for a configured breach target. Offer checks call CanArm / CanRepair only.
//! Wanted and the police notify live in LF_Breach.Arm, so a refreshed offer cannot fire them.
//------------------------------------------------------------------------------------------------
class LF_BreachArmAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Crime"))
			return false;

		return TargetComponent() != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_BreachTargetComponent target = TargetComponent();
		if (!target)
		{
			SetCannotPerformReason("#EL-Breach_NotConfigured");
			return false;
		}

		if (!target.CanArmForOffer())
		{
			SetCannotPerformReason("#EL-Breach_AlreadyOpen");
			return false;
		}

		if (!LF_Breach.HasCharge(user))
		{
			SetCannotPerformReason("#EL-Breach_NeedCharge");
			return false;
		}

		string heistRefusal = LF_HeistRun.ArmRefusal(target.GetTargetId(), LF_AccountReplication.GetPoliceOnDutyCount());
		if (!heistRefusal.IsEmpty())
		{
			SetCannotPerformReason(LF_Terms.Text(heistRefusal));
			return false;
		}

		// The cells of a two-layer jail wait for the outer door (replicated flag; the server decides in Arm).
		string jailRefusal = LF_JailBreak.OfferRefusal(target.GetTargetId());
		if (!jailRefusal.IsEmpty())
		{
			SetCannotPerformReason(jailRefusal);
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Crime", "LF_BreachArmAction"))
			return;

		if (!Replication.IsServer())
			return;

		LF_BreachTargetComponent target = LF_Component<LF_BreachTargetComponent>.Find(pOwnerEntity);
		if (!target)
		{
			LF_Debug.Error("Breach", "arm action: owner has no LF_BreachTargetComponent");
			return;
		}

		string playerUid = LF_Utils.GetPlayerUid(pUserEntity);
		if (playerUid.IsEmpty())
		{
			LF_Debug.Error("Breach", "arm action refused: player has no account id");
			return;
		}

		// A heist job's door waits for its police minimum (#3748); the server counts live.
		// Then the big-job lock (#4437): another big job running, or this one cooling down; the log names which (#4492).
		string heistWhy;
		string heistRefusal = LF_HeistRun.ArmRefusalWhy(target.GetTargetId(), LF_AccountReplication.CountPoliceOnDuty(), heistWhy);
		if (!heistRefusal.IsEmpty())
		{
			LF_Debug.Info(LF_HeistRun.FEATURE, string.Format("arm on %1 refused for %2: %3", target.GetTargetId(), playerUid, heistWhy));
			LF_Utils.NotifyEntity(pUserEntity, LF_Terms.Text(heistRefusal), "", 4.0);
			return;
		}

		// A job with a crew minimum (#5504) counts the starter's organization around them, once, here at the start.
		string crewWhy;
		string crewRefusal = LF_HeistRun.ArmCrewRefusal(target.GetTargetId(), pUserEntity, crewWhy);
		if (!crewRefusal.IsEmpty())
		{
			LF_Debug.Info(LF_HeistRun.FEATURE, string.Format("arm on %1 refused for %2: %3", target.GetTargetId(), playerUid, crewWhy));
			LF_Utils.NotifyEntity(pUserEntity, crewRefusal, "", 4.0);
			return;
		}

		LF_Breach.Arm(target.GetTargetId(), playerUid, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#EL-Breach_Arm";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected LF_BreachTargetComponent TargetComponent()
	{
		if (!GetOwner())
			return null;

		return LF_Component<LF_BreachTargetComponent>.Find(GetOwner());
	}
}

//------------------------------------------------------------------------------------------------
class LF_BreachRepairAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Crime"))
			return false;

		return TargetComponent() != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_BreachTargetComponent target = TargetComponent();
		if (!target)
		{
			SetCannotPerformReason("#EL-Breach_NotConfigured");
			return false;
		}

		if (!target.CanRepairForOffer(user))
		{
			SetCannotPerformReason(LF_Terms.Text("#EL-Breach_RepairDenied"));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Crime", "LF_BreachRepairAction"))
			return;

		if (!Replication.IsServer())
			return;

		LF_BreachTargetComponent target = LF_Component<LF_BreachTargetComponent>.Find(pOwnerEntity);
		if (!target)
		{
			LF_Debug.Error("Breach", "repair action: owner has no LF_BreachTargetComponent");
			return;
		}

		string playerUid = LF_Utils.GetPlayerUid(pUserEntity);
		if (playerUid.IsEmpty())
		{
			LF_Debug.Error("Breach", "repair action refused: player has no account id");
			return;
		}

		LF_Breach.Repair(target.GetTargetId(), playerUid);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#EL-Breach_Repair";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected LF_BreachTargetComponent TargetComponent()
	{
		if (!GetOwner())
			return null;

		return LF_Component<LF_BreachTargetComponent>.Find(GetOwner());
	}
}
