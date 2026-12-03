// SPDX-License-Identifier: MIT
// Ported from https://github.com/thebonbon/EveronLife branch dedicated_server.
//------------------------------------------------------------------------------------------------
//! Adds the roleplay channel styles (OOC global, admin) to the vanilla chat panel.
//! Style choice lives in LF_RoleplayChat so admin and OOC stay on the same path.
modded class SCR_ChatPanel
{
	[Attribute()]
	ref SCR_ChatMessageStyle m_OOCGlobalStyle;

	[Attribute()]
	ref SCR_ChatMessageStyle m_AdminStyle;

	//------------------------------------------------------------------------------------------------
	override protected void VerifyChannelStyles()
	{
		int n = 0;

		if (!m_SystemChannelStyle)
		{
			m_SystemChannelStyle = new SCR_ChatMessageStyle();
			n++;
		}

		array<Managed> styles = {
			m_SystemChannelStyle,
			m_RadioProtocolStyle,
			m_GlobalChannelStyle,
			m_FactionChannelStyle,
			m_VehicleChannelStyle,
			m_LocalChannelStyle,
			m_DirectChannelStyle,
			m_OOCGlobalStyle,
			m_AdminStyle
		};

		foreach (Managed style : styles)
		{
			if (!style)
				n++;
		}

		if (n > 0)
		{
			LF_Debug.Error("Chat", string.Format("%1 chat channel styles are not configured.", n));
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected SCR_ChatMessageStyle GetChannelStyle(BaseChatChannel channel)
	{
		if (channel == null)
			return m_SystemChannelStyle;

		LF_ERoleplayChatStyle kind = LF_RoleplayChat.ResolveStyle(channel.Type(), channel.GetName());
		SCR_ChatMessageStyle style = StyleFor(kind);

		if (!style)
			return m_SystemChannelStyle;

		return style;
	}

	//------------------------------------------------------------------------------------------------
	//! What a player sees of this panel, for the harness `chatstate` verb (#6305):
	//! "open=<0|1> shown=<0|1> edit=<opacity> history=<opacity> lines=<visible lines>".
	//! shown is 0 when the panel root or any parent widget is hidden.
	string LF_DescribeState()
	{
		bool shown = m_wRoot != null;
		Widget w = m_wRoot;
		while (w)
		{
			if (!w.IsVisible())
				shown = false;

			w = w.GetParent();
		}

		int lines = 0;
		foreach (SCR_ChatMessageLineComponent line : m_aMessageLines)
		{
			if (line && line.GetRootWidget() && line.GetRootWidget().IsVisible())
				lines++;
		}

		float edit = -1;
		float history = -1;
		if (m_Widgets && m_Widgets.m_EditOverlay)
			edit = m_Widgets.m_EditOverlay.GetOpacity();

		if (m_Widgets && m_Widgets.m_MessageHistory)
			history = m_Widgets.m_MessageHistory.GetOpacity();

		string path = "";
		Widget p = m_wRoot;
		while (p)
		{
			path = p.GetName() + "/" + path;
			p = p.GetParent();
		}

		float x, y, sx, sy;
		if (m_wRoot)
		{
			m_wRoot.GetScreenPos(x, y);
			m_wRoot.GetScreenSize(sx, sy);
		}

		return string.Format("open=%1 shown=%2 edit=%3 history=%4 lines=%5 at=%6,%7 size=%8x%9", m_bOpen, shown, edit, history, lines, x, y, sx, sy) + " path=" + path;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ChatMessageStyle StyleFor(LF_ERoleplayChatStyle kind)
	{
		if (kind == LF_ERoleplayChatStyle.GLOBAL)
			return m_GlobalChannelStyle;

		if (kind == LF_ERoleplayChatStyle.OOC_GLOBAL)
			return m_OOCGlobalStyle;

		if (kind == LF_ERoleplayChatStyle.LOCAL)
			return m_LocalChannelStyle;

		if (kind == LF_ERoleplayChatStyle.ADMIN)
			return m_AdminStyle;

		if (kind == LF_ERoleplayChatStyle.GROUP)
			return m_GroupChannelStyle;

		if (kind == LF_ERoleplayChatStyle.FACTION)
			return m_FactionChannelStyle;

		if (kind == LF_ERoleplayChatStyle.VEHICLE)
			return m_VehicleChannelStyle;

		if (kind == LF_ERoleplayChatStyle.DIRECT)
			return m_DirectChannelStyle;

		return m_SystemChannelStyle;
	}
}