// red-proof: observed 2026-12-03 on release-0.5.0 with the `m_bWritingText ||` term removed from
// LF_SplitQuantityDialog.OnChange: `test --no-build --only LF_Test_SplitQuantityDialog` failed
// ("writing the boxes re-entered OnChange ...") where the live dialog threw `Stack overflow` (#6305, #6608).
// Restored; green.

//! A split dialog that counts the OnChange calls it gets and stops feeding them to the real handler past a bound, so a
//! loop shows up as a failed count instead of the engine's stack overflow.
class LF_Test_SplitDialogProbe : LF_SplitQuantityDialog
{
	int m_iChanges;

	//------------------------------------------------------------------------------------------------
	override bool OnChange(Widget w, bool finished)
	{
		m_iChanges++;
		if (m_iChanges > 10)
			return false;

		return super.OnChange(w, finished);
	}
}

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SplitQuantityDialog : LF_Test
{
	protected static const ResourceName MONEY_STACK_PREFAB = "{5439738849229352}Prefabs/Items/Currencies/MoneyStack.et";
	protected static const ResourceName DIALOG_LAYOUT = "{CBD13209101AACEE}UI/Layouts/Menus/Inventory/SplitQuantityDialog.layout";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "quantity/split-dialog";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		ctx.True(workspace != null, "a workspace exists");
		Resource res = Resource.Load(MONEY_STACK_PREFAB);
		ctx.True(res != null && res.IsValid(), "money stack prefab loads: " + MONEY_STACK_PREFAB);
		if (ctx.FailureCount() > 0)
			return;

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.LOCAL;
		IEntity stack = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		ctx.True(stack != null, "split fixture stack spawns");
		if (ctx.FailureCount() > 0)
			return;

		LF_QuantityComponent qty = LF_Component<LF_QuantityComponent>.Find(stack);
		ctx.True(qty != null, "split fixture carries LF_QuantityComponent");
		if (ctx.FailureCount() > 0)
			return;

		qty.SetQuantity(10);

		Widget root = workspace.CreateWidgets(DIALOG_LAYOUT);
		ctx.NotNull(root, "the split dialog layout instantiates");
		if (!root)
			return;

		LF_Test_SplitDialogProbe dialog = new LF_Test_SplitDialogProbe();
		dialog.BindWidgets(root);
		EditBoxWidget keep = EditBoxWidget.Cast(root.FindAnyWidget("KeepAmount"));
		EditBoxWidget splitOff = EditBoxWidget.Cast(root.FindAnyWidget("SplitAmount"));
		ctx.NotNull(keep, "layout has the Keep box");
		ctx.NotNull(splitOff, "layout has the Split-off box");
		if (!keep || !splitOff)
		{
			root.RemoveFromHierarchy();
			return;
		}

		// The dialog is the handler of both boxes, as it is when the menu opens.
		keep.AddHandler(dialog);
		splitOff.AddHandler(dialog);

		dialog.SetQuantitySource(qty);
		ctx.Equal(5, keep.GetText().ToInt(), "Keep box shows half of 10 after open");
		ctx.Equal(5, splitOff.GetText().ToInt(), "Split-off box shows half of 10 after open");
		ctx.True(dialog.m_iChanges <= 4, "writing the boxes re-entered OnChange " + dialog.m_iChanges + " times (want at most 4)");

		dialog.m_iChanges = 0;
		dialog.WriteAmounts(7, 3);
		ctx.Equal(7, keep.GetText().ToInt(), "WriteAmounts writes the Keep box");
		ctx.Equal(3, splitOff.GetText().ToInt(), "WriteAmounts writes the Split-off box");
		ctx.True(dialog.m_iChanges <= 4, "WriteAmounts re-entered OnChange " + dialog.m_iChanges + " times (want at most 4)");

		root.RemoveFromHierarchy();
		SCR_EntityHelper.DeleteEntityAndChildren(stack);
	}
}
