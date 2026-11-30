//------------------------------------------------------------------------------------------------
//! Burn the plot (#5275, SO-11): an on-duty officer at an illegal plant (a crop row with m_bLegal false)
//! holds the action for five seconds and every illegal plant within 4 m is destroyed with a fire effect.
//! No harvest, no cash: duty pay stays the officer's only income. The action sits on the stage prefabs
//! of illegal crops only, so a legal crop never shows it. The stage mesh is local to each machine, so
//! the acting player's controller sends the plant id (LF_AskBurnPlot) and the server checks the duty,
//! the reach and the crop's legality before it removes anything through LF_Plants.
//! The same file classes a search's load (LoadClass): leaf and cartons carry the pack's contraband
//! marker, and the charge sheet reads A up to 2 units, B up to 10, C above (LF_GoodsClass).
class LF_BurnPlotAction : ScriptedUserAction
{
	static const string FEATURE = "Police";
	static const float RADIUS_M = 4.0;	// lf-fixed: the plot radius of the SO-11 card, not a server tunable
	static const ResourceName FIRE_EFFECT = "{C0E2E7DC28B71E2C}Particles/Enviroment/Campfire_medium_normal.ptc";
	static const int FIRE_MS = 8000;	// lf-fixed: how long the fire effect stays before it is removed

	protected IEntity m_Owner;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Owner = pOwnerEntity;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the action is offered to an on-duty officer standing at a plant. A civilian never sees it.
	static bool Offered(bool onDutyPolice, bool atPlant)
	{
		return onDutyPolice && atPlant;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !LF_Systems.IsEnabled(FEATURE) || !LF_Systems.IsEnabled(LF_FarmPlots.SYSTEM))
			return false;

