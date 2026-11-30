//------------------------------------------------------------------------------------------------
//! "Fill a sack with 10 Iron Ore" (#5397): on a producing rock (the iron and coal rocks), shown while the shoulder is
//! free. The miner's own loose pieces go into a new sack, which goes on the shoulder (LF_HaulSack.ServerFill). The
//! client check only words the offer; PerformAction runs on the server, which checks everything again.
class LF_SackFillAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "The chain sack this rock fills (LF_OreSack, LF_CoalSack); empty hides the action", "et")]
	protected ResourceName m_SackPrefab;

	protected LF_EHaulSackRefusal m_eLastRefusal;

	//------------------------------------------------------------------------------------------------
	ResourceName GetSackPrefab()
	{
		return m_SackPrefab;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return !m_SackPrefab.IsEmpty() && user && !LF_ShoulderCarry.Carried(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_EHaulSackRefusal refusal = LF_HaulSack.CheckFill(user, m_SackPrefab);
		if (refusal == LF_EHaulSackRefusal.NONE)
		{
			m_eLastRefusal = refusal;
			return true;
		}

		int needed;
		ResourceName content = LF_HaulSack.PrefabContent(m_SackPrefab, needed);
		SetCannotPerformReason(LF_Terms.Text(LF_HaulSack.RefusalKey(refusal), needed.ToString(), WidgetManager.Translate(LF_ShopManagerComponent.ResolveDisplayName(content))));
		if (refusal != m_eLastRefusal)
		{
			m_eLastRefusal = refusal;
			LF_Debug.Info(LF_HaulSack.FEATURE, "fill offer refused on the client: " + typename.EnumToString(LF_EHaulSackRefusal, refusal));
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		int needed;
		ResourceName content = LF_HaulSack.PrefabContent(m_SackPrefab, needed);
		outName = LF_Terms.Text("#LF-HaulSack_Fill", needed.ToString(), WidgetManager.Translate(LF_ShopManagerComponent.ResolveDisplayName(content)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_HaulSack.FEATURE, "fill action performed without a rock or a user");
			return;
		}

		if (!Replication.IsServer())
			return;

		LF_HaulSack.ServerFill(pUserEntity, m_SackPrefab);
	}
}
