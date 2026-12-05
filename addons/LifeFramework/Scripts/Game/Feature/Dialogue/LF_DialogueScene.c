//------------------------------------------------------------------------------------------------
//! The conversation on the talker's screen: the camera on the NPC, the NPC's line as a caption
//! at the bottom, and the replies as a numbered list. Local to one machine; the world goes on
//! around it. The scene shows what the server sent (LF_Dialogue) and sends back a reply index.
//!   keys   : 1 to 4 pick a reply, 0 (the last row, always "Goodbye") leaves; up/down and confirm
//!            pick one too (keyboard, or left stick and A on a pad); confirm skips a line that is
//!            playing; back (Escape, B) leaves at any time. The numbers come from LF_DialogueKeys.
//! While it is open the character cannot move, look or use a weapon, and the HUD is hidden.
class LF_DialogueScene
{
	static const ResourceName LAYOUT = "{335FE329F6924CEC}UI/Layouts/HUD/LF_Dialogue.layout";
	//! Input is ignored this long after the scene changes, so the key that opened it picks nothing.
	static const int INPUT_GUARD_MS = 350; // lf-fixed: input debounce
	//! The server did not answer: give the player back to the world.
	static const int ANSWER_TIMEOUT_MS = 5000; // lf-fixed: network watchdog
	//! The caption stays this long after the last word.
	static const int LINE_TAIL_MS = 300; // lf-fixed: caption pacing

	protected static Widget s_wRoot;
	protected static EntityID s_NpcId = EntityID.INVALID;
	protected static ref LF_DialogueConfig s_Config;
	//! The last caption this scene put on screen (the harness reads it; the scene widgets are not in `ui text`).
	protected static string s_sLastCaption;
	protected static string s_sNode;
	protected static int s_iMask;
	protected static ref array<string> s_aQueue;
	//! Option index behind each shown row.
	protected static ref array<int> s_aRows;
	//! The option of this node that is the NPC's own farewell (reply "bye"), or -1. It gets no row of
	//! its own: Goodbye (0) picks it, so the NPC says its goodbye and no menu shows two.
	protected static int s_iFarewell = -1;
	protected static int s_iFocus;
	//! MenuUp or MenuDown was down last tick: a held key (the harness holds one 300 ms) steps once.
	protected static bool s_bStepHeld;
	//! MenuSelect and the digit key (-1 none) that were down last tick: only a new press acts.
	protected static bool s_bSelectHeld;
	protected static int s_iDigitHeld = -1;
	protected static bool s_bBackListening;
	protected static bool s_bChoosing;
	protected static bool s_bWaiting;
	protected static int s_iLineEndMs;
	protected static int s_iGuardUntilMs;
	protected static int s_iWaitSinceMs;
	protected static int s_iShown;
	//! The action hook of the reply this player picked last, run on this client when the talk ends.
	protected static string s_sAfterHook;
	protected static string s_sAfterParam;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_wRoot = null;
		s_NpcId = EntityID.INVALID;
		s_Config = null;
		s_sLastCaption = string.Empty;
		s_aQueue = null;
		s_aRows = null;
		s_iFarewell = -1;
		s_bChoosing = false;
		s_bWaiting = false;
		s_bStepHeld = false;
		s_bSelectHeld = false;
		s_iDigitHeld = -1;
		s_iShown = 0;
		s_sAfterHook = string.Empty;
		s_sAfterParam = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpen()
	{
		return s_NpcId != EntityID.INVALID;
	}

	//------------------------------------------------------------------------------------------------
	//! State for the harness and the logs: "closed", or node, phase and what is on screen.
	static string Describe()
	{
		if (!IsOpen())
			return "closed";

		string phase = "line";
		if (s_bWaiting)
			phase = "waiting";
		else if (s_bChoosing)
			phase = "choosing";

		int rows = 0;
		if (s_aRows)
			rows = s_aRows.Count();

		return string.Format("open node=%1 phase=%2 replies=%3 camera=%4 shown=%5", s_sNode, phase, rows, LF_DialogueCamera.IsActive(), s_iShown);
	}