		return Offered(LF_PlayerInteraction.IsOnDutyPolice(user), !LF_PlantAction.PlantIdOf(m_Owner).IsEmpty());
	}

	//------------------------------------------------------------------------------------------------
	//! The stage mesh is local: only the acting player's machine runs the action and sends the request.
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-BurnPlot_Action";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity || pUserEntity != LF_Utils.GetLocalCharacter())
			return;

		string plantId = LF_PlantAction.PlantIdOf(pOwnerEntity);
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (plantId.IsEmpty() || !controller)
		{
			LF_Debug.Warn(FEATURE, string.Format("burn the plot not sent: plant '%1', controller %2", plantId, controller != null));
			return;
		}

		controller.LF_AskBurnPlot(plantId);
		SpawnFire(pOwnerEntity.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an officer burns the plot around plantId. onDuty is the officer's real account state
	//! (Serve reads it; a test passes it). Returns how many plants were destroyed; 0 means refused and
	//! the reason is logged. Nothing is paid and nothing is harvested.
	static int ServeAs(IEntity user, string plantId, bool onDuty)
	{
		if (!Replication.IsServer())
			return 0;

		if (!user)
		{
			LF_Debug.Error(FEATURE, string.Format("burn the plot for %1 refused: no character behind the request", plantId));
			return 0;
		}

		if (!onDuty)
		{
			LF_Debug.Warn(FEATURE, string.Format("burn the plot refused for %1: not an on-duty officer (%2)", LF_Utils.GetPlayerUID(user), plantId));
			return 0;
		}

		LF_PlantRow row = LF_Plants.Find(plantId);
		if (!row)
		{
			LF_Debug.Warn(FEATURE, string.Format("burn the plot refused: no plant %1", plantId));
			return 0;
		}

		if (vector.Distance(user.GetOrigin(), row.m_vPosition) > LF_Plants.REACH)
		{
			LF_Debug.Warn(FEATURE, string.Format("burn the plot refused for %1: plant %2 is out of reach", LF_Utils.GetPlayerUID(user), plantId));
			return 0;
		}

		if (!LF_Plants.IsIllegal(plantId))
		{
			LF_Debug.Info(FEATURE, string.Format("burn the plot refused for %1: %2 is a legal crop", LF_Utils.GetPlayerUID(user), row.m_sCropId));
			return 0;
		}

		array<string> burned = {};
		int count = LF_Plants.BurnIllegalWithin(row.m_vPosition, RADIUS_M, burned);
		LF_Debug.Info(FEATURE, string.Format("%1 burned a plot at %2: %3 illegal plant(s), no harvest", LF_Utils.GetPlayerUID(user), row.m_vPosition, count));
		if (count > 0)
			LF_Utils.NotifyEntity(user, LF_Terms.Text("#LF-BurnPlot_Done", count.ToString()), "#EL-Police_Title", 4.0);

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the request of a character, with the duty read from their account.
	static int Serve(IEntity user, string plantId)
	{
		return ServeAs(user, plantId, LF_PoliceUtils.IsOnDutyOfficer(LF_PoliceUtils.GetAccountForEntity(user)));
	}

	//------------------------------------------------------------------------------------------------
	//! Local: the fire where the plot stood, removed again after FIRE_MS.
	static void SpawnFire(vector position)
	{
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = position;
		params.PlayOnHeadlessClient = false;
		ParticleEffectEntity fire = ParticleEffectEntity.SpawnParticleEffect(FIRE_EFFECT, params);
		if (!fire)
		{
			LF_Debug.Warn(FEATURE, "burn the plot: the fire effect did not spawn");
			return;
		}

		GetGame().GetCallqueue().CallLater(RemoveFire, FIRE_MS, false, fire);
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemoveFire(IEntity fire)
	{
		if (fire)
			SCR_EntityHelper.DeleteEntityAndChildren(fire);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the charge-sheet class of the classed goods a search found, from the per-class totals of
	//! LF_VehicleSearchGoods.Collect (index 0 is legal goods and never counts).
	static LF_EGoodsClass ClassOfTotals(notnull array<int> totals)
	{
		int units;
		for (int i = 1; i < totals.Count(); i++)
		{
			units += totals[i];
		}

		return LF_GoodsClass.FromUnits(units);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: what a search of this carrier found, classed: leaf (green or dried) and cartons count as
	//! contraband units; NONE when the carrier holds none.
	static LF_EGoodsClass LoadClass(IEntity carrier)
	{
		array<IEntity> items = {};
		array<int> totals = {};
		LF_VehicleSearchGoods.Collect(carrier, items, totals);
		return ClassOfTotals(totals);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the search of a person classes the load on the charge sheet and tells the officer.
	static void ClassTheLoad(IEntity officer, IEntity suspect)
	{
		LF_EGoodsClass goodsClass = LoadClass(suspect);
		if (goodsClass == LF_EGoodsClass.NONE)
			return;

		string letter = LF_GoodsClass.Letter(goodsClass);
		LF_Debug.Info(FEATURE, string.Format("search of %1 classes the load as contraband, class %2", LF_Utils.GetPlayerUID(suspect), letter));
		LF_Utils.NotifyEntity(officer, LF_Terms.Text("#LF-BurnPlot_LoadClass", letter), "#EL-Police_Title", 4.0);
	}
}

//------------------------------------------------------------------------------------------------
//! The player-controller leg of Burn the plot: the stage mesh's action asks through the acting player's
//! own controller, the one entity a client may RPC on. The server never trusts a position or a crop
//! from the client, only the plant id.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Client (or listen host): ask the server to burn the plot around a plant.
	void LF_AskBurnPlot(string plantId)
	{
		Rpc(RpcAsk_LF_BurnPlot, plantId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_BurnPlot(string plantId)
	{
		IEntity user = GetControlledEntity();
		if (!user)
		{
			LF_Debug.Warn(LF_BurnPlotAction.FEATURE, string.Format("burn the plot for %1 refused for player %2: no character", plantId, GetPlayerId()));
			return;
		}

		LF_BurnPlotAction.Serve(user, plantId);
	}
}
