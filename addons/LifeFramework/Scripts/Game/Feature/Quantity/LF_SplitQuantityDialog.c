class LF_SplitQuantityDialog : DialogUI
{
	protected LF_QuantityComponent m_pQuantitySource;
	protected EditBoxWidget m_wKeepAmount;
	protected EditBoxWidget m_wSplitAmount;
	protected ref LF_ThinSliderWidget m_wSlider;
	protected bool m_bWritingText;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		BindWidgets(GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	//! Finds the boxes and the slider under `w`. Split out of OnMenuOpen so a test can bind a dialog to a layout it
	//! instantiated itself.
	void BindWidgets(Widget w)
	{
		// The layout's title override points at a widget the base dialog layout no longer has (the game update logs
		// "Overridden prefab member ... no longer exists"), so the header read "Title". Set it here.
		TextWidget title = TextWidget.Cast(w.FindAnyWidget("Title"));
		if (title)
			title.SetText(WidgetManager.Translate("#EL-SplitQuantityDialog_Name"));
		else
			LF_Debug.Warn("Quantity", "split dialog layout has no Title widget");
		m_wKeepAmount = EditBoxWidget.Cast(w.FindAnyWidget("KeepAmount"));
		m_wSplitAmount = EditBoxWidget.Cast(w.FindAnyWidget("SplitAmount"));
		Widget sliderRoot = w.FindAnyWidget("AmountSlider");
		if (!sliderRoot)
		{
			LF_Debug.Error("Quantity", "split dialog layout has no AmountSlider widget");
			return;
		}

		m_wSlider = LF_ThinSliderWidget.Cast(sliderRoot.FindHandler(LF_ThinSliderWidget));
		if (!m_wSlider)
		{
			LF_Debug.Error("Quantity", "split dialog AmountSlider has no LF_ThinSliderWidget handler");
			return;
		}

		m_wSlider.GetOnValueChanged().Insert(OnSliderValueChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuClose()
	{
		if (m_wSlider && m_wSlider.GetOnValueChanged())
			m_wSlider.GetOnValueChanged().Remove(OnSliderValueChanged);

		super.OnMenuClose();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnConfirm()
	{
		if (m_pQuantitySource) m_OnConfirm.Invoke(m_pQuantitySource, (int)(m_wSlider.GetCurrent() + 1));
		CloseAnimated();
	}

	//------------------------------------------------------------------------------------------------
	//! The stack can be merged, moved or deleted on the server while the dialog is open: then the
	//! dialog closes instead of reading a null source (a VME on the next keystroke or slider move).
	protected bool SourceAlive()
	{
		if (m_pQuantitySource)
			return true;

		LF_Debug.Warn("Quantity", "split dialog closed: the stack is gone");
		CloseAnimated();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnChange(Widget w, bool finished)
	{
		// SetText on an edit box fires OnChange again: without this guard the two SetText calls below recursed until
		// the stack overflowed (VME in the console on every open of the dialog, found by the #6305 proof).
		if (m_bWritingText || !SourceAlive())
			return super.OnChange(w, finished);

		if ((w == m_wKeepAmount || w == m_wSplitAmount) && m_wKeepAmount.GetText() && m_wSplitAmount.GetText())
		{
			int quantity = m_pQuantitySource.GetQuantity();
			int keepAmount, splitAmount;

			if (w == m_wKeepAmount)
			{
				keepAmount = LF_Utils.MaxInt(LF_Utils.MinInt(m_wKeepAmount.GetText().ToInt(), quantity - 1), 1);
				splitAmount = quantity - keepAmount;
			}
			else
			{
				splitAmount = LF_Utils.MaxInt(LF_Utils.MinInt(m_wSplitAmount.GetText().ToInt(), quantity - 1), 1);
				keepAmount = quantity - splitAmount;
			}

			WriteAmounts(keepAmount, splitAmount);
			m_wSlider.SetCurrent(splitAmount - 1);
		}

		return super.OnChange(w, finished);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSliderValueChanged(float value, bool final)
	{
		if (!SourceAlive())
			return;

		int splitSize = value + 1;
		WriteAmounts(m_pQuantitySource.GetQuantity() - splitSize, splitSize);
	}

	//------------------------------------------------------------------------------------------------
	//! Both edit boxes in one go, with OnChange held off (SetText fires it).
	void WriteAmounts(int keepAmount, int splitAmount)
	{
		m_bWritingText = true;
		m_wKeepAmount.SetText(keepAmount.ToString());
		m_wSplitAmount.SetText(splitAmount.ToString());
		m_bWritingText = false;
	}

	//------------------------------------------------------------------------------------------------
	void SetQuantitySource(notnull LF_QuantityComponent quantitySource)
	{
		m_pQuantitySource = quantitySource;
		int quantity = quantitySource.GetQuantity();
		int half = quantity / 2;
		m_wSlider.Configure(0, quantity - 2, 1, half - 1);
		WriteAmounts(quantity - half, half);
	}

	//------------------------------------------------------------------------------------------------
	static LF_SplitQuantityDialog CreateSplitQuantityDialog(notnull LF_QuantityComponent quantitySource)
	{
		LF_SplitQuantityDialog splitDialog = LF_SplitQuantityDialog.Cast(GetGame().GetMenuManager().OpenDialog(ChimeraMenuPreset.LF_SplitQuantityDialog));
		if (!splitDialog) return null;
		splitDialog.SetQuantitySource(quantitySource);
		return splitDialog;
	}
}
