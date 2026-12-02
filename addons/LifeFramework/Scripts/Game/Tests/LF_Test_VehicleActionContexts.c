// red-proof: observed 2026-12-02 with `tools\cli test --no-build --only LF_Test_VehicleActionContexts` on the prefabs
// before #6409 (rows listing "default"): FAIL vehicles/action-contexts, 35 lines (2 on the Z7211) such as "- LF_HotwireAction is offered in
// a context of {E1A105BE1A000001}Prefabs/Vehicles/Wheeled/S105/EL_S105_beige.et"; green with the rows on their contexts.
//! Every vehicle row a player uses from the action menu hangs under a context the vehicle really has (#6409). The rows
//! listed "default", which no vehicle context is named, so the engine put them in no context and no player was offered
//! unflip, the repair kit, hotwire, the plate rows or towing; a harness `use` calls the action directly and passed.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_VehicleActionContexts : LF_Test
{
	override string GetName()
	{
		return "vehicles/action-contexts";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ResourceName> prefabs = {
		"{E1A923BE1A000001}Prefabs/Vehicles/Wheeled/M923A1/EL_M923A1_transport.et",
		"{D8C109C681E7AAF1}Prefabs/Vehicles/Wheeled/M997/LF_M997_Ambulance.et",
		"{E1A105BE1A000001}Prefabs/Vehicles/Wheeled/S105/EL_S105_beige.et",
		"{244589E898866C68}Prefabs/Vehicles/Wheeled/S105/LF_S105_PoliceBase.et",
		"{E1A1203BE1A00001}Prefabs/Vehicles/Wheeled/S1203/EL_S1203_transport_beige.et",
		"{C1493A67B59073A1}Prefabs/Vehicles/Wheeled/S1203/LF_S1203_PoliceBase.et",
		"{E1A601BE1A000001}Prefabs/Vehicles/Wheeled/T601/EL_T601_beige.et",
		"{E1A452BE1A000001}Prefabs/Vehicles/Wheeled/UAZ452/EL_UAZ452_base.et",
		"{E1A469BE1A000001}Prefabs/Vehicles/Wheeled/UAZ469/EL_UAZ469_covered_CIV_blue.et",
		"{EFEB161F9BC2031D}Prefabs/Vehicles/Wheeled/UAZ469/LF_UAZ469_Police.et",
		"{2B402516452EC797}Prefabs/Vehicles/Wheeled/Ural4320/LF_Ural4320_transport_CIV.et",
		"{E1A2101BE1A00001}Prefabs/Vehicles/Wheeled/V2101/EL_V2101_beige.et"
		};
		// EL_Z7211_red_CIV.et (the Rally DLC tractor, LF_VehicleDlcGate) is not listed: the test server has no DLC data and
		// reports no context at all on it. validate-action-context-names checks its rows (Unflipper, hood_front).
		foreach (ResourceName prefab : prefabs)
		{
			CheckPrefab(ctx, prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns prefab, checks every listed row on it sits in a context's action list, deletes it.
	static void CheckPrefab(LF_TestContext ctx, ResourceName prefab)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			ctx.Fail("prefab does not load: " + prefab);
			return;
		}

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		IEntity vehicle = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!vehicle)
		{
			ctx.Fail("prefab does not spawn: " + prefab);
			return;
		}

		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(vehicle.FindComponent(BaseActionsManagerComponent));
		ctx.NotNull(manager, "the vehicle has an actions manager: " + prefab);
		if (manager)
		{
			array<BaseUserAction> bound = {};
			array<UserActionContext> contexts = {};
			manager.GetContextList(contexts);
			foreach (UserActionContext context : contexts)
			{
				array<BaseUserAction> inContext = {};
				if (context)
					context.GetActionsList(inContext);

				bound.InsertAll(inContext);
			}

			array<BaseUserAction> actions = {};
			manager.GetActionsList(actions);
			int checkedRows;
			foreach (BaseUserAction action : actions)
			{
				if (!action || !IsListedRow(action))
					continue;

				checkedRows++;
				bool isBound = bound.Contains(action);
				ctx.True(isBound, action.ClassName() + " is offered in a context of " + prefab);
				if (!isBound)
					Print("[LFTEST] contexts of " + prefab + ": " + ContextNames(contexts), LogLevel.WARNING);
			}

			ctx.True(checkedRows > 0, "the vehicle carries at least one listed row: " + prefab);
		}

		SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	protected static string ContextNames(array<UserActionContext> contexts)
	{
		string names;
		foreach (UserActionContext context : contexts)
		{
			if (!context)
				continue;

			array<BaseUserAction> inContext = {};
			names += context.GetContextName() + "(" + context.GetActionsList(inContext) + ") ";
		}

		return names;
	}

	//------------------------------------------------------------------------------------------------
	//! The menu rows #6409 rebound. Siren rows have no context on purpose (a key drives them) and are not listed.
	protected static bool IsListedRow(BaseUserAction action)
	{
		array<typename> rows = {
			LF_VehicleUnflipAction, LF_RepairKitAction, LF_HotwireAction, LF_ReportStolenAction, LF_CheckPlateAction,
			LF_RecoverVehicleAction, LF_RunPlateAction, LF_PoliceTowHookAction, LF_PoliceTowUnhookAction
		};
		foreach (typename row : rows)
		{
			if (action.Type().IsInherited(row))
				return true;
		}

		return false;
	}
}
