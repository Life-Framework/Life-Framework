// red-proof: observed with `tools\cli test --no-build --only LF_Test_EveronSmokehouseActions` on the unfixed prefab (#6493):
// the smokehouse inherited the blank `LF_ProcessAction` of ItemProcessor_Base beside its six species rows, so the
// first process action had no machine id ("a process action has a machine id", "7 process actions, 6 expected")
// and `CanBePerformedScript` answered false for it. Green once the first species row overrides the base action.

//! everon/smokehouse-actions (#6493): every process action the dock smokehouse offers names a smokehouse recipe and,
//! for a character holding that recipe's inputs, can be performed and turns them into the smoked fish. The prefab
//! inherits ItemProcessor_Base, whose blank action must be overridden by the first row, not left beside six more.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronSmokehouseActions : LF_Test
{
	protected static const ResourceName SMOKEHOUSE = "{584A1875C182C9A4}Prefabs/Props/Fishing/LF_Smokehouse.et";
	protected static const vector SPOT = "58 0 58";
	protected static const int SPECIES = 6;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/smokehouse-actions";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity user = LF_TestCharacterFixture.Spawn(ctx);
		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		IEntity smoker;
		if (!RedProof())
			smoker = LF_Utils.SpawnEntityPrefab(SMOKEHOUSE, Vector(SPOT[0], y, SPOT[2]));

		ctx.NotNull(user, "a character spawns");
		ctx.NotNull(smoker, "the smokehouse spawns");
		// A firewood bundle (400 volume) does not fit bare pockets: the character wears a pack, as a player does.
		if (user && smoker && LF_TestCharacterFixture.WearHaulPack(ctx, user))
			CheckActions(ctx, user, smoker);

		LF_TestCharacterFixture.Delete(user);
		if (smoker)
			SCR_EntityHelper.DeleteEntityAndChildren(smoker);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckActions(LF_TestContext ctx, IEntity user, IEntity smoker)
	{
		ActionsManagerComponent actions = LF_Component<ActionsManagerComponent>.Find(smoker);
		ctx.NotNull(actions, "the smokehouse has an actions manager");
		if (!actions)
			return;

		array<BaseUserAction> list = {};
		actions.GetActionsList(list);
		array<LF_ProcessAction> processes = {};
		foreach (BaseUserAction base : list)
		{
			LF_ProcessAction process = LF_ProcessAction.Cast(base);
			if (process)
				processes.Insert(process);
		}

		ctx.Equal(SPECIES, processes.Count(), "one process action per species and no blank one");
		foreach (LF_ProcessAction process : processes)
			CheckOne(ctx, user, smoker, process);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOne(LF_TestContext ctx, IEntity user, IEntity smoker, LF_ProcessAction process)
	{
		ctx.False(process.m_sMachineId.IsEmpty(), "a process action has a machine id");
		LF_ResourceMachineDef machine = LF_ResourceChainCatalog.FindMachine(process.m_sMachineId);
		ctx.NotNull(machine, process.m_sMachineId + ": the action's machine is in the chain catalogue");
		if (!machine || machine.m_aOutputs.IsEmpty())
			return;

		foreach (LF_ProcessingInput input : machine.m_aInputs)
			ctx.Equal(input.m_iInputAmount, LF_InventoryUtils.AddAmount(user, input.m_InputPrefab, input.m_iInputAmount), process.m_sMachineId + ": an input enters the pack");

		ResourceName smoked = machine.m_aOutputs[0].m_OutputPrefab;
		int before = LF_InventoryUtils.GetAmount(user, smoked);
		ctx.True(process.CanBePerformedScript(user), process.m_sMachineId + ": a character with the inputs can smoke");
		process.PerformAction(smoker, user);

		foreach (LF_ProcessingInput input : machine.m_aInputs)
			ctx.Equal(0, LF_InventoryUtils.GetAmount(user, input.m_InputPrefab), process.m_sMachineId + ": the input is used up");
		ctx.Equal(before + 1, LF_InventoryUtils.GetAmount(user, smoked), process.m_sMachineId + ": the smoked fish arrives");
	}
}
