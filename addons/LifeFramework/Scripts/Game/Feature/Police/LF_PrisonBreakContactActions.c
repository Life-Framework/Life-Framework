//------------------------------------------------------------------------------------------------
//! The prison break contact's rows (#5311, BB-3): "Ask about the cell" says what a break is still
//! missing, "Start the job" begins the prep. Both sit on the NPC that carries LF_PrisonBreakContactComponent;
//! the answer is a spoken line (a toast in the contact's name), never a window. The decision is the
//! server's (LF_PrisonBreakContact): the client only chooses whether to show the row.
class LF_PrisonBreakContactAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.CheckBox, "On: this row is 'Start the job'. Off: it is 'Ask about the cell'.")]
	protected bool m_bStart;

	//------------------------------------------------------------------------------------------------
	bool IsStartRow()
	{
		return m_bStart;
	}

	//------------------------------------------------------------------------------------------------
	//! The rows work on a contact NPC in a world with the Police system on. "Start the job" shows only to a
	//! free member of an organisation; the server also knows whether one of the crew is inside and decides
	//! then (the replicated organisation view carries no jail state).
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police") || !LF_PrisonBreakContactComponent.Of(GetOwner()))
			return false;

		if (!m_bStart)
			return true;

		LF_OrgView view = LF_OrgReplication.ViewOf(user);
		if (!view || view.m_sOrgId.IsEmpty())
			return false;

		if (!Replication.IsServer())
			return true;

		string uid = LF_PrisonBreakEvent.KeyOf(user);
		return LF_PrisonBreakContact.OffersStart(true, !LF_Jail.IsServing(uid), LF_PrisonBreakContact.MembersServing(uid));
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (m_bStart)
			outName = "#LF-PrisonBreak_ActionStart";
		else
			outName = "#LF-PrisonBreak_ActionAsk";

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PrisonBreakContactAction"))
			return;

		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		if (!LF_PrisonBreakContactComponent.Of(pOwnerEntity))
			return;

		if (!LF_PrisonBreakContact.InReach(vector.Distance(pOwnerEntity.GetOrigin(), pUserEntity.GetOrigin())))
		{
			LF_Debug.Warn(LF_PrisonBreakContact.FEATURE, "contact row refused: the player is not at the contact");
			return;
		}

		string uid = LF_PrisonBreakEvent.KeyOf(pUserEntity);
		string arg;
		string line;
		if (m_bStart)
		{
			bool started;
			line = LF_PrisonBreakContact.Start(uid, started, arg);
		}
		else
		{
			line = LF_PrisonBreakContact.Ask(uid, arg);
		}

		LF_Utils.NotifyEntity(pUserEntity, line, "#LF-PrisonBreak_Contact", 8.0, arg);

		// The contact says it aloud too, in his recorded voice, when the pack names his dialogue (LF_PrisonBreakConfig.m_sContactDialogue).
		LF_PrisonBreakContact.Say(pOwnerEntity, line);
	}
}
