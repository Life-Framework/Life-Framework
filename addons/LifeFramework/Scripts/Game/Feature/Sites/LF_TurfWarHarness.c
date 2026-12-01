//------------------------------------------------------------------------------------------------
//! Harness verb `turfwar <action> [a] [b] [c]` (#5935, proof `turf-war`): the stand-ins the lapsed-war,
//! three-village and barn-rent beats need where a real step is a day long. Server side, behind the
//! harness gate. Everything the proof is about (the desk's declaration checks and fee, the lapse sweep
//! and its pole forfeit, the radio line, the street tax at the pub counter, the rent sweep and its
//! debit from the fund) is the real code; the verb only moves the clock and the starting positions.
//!   hold <pole> <gang> [seconds]  the named gang holds the pole with `seconds` of hold already (default
//!                                 600); the other poles keep their holders (`turfdemo` replaces all)
//!   prep <gang>                   tops the gang up to the war rules' member minimum with stand-in
//!                                 members and puts the war fee in its fund
//!   declare <gang>                the caller's gang declares war on <gang> through LF_OrgWarDesk, the
//!                                 desk the war sheet calls (rights, member minimum, fee from the fund)
//!   lapse                         moves the war clock past the answer window of every open declaration
//!                                 (the pack window is 900 s) and runs the real war sweep
//!   fund <n>                      sets the caller's gang fund to exactly n
//!   rentday                       runs the hideout rent sweep one day on (the real LF_HideoutRent.Sweep)
//!   state                         one line: org, fund and the poles the caller's gang holds
class LF_TurfWarHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "turfwar";
	static const string STAND_IN = "harness-turfwar-member-";

	//------------------------------------------------------------------------------------------------
	protected static string PolesOf(string orgId)
	{
		array<string> poleIds = {};
		array<string> holders = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, holders, holdSeconds);
		string poles;
		for (int i = 0; i < poleIds.Count(); i++)
		{
			if (holders[i] != orgId)
				continue;

			if (!poles.IsEmpty())
				poles += ",";

			poles += poleIds[i];
		}

		if (poles.IsEmpty())
			poles = "none";

		return poles;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: "ok <detail>" or "error <reason>".
	static string Run(IEntity character, string action, string a, string b, string c)
	{
		string characterId = LF_Hideout.CharacterIdOf(character);
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);

		if (action == "state")
		{
			if (!org)
				return "ok org=none fund=-1 poles=none";

			return string.Format("ok org=%1 fund=%2 poles=%3", org.GetId(), org.GetFund(), PolesOf(org.GetId()));
		}

		if (action == "hold")
		{
			LF_Organization holder = LF_OrganizationManager.FindByName(b);
			if (a.IsEmpty() || !holder)
				return "error no_pole_or_gang";

			int seconds = 600;
			if (!c.IsEmpty())
				seconds = c.ToInt();

			array<string> poleIds = {};
			array<string> holders = {};
			array<int> held = {};
			LF_TurfPoles.Holders(poleIds, holders, held);
			int at = poleIds.Find(a);
			if (at < 0)
			{
				poleIds.Insert(a);
				holders.Insert(holder.GetId());
				held.Insert(seconds);
			}
			else
			{
				holders[at] = holder.GetId();
				held[at] = seconds;
			}

			LF_TurfPoles.RestoreHolders(poleIds, holders, held);
			return string.Format("ok pole=%1 holder=%2 poles=%3", a, holder.GetId(), PolesOf(holder.GetId()));
		}

		if (action == "prep")
		{
			LF_Organization gang = LF_OrganizationManager.FindByName(a);
			if (!gang)
				return "error no_gang";

			LF_OrgWarRules rules = LF_OrgWarConfig.Rules();
			int n = 0;
			while (gang.GetMemberCount() < rules.m_iMinMembers && n < 20)
			{
				n++;
				gang.AddMember(STAND_IN + gang.GetId() + "-" + n, LF_OrganizationConfig.RANK_MEMBER);
			}

			if (gang.GetFund() < rules.m_iFee)
				gang.SetFund(rules.m_iFee);

			return string.Format("ok org=%1 members=%2 fund=%3 fee=%4 window=%5", gang.GetId(), gang.GetMemberCount(), gang.GetFund(), rules.m_iFee, rules.m_iAnswerSeconds);
		}

		if (action == "declare")
		{
			LF_Organization target = LF_OrganizationManager.FindByName(a);
			if (!org || !target)
				return "error no_gang";

			string warId;
			string refusal = LF_OrgWarDesk.Declare(characterId, LF_Utils.GetPlayerUid(character), target.GetId(), warId);
			if (!refusal.IsEmpty())
				return "error refused_" + refusal;

			return string.Format("ok war=%1 declarer=%2 target=%3 fund=%4", warId, org.GetId(), target.GetId(), org.GetFund());
		}

		if (action == "lapse")
		{
			int latest = 0;
			int open = 0;
			array<ref LF_OrgWarRecord> wars = LF_OrgWars.ExportAll();
			foreach (LF_OrgWarRecord war : wars)
			{
				if (!war || war.m_eState != LF_EOrgWarState.DECLARED)
					continue;

				open++;
				int due = war.m_iDeclaredAt + war.m_iAnswerWindowSec + 1;
				if (due > latest)
					latest = due;
			}

			if (open == 0)
				return "error no_open_declaration";

			int closed = LF_OrgWarSweep.SweepAt(latest);
			LF_Debug.Info(FEATURE, string.Format("turfwar lapse: %1 declaration(s) open, clock moved to %2, %3 closed", open, latest, closed));
			return string.Format("ok open=%1 closed=%2", open, closed);
		}

		if (action == "fund")
		{
			if (!org)
				return "error no_gang";

			org.SetFund(a.ToInt());
			return "ok fund=" + org.GetFund();
		}

		if (action == "rentday")
		{
			LF_HideoutRentState rent = LF_HideoutRent.Find(LF_HideoutNightHarness.HIDEOUT);
			if (!rent)
				return "error no_rent_row";

			int released = LF_HideoutRent.Sweep(rent.m_iPaidUntil + 1);
			return string.Format("ok released=%1", released);
		}

		return "error unknown_action";
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_TurfWarHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessTurfWar(cmd.Id, cmd.Arg1, cmd.Arg2, cmd.Arg3, cmd.Arg4);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessTurfWar(int commandId, string action, string a, string b, string c)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessTurfWar(commandId, action, a, b, c, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessTurfWar, commandId, action, a, b, c);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessTurfWar(int commandId, string action, string a, string b, string c)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, LF_TurfWarHarness.VERB);
		LF_ApplyHarnessTurfWar(commandId, action, a, b, c, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessTurfWar(int commandId, string action, string a, string b, string c, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_TurfWarHarness.Run(this, action, a, b, c);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}
