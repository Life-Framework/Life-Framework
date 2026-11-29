// LF_HangarPadActions.c - the hangar's three in-world rows (WW-12, #5286): buy, take out, put away.
//
// No window: the rows sit on the hangar prop beside the pad. The client only names them; the server
// decides everything in LF_HangarPad and the reason key comes back as a toast.

//------------------------------------------------------------------------------------------------
enum LF_EHangarRow
{
	BUY,
	TAKE_OUT,
	PUT_AWAY
}

//------------------------------------------------------------------------------------------------
class LF_HangarPadAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, "Which row this is", enums: ParamEnumArray.FromEnum(LF_EHangarRow))]
	protected LF_EHangarRow m_eRow;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Component<LF_HangarPadComponent>.Find(GetOwner()) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		switch (m_eRow)
		{
			case LF_EHangarRow.TAKE_OUT:
				outName = "#LF-Hangar_RowTakeOut";
				return true;
			case LF_EHangarRow.PUT_AWAY:
				outName = "#LF-Hangar_RowPutAway";
				return true;
		}

		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(GetOwner());
		LF_VehicleOffer offer;
		if (hangar)
			offer = LF_HangarPad.OfferFor(hangar.GetLotId());

		if (!offer)
		{
			outName = "#LF-Hangar_RowBuyNone";
			return true;
		}

		outName = WidgetManager.Translate("#LF-Hangar_RowBuy", WidgetManager.Translate(offer.GetNameKey()), LF_MoneyFormat.FormatMoney(offer.GetPrice()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Vehicles", "LF_HangarPadAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(pOwnerEntity);
		if (!hangar)
		{
			LF_Debug.Error(LF_HangarPad.FEATURE, "hangar row refused: the prop has no LF_HangarPadComponent");
			return;
		}

		string uid = LF_Utils.GetPlayerUID(pUserEntity);
		if (uid.IsEmpty())
		{
			LF_Debug.Error(LF_HangarPad.FEATURE, "hangar row refused: player UID is unavailable");
			return;
		}

		if (!LF_Garage.WithinReach(pUserEntity, pOwnerEntity))
		{
			LF_Debug.Warn(LF_HangarPad.FEATURE, "hangar row refused: the player is not at the hangar");
			return;
		}

		string vehicleId;
		string reasonKey;
		LF_EHangarResult result;
		switch (m_eRow)
		{
			case LF_EHangarRow.TAKE_OUT:
				result = LF_HangarPad.TakeOut(hangar, pUserEntity, uid, vehicleId, reasonKey);
				break;
			case LF_EHangarRow.PUT_AWAY:
				result = LF_HangarPad.PutAway(hangar, uid, vehicleId, reasonKey);
				break;
			default:
				int charged;
				result = LF_HangarPad.Buy(hangar, pUserEntity, uid, vehicleId, charged, reasonKey);
				break;
		}

		LF_ENotificationType type = LF_ENotificationType.WARNING;
		if (result == LF_EHangarResult.OK)
			type = LF_ENotificationType.SUCCESS;

		string arg = LF_VehicleLotComponent.ReasonArg(reasonKey);
		LF_NotificationManagerComponent.NotifyPlayer(PlayerId(pUserEntity), LF_HangarPad.TITLE, reasonKey, 5.0, type, arg);
	}

	//------------------------------------------------------------------------------------------------
	protected int PlayerId(IEntity user)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager || !user)
			return 0;

		return playerManager.GetPlayerIdFromControlledEntity(user);
	}
}
