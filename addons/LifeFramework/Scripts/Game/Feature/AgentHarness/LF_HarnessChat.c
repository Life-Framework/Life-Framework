//------------------------------------------------------------------------------------------------
//! Harness `chat [channel] <text>` (#1451 admin proof): this client types one chat line the way the
//! chat box does, through the real path (SCR_ChatComponent.SendMessage on the channel's id), so the
//! server's channel handler sees a real sender: `!handled <n>`, `!wadd POLICE <uid>`, `!preject <uid>`
//! go on the Admin channel (AdminChatChannel re-checks the sender's role on the server, so a client
//! that is not an administrator is refused there: `[LFDebug:Chat] admin message refused`).
//! The reply says only that the line was sent; the verdict is the server log.
//!   channel: admin, global, local, ooc (OOCGlobal). Left out, a line starting with `!` goes to admin,
//!   anything else to global. `/` is the chat box's own UI command prefix and is not a message, so it
//!   is refused here; engine `#` commands travel as ordinary text on the global channel.
//! Allowed only in a harness build or where dev tools are open (LF_DevGate), like the other stand-ins.
//------------------------------------------------------------------------------------------------
class LF_HarnessChat
{
	static const string FEATURE = "AgentHarness";
	static const int MAX_LENGTH = 400;

	//------------------------------------------------------------------------------------------------
	//! Pure: the channel name a token names, "" when it is not one.
	static string ChannelOf(string token)
	{
		string lower = token;
		lower.ToLower();
		if (lower == "admin")
			return "Admin";

		if (lower == "global")
			return "Global";

		if (lower == "local")
			return "Local";

		if (lower == "ooc" || lower == "oocglobal")
			return "OOCGlobal";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the channel a line goes to when the sender named none.
	static string DefaultChannelFor(string text)
	{
		if (text.StartsWith("!"))
			return "Admin";

		return "Global";
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: splits the words after the verb into channel and text. Returns false for no text.
	static bool Split(array<string> words, out string channel, out string text)
	{
		channel = "";
		text = "";
		int first = 0;
		if (words.Count() > 1)
		{
			channel = ChannelOf(words[0]);
			if (!channel.IsEmpty())
				first = 1;
		}

		for (int i = first; i < words.Count(); i++)
		{
			if (!text.IsEmpty())
				text = text + " ";

			text = text + words[i];
		}

		if (text.IsEmpty())
			return false;

		if (channel.IsEmpty())
			channel = DefaultChannelFor(text);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: sends the line. \return "ok sent <channel> ..." or "error <reason>".
	static string Send(string channelName, string text)
	{
		if (text.IsEmpty())
			return "error no_text";

		if (text.Length() > MAX_LENGTH)
			return "error text_too_long";

		if (text.StartsWith("/"))
			return "error slash_is_a_chat_box_command";

		PlayerController controller = GetGame().GetPlayerController();
		if (!controller)
			return "error no_controller";

		if (!LF_DevGate.HarnessBuild() && !LF_DevGate.IsAllowedForPlayer(controller.GetPlayerId()))
			return "error dev_gate_closed";

		SCR_ChatComponent chat = SCR_ChatComponent.Cast(controller.FindComponent(SCR_ChatComponent));
		BaseChatEntity entity = GetGame().GetChat();
		if (!chat || !entity)
			return "error no_chat";

		int channelId = -1;
		int count = entity.GetChannelsCount();
		for (int i = 0; i < count; i++)
		{
			if (entity.GetChannelName(i) == channelName)
			{
				channelId = i;
				break;
			}
		}

		if (channelId < 0)
			return "error no_channel " + channelName;

		chat.SendMessage(text, channelId);
		LF_Debug.Info(FEATURE, string.Format("chat sent on %1 (%2): %3", channelName, channelId, text));
		return string.Format("ok sent %1 %2", channelName, text);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: what the player sees of each registered chat panel (#6305), joined with " | ".
	static string State()
	{
		SCR_ChatPanelManager manager = SCR_ChatPanelManager.GetInstance();
		if (!manager)
			return "no_chat_manager";

		array<SCR_ChatPanel> panels = manager.LF_Panels();
		string text = string.Format("panels=%1", panels.Count());
		foreach (SCR_ChatPanel panel : panels)
		{
			if (panel)
				text = text + " | " + panel.LF_DescribeState();
		}

		// Every chat panel widget on screen, registered or not: a panel the manager does not know never fades.
		array<string> found = {};
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (workspace)
			FindPanels(workspace.GetChildren(), found);

		text = text + string.Format(" || widgets=%1", found.Count());
		foreach (string f : found)
		{
			text = text + " || " + f;
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Each drawn text of a chat panel: "  name='text' a=<effective opacity>".
	protected static void DumpTexts(Widget w, float opacity, notnull array<string> found)
	{
		while (w)
		{
			if (w.IsVisible())
			{
				float a = opacity * w.GetOpacity();
				TextWidget tw = TextWidget.Cast(w);
				if (tw && a > 0.01)
					found.Insert(string.Format("  %1='%2' a=%3", w.GetName(), tw.GetText(), a));

				ImageWidget iw = ImageWidget.Cast(w);
				if (iw && a > 0.01)
					found.Insert(string.Format("  img %1 a=%2", w.GetName(), a));

				DumpTexts(w.GetChildren(), a, found);
			}

			w = w.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void FindPanels(Widget w, notnull array<string> found)
	{
		while (w)
		{
			SCR_ChatPanel panel = SCR_ChatPanel.Cast(w.FindHandler(SCR_ChatPanel));
			if (panel)
			{
				bool shown = true;
				Widget p = w;
				while (p)
				{
					if (!p.IsVisible())
						shown = false;

					p = p.GetParent();
				}

				string parentName = "none";
				if (w.GetParent())
					parentName = w.GetParent().GetName();

				found.Insert(string.Format("%1 shown=%2 opacity=%3 parent=%4", w.GetName(), shown, w.GetOpacity(), parentName));
				DumpTexts(w.GetChildren(), w.GetOpacity(), found);
			}

			FindPanels(w.GetChildren(), found);
			w = w.GetSibling();
		}
	}
}

//------------------------------------------------------------------------------------------------
//! The registered chat panels, read by the harness `chatstate` verb.
[BaseContainerProps(configRoot: true)]
modded class SCR_ChatPanelManager
{
	array<SCR_ChatPanel> LF_Panels()
	{
		return m_aChatPanels;
	}
}

//------------------------------------------------------------------------------------------------
//! Harness `chatstate`: "ok panels=N | open=.. shown=.. edit=.. history=.. lines=.." per chat panel.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "chatstate")
			return super.Handle(cmd);

		string state = LF_HarnessChat.State();
		LF_Debug.Info(LF_HarnessChat.FEATURE, "chatstate " + state);
		LF_AgentHarness.Answer(cmd.Id, "ok", state);
		return true;
	}
}