	//------------------------------------------------------------------------------------------------
	//! The play-session harness (`dialogue`, `dialogue pick 0`, `dialogue skip`,
	//! `dialogue mouth 0.8`, `dialogue rig Jaw:0,8,0,0,0,0;...`): the
	//! scene's state, or a held mouth pose on the NPC of the open scene so a shot can show it.
	static string Harness(string verb, string value)
	{
		if (verb == "rig")
		{
			// Shut the mouth with the old pose first, or its bones stay where they were left.
			if (IsOpen())
				LF_DialogueVoice.SetMouth(GetGame().GetWorld().FindEntityByID(s_NpcId), 0);

			return "rig=" + LF_DialogueVoice.SetRig(value);
		}

		if (verb == "closeup")
		{
			LF_DialogueCamera.SetProofCloseUp(value == "1");
			// The caption bar would cover the mouth in the close-up: hide the scene's widgets while it runs.
			if (s_wRoot)
				s_wRoot.SetVisible(value != "1");

			return "closeup=" + value;
		}

		if (verb == "nodrig" || verb == "blinkrig")
			return verb + "=" + LF_DialogueVoice.SetExtraRig(verb == "blinkrig", value);

		if (verb == "bones")
			return LF_DialogueVoice.BoneNames(GetGame().GetWorld().FindEntityByID(s_NpcId), value);

		if (verb == "mouth")
		{
			if (!IsOpen())
				return "closed";

			LF_DialogueVoice.HoldMouth(GetGame().GetWorld().FindEntityByID(s_NpcId), value.ToFloat());
			return "mouth=" + value;
		}

		if (verb == "pick")
			return "picked=" + PickRow(value.ToInt());

		if (verb == "bye")
			return "bye=" + Goodbye();

		if (verb == "shown")
			return "shown=" + s_sLastCaption;

		// The text of the speaker, caption, reply rows and hint as the widgets hold them: the scene's widgets are
		// not in `ui text`, so the UI sweep lints this (`kind:name=text` parts, like `ui text`).
		if (verb == "rows")
			return Text();

		if (verb == "caption")
			return "caption=" + LF_DialogueOverrides.Text(value) + " overrides=" + LF_DialogueOverrides.Count();

		if (verb == "skip")
		{
			SkipLine();
			return Describe();
		}

		return string.Format("%1 lines=%2 mouthframes=%3", Describe(), LF_DialogueVoice.PlayedCount(), LF_DialogueVoice.MouthFrames());
	}

