//------------------------------------------------------------------------------------------------
//! Conversations with NPCs: the server side. The server owns where each player is in a
//! conversation. A client asks to start one with an NPC and then names a reply by its index; the
//! server checks the player still stands at the NPC and that it offered that reply, runs the
//! reply's action, and answers with ids only: the node, what the NPC says, and which replies are
//! offered. Camera, captions and voice are the client's (LF_DialogueScene, LF_DialogueVoice).
//! Sessions are not saved: a restart or a disconnect ends the conversation.
//------------------------------------------------------------------------------------------------
class LF_DialogueSession : Managed
{
	//! Server-local id of the NPC; never sent.
	EntityID m_NpcId;
	string m_sNode;
	//! Replies offered at m_sNode, as sent to the client.
	int m_iMask;
}

class LF_Dialogue
{
	static const string FEATURE = "Dialogue";
	//! The talk action shows within 3 m; the server allows a little more for lag.
	static const float REACH = 4.0; // lf-fixed: follows the talk action's own 3 m, not a balance value

	protected static ref map<int, ref LF_DialogueSession> s_mSessions;
	protected static ref map<string, ref LF_DialogueConfig> s_mById;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mSessions = null;
		s_mById = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The playable dialogue the registry names `id` (pack patches applied), loaded once; null (logged)
	//! when no addon registers it or it is broken. For a line another feature speaks (AnnounceAs).
	static LF_DialogueConfig ConfigById(string id)
	{
		if (id.IsEmpty())
			return null;

		if (!s_mById)
			s_mById = new map<string, ref LF_DialogueConfig>();

		LF_DialogueConfig config;
		if (s_mById.Find(id, config))
			return config;

		ResourceName path = LF_DialogueRegistry.Resolve(id);
		if (!path.IsEmpty())
			config = LF_DialogueConfig.Layered(path);

		s_mById.Set(id, config);
		return config;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<int, ref LF_DialogueSession> Sessions()
	{
		if (!s_mSessions)
			s_mSessions = new map<int, ref LF_DialogueSession>();

		return s_mSessions;
	}

	//------------------------------------------------------------------------------------------------
	//! The session of a player, or null.
	static LF_DialogueSession SessionOf(int playerId)
	{
		return Sessions().Get(playerId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: opens a session for the player at the NPC (replacing any they had). Start uses it.
	static LF_DialogueSession Track(int playerId, EntityID npcId)
	{
		LF_DialogueSession session = new LF_DialogueSession();
		session.m_NpcId = npcId;
		Sessions().Set(playerId, session);
		return session;
	}

	//------------------------------------------------------------------------------------------------
	//! How many players hold a session.
	static int SessionCount()
	{
		return Sessions().Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a player left the server. Player ids are reused by the next arrival, so the session
	//! must not outlive the connection. Nothing is sent: the client is gone.
	static void Forget(int playerId)
	{
		if (!s_mSessions)
			return;

		if (s_mSessions.Contains(playerId))
			LF_Debug.Info(FEATURE, string.Format("player %1 left the server mid-conversation", playerId));

		s_mSessions.Remove(playerId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: counts one dialogue ask against the player's QUEST bucket. A refused ask closes the
	//! player's scene at once, so the client is not left waiting for its 5 s watchdog.
	static bool Admit(SCR_PlayerController controller, string request)
	{
		if (!controller)
			return false;

		if (LF_RateLimit.Allow(controller.GetPlayerId(), LF_ERequestKind.QUEST, request, false))
			return true;

		End(controller, true);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static bool InReach(IEntity player, IEntity npc)
	{
		return player && npc && vector.Distance(player.GetOrigin(), npc.GetOrigin()) <= REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a player asks to talk to an NPC. \return True when the conversation opened.
	static bool Start(SCR_PlayerController controller, IEntity npc)
	{
		if (!Replication.IsServer() || !controller)
			return false;

		int playerId = controller.GetPlayerId();
		IEntity player = controller.GetControlledEntity();
		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		// Every refusal closes the scene the client already opened, or it waits out its 5 s watchdog frozen.
		if (!LF_Utils.IsAliveState(player))
		{
			LF_Debug.Warn(FEATURE, string.Format("start refused for player %1: the character is not alive", playerId));
			controller.LF_DialogueClose();
			return false;
		}

		if (LF_NpcStun.BlocksTalk(npc))
		{
			LF_Debug.Info(FEATURE, string.Format("start refused for player %1: the NPC is stunned", playerId));
			controller.LF_DialogueClose();
			return false;
		}

		if (!config || !InReach(player, npc))
		{
			LF_Debug.Warn(FEATURE, string.Format("start refused for player %1: no playable dialogue on that NPC, or not within %2 m", playerId, REACH));
			controller.LF_DialogueClose();
			return false;
		}

		LF_DialogueSession session = Track(playerId, npc.GetID());
		LF_Debug.Info(FEATURE, string.Format("player %1 talks to '%2'", playerId, config.m_sId));
		// A live resident opens on the greeting for how they feel about this player (#2908).
		Enter(controller, session, npc, config, LF_ResidentTalk.StartNode(player, npc, config), null);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a player picks reply `index` of the node it is on. \return True when it was taken.
	static bool Choose(SCR_PlayerController controller, int index)
	{
		if (!Replication.IsServer() || !controller)
			return false;

		int playerId = controller.GetPlayerId();
		LF_DialogueSession session = SessionOf(playerId);
		if (!session)
		{
			LF_Debug.Warn(FEATURE, string.Format("reply %1 refused for player %2: not in a conversation", index, playerId));
			// The client is waiting for an answer: tell it the talk is over.
			controller.LF_DialogueClose();
			return false;
		}

		IEntity player = controller.GetControlledEntity();
		IEntity npc = GetGame().GetWorld().FindEntityByID(session.m_NpcId);
		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		if (!LF_Utils.IsAliveState(player) || !config || !InReach(player, npc) || LF_NpcStun.BlocksTalk(npc))
		{
			LF_Debug.Warn(FEATURE, string.Format("reply %1 refused for player %2: the player is down, or the NPC is gone, out of reach or stunned; conversation ended", index, playerId));
			End(controller, true);
			return false;
		}

		LF_DialogueNode node = LF_DialogueFlow.FindNode(config, session.m_sNode);
		LF_DialogueOption option = LF_DialogueFlow.Pick(node, session.m_iMask, index);
		// The condition is asked again: the world may have changed since the replies were offered.
		if (!option || !LF_DialogueHook.Offers(option, player, npc))
		{
			LF_Debug.Warn(FEATURE, string.Format("reply %1 refused for player %2 at '%3/%4': not offered; conversation ended", index, playerId, config.m_sId, session.m_sNode));
			// The client is waiting for the next node, which will not come: end the talk on both sides.
			End(controller, true);
			return false;
		}

		array<string> spoken = {};
		if (!option.m_sAction.IsEmpty())
		{
			LF_DialogueHook hook = LF_DialogueHook.Find(option.m_sAction);
			if (hook)
				hook.Run(player, npc, option.m_sParam, spoken);
		}

		LF_Debug.Info(FEATURE, string.Format("player %1 at '%2/%3' picked reply %4 (action '%5', said %6 key(s))", playerId, config.m_sId, session.m_sNode, index, option.m_sAction, spoken.Count()));
		if (option.m_sNext.IsEmpty())
		{
			// A reply that ends the talk can still have had an answer; show it, then close.
			Sessions().Remove(playerId);
			string last = LF_DialogueFlow.SpokenList(config, null, spoken);
			controller.LF_DialogueShow(LF_NetworkUtils.GetRplId(npc), "", last, 0);
			Overhear(playerId, npc, config, last);
			return true;
		}

		Enter(controller, session, npc, config, option.m_sNext, spoken);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: move a session to a node and tell the client what the NPC says and what is offered.
	protected static void Enter(SCR_PlayerController controller, LF_DialogueSession session, IEntity npc, LF_DialogueConfig config, string nodeId, array<string> spoken)
	{
		LF_DialogueNode node = LF_DialogueFlow.FindNode(config, nodeId);
		IEntity player = controller.GetControlledEntity();
		array<bool> allowed = {};
		if (node && node.m_aOptions)
		{
			foreach (LF_DialogueOption option : node.m_aOptions)
				allowed.Insert(LF_DialogueHook.Offers(option, player, npc));
		}

		session.m_sNode = nodeId;
		session.m_iMask = LF_DialogueFlow.OptionMask(node, allowed);
		string list = LF_DialogueFlow.SpokenList(config, node, spoken);
		if (session.m_iMask == 0)
			Sessions().Remove(controller.GetPlayerId());

		controller.LF_DialogueShow(LF_NetworkUtils.GetRplId(npc), nodeId, list, session.m_iMask);
		Overhear(controller.GetPlayerId(), npc, config, list);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the talk is over (the player left, walked off, or the NPC is gone).
	//! \param tellClient Close the scene on the client too (it did not ask for the end itself).
	static void End(SCR_PlayerController controller, bool tellClient)
	{
		if (!Replication.IsServer() || !controller)
			return;

		int playerId = controller.GetPlayerId();
		if (Sessions().Contains(playerId))
		{
			Sessions().Remove(playerId);
			LF_Debug.Info(FEATURE, string.Format("player %1 left the conversation", playerId));
		}

		if (tellClient)
			controller.LF_DialogueClose();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the NPC says the line voiced for `key` (its `for_key`) to everyone within its hear
	//! range, outside any conversation: another feature's moment, such as a robbery's begging
	//! (LF_RobHold). A key with no voiced line is logged and not sent.
	static void Announce(IEntity npc, string key)
	{
		if (!Replication.IsServer())
			return;

		LF_DialogueConfig config = LF_DialogueComponent.ConfigOf(npc);
		if (!config)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said: the NPC has no playable dialogue", key));
			return;
		}

		string line = LF_DialogueFlow.SpokenFor(config, key);
		if (line == key)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said: '%2' has no line voiced for that key", key, config.m_sId));
			return;
		}

		LF_Debug.Info(FEATURE, string.Format("'%1' says '%2' to whoever is near", config.m_sId, line));
		Overhear(0, npc, config, line);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the NPC says the line `key` has in another dialogue (`dialogueId`, by the registry), not
	//! in its own: a moment of a feature that has its own voice, such as the crew job's attendant
	//! (LF_CrewRob). Clients resolve the same dialogue by id (LF_DialogueVoice.SayList).
	//! \return True when the line was sent.
	static bool AnnounceAs(IEntity npc, string dialogueId, string key)
	{
		if (!Replication.IsServer() || !npc)
			return false;

		LF_DialogueConfig config = ConfigById(dialogueId);
		if (!config)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said: no playable dialogue '%2'", key, dialogueId));
			return false;
		}

		string lineId = LF_DialogueFlow.SpokenFor(config, key);
		if (lineId == key)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said: '%2' has no line voiced for that key", key, dialogueId));
			return false;
		}

		LF_Debug.Info(FEATURE, string.Format("an NPC says '%1/%2' to whoever is near", dialogueId, lineId));
		Overhear(0, npc, config, LF_DialogueFlow.EntryFrom(dialogueId, lineId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: ONE player hears the line `key` has in dialogue `dialogueId`, whatever their distance: a
	//! voice on a radio, which has no body to stand near (the prison break's police radio, LF_PrisonBreakNotice).
	//! `source` is the entity the sound plays from, the listener's own body; a dialogue with no hear range
	//! is a radio and poses no face. \return True when the line was sent.
	static bool AnnounceToPlayer(int playerId, IEntity source, string dialogueId, string key)
	{
		if (!Replication.IsServer() || !source)
			return false;

		LF_DialogueConfig config = ConfigById(dialogueId);
		if (!config)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said to player %2: no playable dialogue '%3'", key, playerId, dialogueId));
			return false;
		}

		string lineId = LF_DialogueFlow.SpokenFor(config, key);
		if (lineId == key)
		{
			LF_Debug.Warn(FEATURE, string.Format("'%1' not said to player %2: '%3' has no line voiced for that key", key, playerId, dialogueId));
			return false;
		}

		SCR_PlayerController listener = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!listener)
			return false;

		LF_Debug.Info(FEATURE, string.Format("player %1 hears '%2/%3' on the radio", playerId, dialogueId, lineId));
		listener.LF_DialogueHear(LF_NetworkUtils.GetRplId(source), LF_DialogueFlow.EntryFrom(dialogueId, lineId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: players standing near the NPC hear what it says to the talker.
	protected static void Overhear(int talkerId, IEntity npc, LF_DialogueConfig config, string list)
	{
		if (config.m_fHearRange <= 0 || list.IsEmpty())
			return;

		PlayerManager players = GetGame().GetPlayerManager();
		if (!players)
			return;

		array<int> ids = {};
		players.GetPlayers(ids);
		RplId npcId = LF_NetworkUtils.GetRplId(npc);
		int heard = 0;
		foreach (int id : ids)
		{
			if (id == talkerId)
				continue;

			IEntity body = players.GetPlayerControlledEntity(id);
			if (!body || vector.Distance(body.GetOrigin(), npc.GetOrigin()) > config.m_fHearRange)
				continue;

			SCR_PlayerController other = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (!other)
				continue;

			other.LF_DialogueHear(npcId, list);
			heard++;
		}

		if (heard > 0)
			LF_Debug.Info(FEATURE, string.Format("%1 bystander(s) hear '%2' say: %3", heard, config.m_sId, list));
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Dialogue's statics (LF_StaticReset finds it by reflection).
class LF_Dialogue_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Dialogue";
	}

	override void Apply()
	{
		LF_Dialogue.ResetStatics();
	}
}
