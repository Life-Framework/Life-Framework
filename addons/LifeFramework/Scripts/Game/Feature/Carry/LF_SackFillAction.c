//------------------------------------------------------------------------------------------------
//! "Fill a sack with 10 Iron Ore" (#5397): on a producing rock (the iron and coal rocks), shown while the shoulder is
//! free. The miner's own loose pieces go into a new sack, which goes on the shoulder (LF_HaulSack.ServerFill). On a
//! station ("Pack a crate with 10 Iron Bars": furnace, smelter, sawmill, juicer) m_fGroundRadius also counts the
//! product lying at the station's feet. The client check only words the offer; PerformAction runs on the server,
//! which checks everything again.
class LF_SackFillAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "The chain sack this rock fills (LF_OreSack, LF_CoalSack); empty hides the action", "et")]
	protected ResourceName m_SackPrefab;

	[Attribute("0", UIWidgets.Auto, "Metres around the station whose loose pieces on the ground also count (0: the user's own only)", params: "0 10")]
	protected float m_fGroundRadius;

	protected LF_EHaulSackRefusal m_eLastRefusal;
	protected int m_iCrate = -1;	//!< Cached IsCratePrefab: -1 unread, 0 a sack, 1 a crate (read once, not per frame)

	//------------------------------------------------------------------------------------------------
	protected bool IsCrate()
	{
		if (m_iCrate < 0)
		{
			m_iCrate = 0;
			if (LF_HaulSack.IsCratePrefab(m_SackPrefab))
				m_iCrate = 1;
		}

		return m_iCrate == 1;
	}

	//------------------------------------------------------------------------------------------------
	ResourceName GetSackPrefab()
	{
		return m_SackPrefab;
	}

	//------------------------------------------------------------------------------------------------
	float GetGroundRadius()
	{
		return m_fGroundRadius;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return !m_SackPrefab.IsEmpty() && user && !LF_ShoulderCarry.Carried(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_EHaulSackRefusal refusal = LF_HaulSack.CheckFill(user, m_SackPrefab, GetOwner(), m_fGroundRadius);
		if (refusal == LF_EHaulSackRefusal.NONE)
		{
			m_eLastRefusal = refusal;
			return true;
		}

		int needed;
		ResourceName content = LF_HaulSack.PrefabContent(m_SackPrefab, needed);
		SetCannotPerformReason(LF_Terms.Text(LF_HaulSack.RefusalKey(refusal, IsCrate()), needed.ToString(), WidgetManager.Translate(LF_ShopManagerComponent.ResolveDisplayName(content))));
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
		string key = "#LF-HaulSack_Fill";
		if (IsCrate())
			key = "#LF-HaulSack_FillCrate";
		outName = LF_Terms.Text(key, needed.ToString(), WidgetManager.Translate(LF_ShopManagerComponent.ResolveDisplayName(content)));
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

		LF_HaulSack.ServerFill(pUserEntity, m_SackPrefab, pOwnerEntity, m_fGroundRadius);
	}
}