	//------------------------------------------------------------------------------------------------
	//! What the scene's text widgets hold now, as `text:Name=value | text:Name=value` (visible ones only).
	static string Text()
	{
		if (!s_wRoot)
			return "closed";

		array<string> names = {"Speaker", "Caption"};
		for (int i = 0; i <= LF_DialogueFlow.MAX_OPTIONS; i++)
			names.Insert("Option" + i);

		names.Insert("Hint");
		string result;
		foreach (string name : names)
		{
			Widget w = s_wRoot.FindAnyWidget(name);
			TextWidget text = TextWidget.Cast(w);
			if (!text || !text.IsVisible())
				continue;

			string value = Display(text.GetText());
			if (!result.IsEmpty())
				result += " | ";

			result += "text:" + name + "=" + value;
		}

		return result;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the local player starts talking to an NPC. The scene opens at once (the camera
	//! starts to move) and the server is asked for the first node.
	static bool Begin(IEntity npc)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_Debug.Error(LF_Dialogue.FEATURE, "conversation not opened: no local player (a talk runs on the player's own machine)");
			return false;
		}

		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		if (!config)
		{
			LF_Debug.Error(LF_Dialogue.FEATURE, "conversation not opened: the NPC has no playable dialogue");
			return false;
		}

		if (IsOpen())
			Close("a new conversation starts", true);

		// A guide page left open would sit over the scene and take its confirm key.
		LF_WelcomeGuideSheet.Hide();

		if (!Open(npc, config))
			return false;

		s_bWaiting = true;
		s_iWaitSinceMs = System.GetTickCount();
		controller.LF_AskDialogueStart(npc);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Open(IEntity npc, LF_DialogueConfig config)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return false;

		s_wRoot = workspace.CreateWidgets(LAYOUT);
		if (!s_wRoot)
		{
			LF_Debug.Error(LF_Dialogue.FEATURE, "conversation not opened: the dialogue layout did not load");
			return false;
		}

		s_NpcId = npc.GetID();
		s_Config = config;
		s_sNode = "";
		s_iMask = 0;
		s_aQueue = {};
		s_aRows = {};
		s_bChoosing = false;
		s_bWaiting = false;
		s_iGuardUntilMs = System.GetTickCount() + INPUT_GUARD_MS;
		SetText("Speaker", LF_DialogueOverrides.Text(LF_DialogueComponent.SpeakerKeyOf(npc, config)));
		SetText("Caption", "");
		SetText("Hint", "");
		ShowRows();
		Freeze(true);
		LF_DialogueFacing.Begin(npc, LF_Utils.GetLocalCharacter());
		if (!LF_DialogueCamera.Start(npc))
			LF_Debug.Warn(LF_Dialogue.FEATURE, "the conversation runs without its camera");

		LF_DialogueVoice.Attend(npc, true);
		GetGame().GetCallqueue().CallLater(Tick, 0, true);
		BindBack();
		LF_Debug.Info(LF_Dialogue.FEATURE, string.Format("scene open with '%1'", config.m_sId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: Back (MenuBack: Escape, Backspace, gamepad B) leaves the talk. The same Back path as
	//! every kit sheet: the MenuBack action listener and the Tick poll both land here, and LF_UIBack
	//! refuses the second report of one press. Inside the input guard the press is ignored.
	//! \return true when this call left the conversation.
	static bool Back()
	{
		if (!IsOpen() || System.GetTickCount() < s_iGuardUntilMs || !LF_UIBack.Fresh())
			return false;

		Close("the player left", true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True while the scene holds its MenuBack listener.
	static bool HasBackHandler()
	{
		return s_bBackListening;
	}

	//------------------------------------------------------------------------------------------------
	protected static void BindBack()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input || s_bBackListening)
			return;

		input.AddActionListener(LF_UIBack.ACTION, EActionTrigger.DOWN, OnBackAction);
		s_bBackListening = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Removed one tick after Close, never inside the listener's own call.
	protected static void UnbindBack()
	{
		// A new conversation opened in the same tick keeps the listener the old one bound.
		if (!s_bBackListening || IsOpen())
			return;

		s_bBackListening = false;
		InputManager input = GetGame().GetInputManager();
		if (input)
			input.RemoveActionListener(LF_UIBack.ACTION, EActionTrigger.DOWN, OnBackAction);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OnBackAction()
	{
		Back();
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a node from the server is taken: the scene is open on that NPC and asked for it
	//! (it is waiting after a start or a reply).
	static bool AcceptsNode(bool open, bool waiting, bool sameNpc)
	{
		return open && waiting && sameNpc;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the server says where the conversation is. `spoken` is what the NPC says now (line
	//! ids, or bare caption keys), `mask` the replies offered at `nodeId` (none: it ends after).
	static void Show(IEntity npc, string nodeId, string spoken, int mask)
	{
		if (!npc)
		{
			LF_Debug.Warn(LF_Dialogue.FEATURE, "a conversation node arrived for an NPC this machine does not have");
			return;
		}

		// Only an answer to a start or a reply this scene is waiting for. A late node (the player left
		// first, the server answered a reply that timed out) must not reopen a closed scene.
		if (!AcceptsNode(IsOpen(), s_bWaiting, IsOpen() && npc.GetID() == s_NpcId))
		{
			LF_Debug.Info(LF_Dialogue.FEATURE, string.Format("node '%1' ignored: the scene is closed or waits for nothing", nodeId));
			return;
		}

		s_sNode = nodeId;
		s_iMask = mask;
		s_bWaiting = false;
		s_bChoosing = false;
		s_aQueue.Clear();
		spoken.Split(LF_DialogueFlow.SEPARATOR, s_aQueue, true);
		s_iShown++;
		LF_Debug.Info(LF_Dialogue.FEATURE, string.Format("node '%1/%2': says [%3], replies mask %4", s_Config.m_sId, nodeId, spoken, mask));
		NextLine();
	}

	//------------------------------------------------------------------------------------------------
	//! Say the next queued entry, or offer the replies, or end.
	protected static void NextLine()
	{
		IEntity npc = GetGame().GetWorld().FindEntityByID(s_NpcId);
		s_aRows.Clear();
		ShowRows();
		if (!s_aQueue.IsEmpty() && npc)
		{
			string entry = s_aQueue[0];
			s_aQueue.RemoveOrdered(0);
			LF_DialogueLine line = LF_DialogueFlow.FindLine(s_Config, entry);
			string caption = entry;
			if (line)
				caption = line.m_sTextKey;

			s_sLastCaption = LF_DialogueOverrides.Text(caption);
			SetText("Caption", Display(s_sLastCaption));
			SetText("Hint", "#LF-Dialogue_HintLine");
			float hold = LF_DialogueVoice.Say(npc, s_Config, entry);
			s_iLineEndMs = System.GetTickCount() + hold * 1000 + LINE_TAIL_MS;
			// A held confirm key must not skip the line it just brought up.
			s_iGuardUntilMs = System.GetTickCount() + INPUT_GUARD_MS;
			s_bChoosing = false;
			return;
		}

		if (s_iMask == 0)
		{
			string afterHook = s_sAfterHook;
			string afterParam = s_sAfterParam;
			Close("the conversation ended", false);
			RunAfterScene(afterHook, afterParam, npc);
			return;
		}

		LF_DialogueNode node = LF_DialogueFlow.FindNode(s_Config, s_sNode);
		s_iFarewell = -1;
		if (node && node.m_aOptions)
		{
			for (int i = 0; i < node.m_aOptions.Count(); i++)
			{
				if (!LF_DialogueFlow.IsOffered(s_iMask, i))
					continue;

				if (s_iFarewell < 0 && LF_DialogueKeys.IsFarewell(node.m_aOptions[i]))
					s_iFarewell = i;
				else
					s_aRows.Insert(i);
			}
		}

		if (s_aRows.IsEmpty() && s_iFarewell < 0)
		{
			LF_Debug.Error(LF_Dialogue.FEATURE, string.Format("node '%1/%2' offers replies this machine cannot show; leaving", s_Config.m_sId, s_sNode));
			Close("no reply to show", true);
			return;
		}

		s_bChoosing = true;
		s_iFocus = 0;
		s_iGuardUntilMs = System.GetTickCount() + INPUT_GUARD_MS;
		SetText("Hint", "#LF-Dialogue_HintChoose");
		ShowRows();
	}

	//------------------------------------------------------------------------------------------------
	//! A caption or reply as the widget shows it: a `#key` is translated, and the terms in it (#958)
	//! become the pack's or owner's words. An override is plain text and only gets its terms.
	protected static string Display(string text)
	{
		if (text.StartsWith("#"))
			return LF_Terms.Text(text);

		return LF_Terms.Expand(text);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetText(string widget, string text)
	{
		if (!s_wRoot)
			return;

		TextWidget target = TextWidget.Cast(s_wRoot.FindAnyWidget(widget));
		if (target)
			target.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	//! Paint the reply rows: "1. text", the focused one in brass.
	protected static void ShowRows()
	{
		if (!s_wRoot)
			return;

		LF_DialogueNode node = LF_DialogueFlow.FindNode(s_Config, s_sNode);
		for (int row = 0; row < LF_DialogueFlow.MAX_OPTIONS; row++)
		{
			TextWidget target = TextWidget.Cast(s_wRoot.FindAnyWidget("Option" + row));
			if (!target)
				continue;

			bool used = s_bChoosing && s_aRows && row < s_aRows.Count() && node && node.m_aOptions;
			target.SetVisible(used);
			if (!used)
				continue;

			target.SetTextFormat("%1.  %2", LF_DialogueKeys.DigitOfRow(row, s_aRows.Count()).ToString(), Display(LF_DialogueOverrides.Text(node.m_aOptions[s_aRows[row]].m_sTextKey)));
			Focus(target, row == s_iFocus);
		}

		// The last row is always Goodbye, "0.", the widget after the reply rows.
		TextWidget bye = TextWidget.Cast(s_wRoot.FindAnyWidget("Option" + LF_DialogueFlow.MAX_OPTIONS));
		if (!bye)
			return;

		bool showBye = s_bChoosing && s_aRows;
		bye.SetVisible(showBye);
		if (!showBye)
			return;

		bye.SetTextFormat("%1.  %2", LF_DialogueKeys.GOODBYE_DIGIT.ToString(), Display("#LF-Dialogue_Goodbye"));
		Focus(bye, s_iFocus == s_aRows.Count());
	}

	//------------------------------------------------------------------------------------------------
	//! The focused row is brass, the others plain.
	protected static void Focus(TextWidget row, bool focused)
	{
		if (focused)
			row.SetColor(Color.FromRGBA(240, 205, 130, 255));
		else
			row.SetColor(Color.FromRGBA(209, 204, 189, 255));
	}

	//------------------------------------------------------------------------------------------------
	//! Hold the character still for the scene, or let it go.
	protected static void Freeze(bool frozen)
	{
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
			return;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller)
			return;

		controller.SetDisableMovementControls(frozen);
		controller.SetDisableViewControls(frozen);
		controller.SetDisableWeaponControls(frozen);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: pick the reply on a shown row (0-based). The harness calls this too.
	static bool PickRow(int row)
	{
		if (!IsOpen() || !s_bChoosing || !s_aRows || row < 0 || row >= s_aRows.Count())
			return false;

		return PickIndex(s_aRows[row]);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: send the reply with this option index (an index the server offered at this node).
	protected static bool PickIndex(int index)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
			return false;

		s_sAfterHook = string.Empty;
		s_sAfterParam = string.Empty;
		LF_DialogueOption picked = LF_DialogueFlow.Pick(LF_DialogueFlow.FindNode(s_Config, s_sNode), s_iMask, index);
		if (picked && picked.m_sNext.IsEmpty())
		{
			s_sAfterHook = picked.m_sAction;
			s_sAfterParam = picked.m_sParam;
		}

		s_bChoosing = false;
		s_bWaiting = true;
		s_iWaitSinceMs = System.GetTickCount();
		ShowRows();
		SetText("Hint", "");
		controller.LF_AskDialogueChoose(index);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the reply that ended the talk names a hook; let it act on this screen (a shopkeeper's
	//! "show me what you've got" opens the price list).
	protected static void RunAfterScene(string hookName, string param, IEntity npc)
	{
		if (hookName.IsEmpty() || !npc)
			return;

		LF_DialogueHook hook = LF_DialogueHook.Find(hookName);
		if (hook)
			hook.AfterScene(LF_Utils.GetLocalCharacter(), npc, param);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: skip the line that is playing. The harness calls this too.
	static void SkipLine()
	{
		if (!IsOpen() || s_bChoosing || s_bWaiting)
			return;

		IEntity npc = GetGame().GetWorld().FindEntityByID(s_NpcId);
		LF_DialogueVoice.Stop(npc);
		NextLine();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		if (!IsOpen())
			return;

		BaseWorld world = GetGame().GetWorld();
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!world || !world.FindEntityByID(s_NpcId))
		{
			Close("the NPC is gone", true);
			return;
		}

		if (!character || character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
		{
			Close("the player is down", true);
			return;
		}

		int now = System.GetTickCount();
		if (s_bWaiting && now - s_iWaitSinceMs > ANSWER_TIMEOUT_MS)
		{
			LF_Debug.Warn(LF_Dialogue.FEATURE, "the server did not answer; leaving the conversation");
			Close("no answer", true);
			return;
		}

		if (!s_bChoosing && !s_bWaiting && now >= s_iLineEndMs)
		{
			NextLine();
			return;
		}

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		// The menu contexts carry MenuSelect, MenuBack, MenuUp, MenuDown and the LF_Keypad digits
		// for keyboard and pad; they only answer while activated every frame.
		input.ActivateContext("MenuContext");
		input.ActivateContext("MenuWithEditorContext");
		// A key counts when it goes down, not while it stays down (PressEdge, DigitEdge): the harness
		// holds an input for several frames so one slow frame cannot swallow it, and that hold, like a
		// held real key, must act once. Read before the guard so a key held through it is not a new press.
		bool selectDown = input.GetActionTriggered("MenuSelect");
		bool selectPressed = PressEdge(selectDown, s_bSelectHeld);
		s_bSelectHeld = selectDown;
		int digit = -1;
		for (int key = 0; key <= LF_DialogueFlow.MAX_OPTIONS; key++)
		{
			if (input.GetActionTriggered("LF_Keypad" + key))
				digit = key;
		}

		int digitPressed = DigitEdge(digit, s_iDigitHeld);
		s_iDigitHeld = digit;
		if (now < s_iGuardUntilMs)
			return;

		if (input.GetActionTriggered(LF_UIBack.ACTION))
		{
			Back();
			return;
		}

		// 0 leaves at any moment, like Back.
		if (digitPressed == LF_DialogueKeys.GOODBYE_DIGIT)
		{
			Goodbye();
			return;
		}

		if (!s_bChoosing)
		{
			if (!s_bWaiting && selectPressed)
				SkipLine();

			return;
		}

		int replies = s_aRows.Count();
		if (digitPressed >= 1 && digitPressed <= replies)
		{
			PickRow(LF_DialogueKeys.RowOfDigit(digitPressed, replies));
			return;
		}

		bool down = input.GetActionTriggered("MenuDown");
		bool up = input.GetActionTriggered("MenuUp");
		int step = ReadStep(down, up, s_bStepHeld);
		s_bStepHeld = down || up;

		if (step != 0)
		{
			s_iFocus = LF_DialogueKeys.Step(s_iFocus, step, replies);
			ShowRows();
			return;
		}

		if (!selectPressed)
			return;

		if (LF_DialogueKeys.IsGoodbye(s_iFocus, replies))
			Goodbye();
		else
			PickRow(s_iFocus);
	}

	//------------------------------------------------------------------------------------------------
	//! True on the tick a key goes down: down now and not down on the tick before.
	static bool PressEdge(bool down, bool wasDown)
	{
		return down && !wasDown;
	}

	//------------------------------------------------------------------------------------------------
	//! The digit key that went down this tick, or -1: `digit` is the key down now (-1 none), `wasDigit`
	//! the one down on the tick before. A key still held from the last tick is not pressed again.
	static int DigitEdge(int digit, int wasDigit)
	{
		if (digit == wasDigit)
			return -1;

		return digit;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the player chose Goodbye (the "0" row, key 0, or confirm on it). Leaves the talk the
	//! way Back does: the controls, camera and HUD come back and the server frees the NPC.
	//! \return true when this call left the conversation.
	static bool Goodbye()
	{
		if (!IsOpen())
			return false;

		// The NPC has its own farewell here: pick it, so it says goodbye (voiced) and ends the talk.
		if (s_bChoosing && s_iFarewell >= 0 && PickIndex(s_iFarewell))
		{
			LF_Debug.Info(LF_Dialogue.FEATURE, "the player said goodbye; the NPC answers with its farewell");
			return true;
		}

		Close("the player said goodbye", true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The focus step one tick asks for: +1 down, -1 up, 0 none. A key still held from the last tick
	//! does not step again, so Down then Up always returns to the row it left (#1715).
	static int ReadStep(bool down, bool up, bool wasHeld)
	{
		if (wasHeld)
			return 0;

		if (down)
			return 1;

		if (up)
			return -1;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: close the scene and give the player back. Safe when it is already closed.
	//! \param tellServer The server does not know yet (the player left, or this machine gave up).
	static void Close(string reason, bool tellServer)
	{
		if (!IsOpen())
			return;

		GetGame().GetCallqueue().Remove(Tick);
		GetGame().GetCallqueue().CallLater(UnbindBack, 0, false);
		BaseWorld world = GetGame().GetWorld();
		if (world)
		{
			IEntity npc = world.FindEntityByID(s_NpcId);
			LF_DialogueVoice.Stop(npc);
			LF_DialogueVoice.Attend(npc, false);
		}

		LF_DialogueVoice.HoldMouth(null, -1);

		if (s_wRoot)
			s_wRoot.RemoveFromHierarchy();

		Freeze(false);
		LF_DialogueCamera.Stop();
		LF_DialogueFacing.End();
		string id = s_Config.m_sId;
		ResetStatics();
		LF_Debug.Info(LF_Dialogue.FEATURE, string.Format("scene with '%1' closed: %2", id, reason));
		if (!tellServer)
			return;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller)
			controller.LF_AskDialogueLeave();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_DialogueScene's statics (LF_StaticReset finds it by reflection).
class LF_DialogueScene_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_DialogueScene";
	}

	override void Apply()
	{
		LF_DialogueScene.ResetStatics();
	}
}
