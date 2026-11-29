//------------------------------------------------------------------------------------------------
//! Server-side membership offers (M1-17). A leader facing someone makes an offer; the invitee
//! joins only by facing that leader and choosing Join. The offer is session state: it is not
//! saved, and it lapses after LF_OrgConfig.OfferMs(). Joining goes through
//! LF_OrganizationManager.Invite, which checks the leader's rank again at that moment.
//------------------------------------------------------------------------------------------------
enum LF_EOrgOfferResult
{
	OFFERED,
	JOINED,
	REFUSED_NO_ORG,
	REFUSED_RANK,
	REFUSED_SELF,
	REFUSED_ALREADY_MEMBER,
	REFUSED_NO_OFFER,
	REFUSED_WRONG_INVITER,
	REFUSED_EXPIRED
}

//------------------------------------------------------------------------------------------------
class LF_OrgOffer : Managed
{
	string m_sOrgId;
	string m_sInviterCharacterId;
	int m_iInviterPlayerId;
	float m_fExpiresMs;
}

//------------------------------------------------------------------------------------------------
class LF_OrgInvites
{
	//! Invitee character id -> the one offer they hold (a newer offer replaces it).
	protected static ref map<string, ref LF_OrgOffer> s_mOffers;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mOffers = null;
	}

	//------------------------------------------------------------------------------------------------
	//! World time in ms on this machine, 0 without a world (a LOGIC test passes its own clock).
	static float Now()
	{
		if (!GetGame() || !GetGame().GetWorld())
			return 0;

		return GetGame().GetWorld().GetWorldTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: inviter offers targetCharacterId a place in the inviter's organization.
	static LF_EOrgOfferResult Offer(string inviterCharacterId, int inviterPlayerId, string targetCharacterId, float nowMs)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(inviterCharacterId);
		if (!org)
			return Refused("offer", LF_EOrgOfferResult.REFUSED_NO_ORG, inviterCharacterId, targetCharacterId);

		if (targetCharacterId.IsEmpty() || targetCharacterId == inviterCharacterId)
			return Refused("offer", LF_EOrgOfferResult.REFUSED_SELF, inviterCharacterId, targetCharacterId);

		if (!org.Allows(inviterCharacterId, LF_EOrganizationPermission.INVITE))
			return Refused("offer", LF_EOrgOfferResult.REFUSED_RANK, inviterCharacterId, targetCharacterId);

		if (LF_OrganizationManager.GetByCharacter(targetCharacterId))
			return Refused("offer", LF_EOrgOfferResult.REFUSED_ALREADY_MEMBER, inviterCharacterId, targetCharacterId);

		LF_OrgOffer offer = new LF_OrgOffer();
		offer.m_sOrgId = org.GetId();
		offer.m_sInviterCharacterId = inviterCharacterId;
		offer.m_iInviterPlayerId = inviterPlayerId;
		offer.m_fExpiresMs = nowMs + LF_OrgConfig.OfferMs();
		if (!s_mOffers)
			s_mOffers = new map<string, ref LF_OrgOffer>();

		s_mOffers.Set(targetCharacterId, offer);
		LF_Debug.Info("Organizations", string.Format("offer org=%1 from=%2 to=%3", org.GetId(), inviterCharacterId, targetCharacterId));
		return LF_EOrgOfferResult.OFFERED;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: targetCharacterId takes the offer inviterCharacterId made. Joins at member rank.
	static LF_EOrgOfferResult Accept(string targetCharacterId, string inviterCharacterId, float nowMs)
	{
		LF_OrgOffer offer = Pending(targetCharacterId, nowMs);
		if (!offer)
			return Refused("join", LF_EOrgOfferResult.REFUSED_NO_OFFER, inviterCharacterId, targetCharacterId);

		if (offer.m_sInviterCharacterId != inviterCharacterId)
			return Refused("join", LF_EOrgOfferResult.REFUSED_WRONG_INVITER, inviterCharacterId, targetCharacterId);

		s_mOffers.Remove(targetCharacterId);
		if (LF_OrganizationManager.GetByCharacter(targetCharacterId))
			return Refused("join", LF_EOrgOfferResult.REFUSED_ALREADY_MEMBER, inviterCharacterId, targetCharacterId);

		if (!LF_OrganizationManager.Invite(offer.m_sOrgId, inviterCharacterId, targetCharacterId))
			return Refused("join", LF_EOrgOfferResult.REFUSED_RANK, inviterCharacterId, targetCharacterId);

		LF_Debug.Info("Organizations", string.Format("joined org=%1 member=%2 invited by %3", offer.m_sOrgId, targetCharacterId, inviterCharacterId));
		return LF_EOrgOfferResult.JOINED;
	}

	//------------------------------------------------------------------------------------------------
	//! The live offer a character holds, or null. A lapsed offer is dropped here.
	static LF_OrgOffer Pending(string targetCharacterId, float nowMs)
	{
		if (!s_mOffers || targetCharacterId.IsEmpty())
			return null;

		LF_OrgOffer offer = s_mOffers.Get(targetCharacterId);
		if (!offer)
			return null;

		if (nowMs > offer.m_fExpiresMs || !LF_OrganizationManager.Get(offer.m_sOrgId))
		{
			s_mOffers.Remove(targetCharacterId);
			LF_Debug.Info("Organizations", string.Format("offer to %1 lapsed", targetCharacterId));
			return null;
		}

		return offer;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_EOrgOfferResult Refused(string what, LF_EOrgOfferResult result, string inviterCharacterId, string targetCharacterId)
	{
		LF_Debug.Info("Organizations", string.Format("%1 refused: %2 (inviter %3, invitee %4)", what, typename.EnumToString(LF_EOrgOfferResult, result), inviterCharacterId, targetCharacterId));
		return result;
	}
}

//------------------------------------------------------------------------------------------------
//! The hideout yard off the registry alley is leased at the ledger. One organization holds it;
//! its members open the gate (LF_Hideout.AllowsUnlock). Taking the lease locks the gate. The lease
//! takes the first day's rent from the gang fund (#5293, LF_HideoutRent); the rent sweep takes the rest.
enum LF_EOrgLease
{
	FREE,
	OURS,
	TAKEN
}

//------------------------------------------------------------------------------------------------
class LF_OrgHideoutLease
{
	//------------------------------------------------------------------------------------------------
	static LF_EOrgLease StateFor(string orgId, string hideoutId)
	{
		string owner = LF_Hideout.GetOwner(hideoutId);
		if (owner.IsEmpty() || !LF_OrganizationManager.Get(owner))
			return LF_EOrgLease.FREE;

		if (owner == orgId)
			return LF_EOrgLease.OURS;

		return LF_EOrgLease.TAKEN;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a character with the buy right takes the free hideout for their organization. The first
	//! day's rent (LF_OrgConfig.HideoutRentPerDay) comes out of the fund at once; a fund short of it is
	//! refused, and a lease refused after the charge gives the rent back.
	//! \param nowUnix Unix seconds the lease is signed at; 0 reads the clock.
	static bool Lease(string characterId, string hideoutId, int nowUnix = 0)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
		{
			LF_Debug.Info("Organizations", "lease refused: no organization");
			return false;
		}

		if (!org.Allows(characterId, LF_EOrganizationPermission.BUY_UPGRADE))
		{
			LF_Debug.Info("Organizations", string.Format("lease refused: %1 lacks the rank", characterId));
			return false;
		}

		if (StateFor(org.GetId(), hideoutId) != LF_EOrgLease.FREE)
		{
			LF_Debug.Info("Organizations", string.Format("lease refused: %1 is not free", hideoutId));
			return false;
		}

		int paid = LF_HideoutRent.TakeFirstDay(org, hideoutId);
		if (paid < 0)
			return false;

		if (!LF_Hideout.Assign(hideoutId, org.GetId()))
		{
			if (paid > 0)
			{
				org.Credit(paid);
				LF_Debug.Warn("Organizations", string.Format("lease refused after the rent: %1, rent %2 returned, fund %3", hideoutId, paid, org.GetFund()));
			}

			return false;
		}

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		LF_HideoutRent.Start(hideoutId, org.GetId(), now, true);

		// A new lease starts with the gate shut: only members open it from here on.
		LF_Hideout.LockDoor(characterId, hideoutId);

		LF_Debug.Info("Organizations", string.Format("lease org=%1 hideout=%2 rent=%3 fund=%4", org.GetId(), hideoutId, paid, org.GetFund()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a character with the buy right gives the hideout lease back (#2572). Only the organization
	//! that holds the lease may end it, and LF_Hideout.Release locks the gate and drops the held ground.
	//! \return true when the lease is FREE now because of this call.
	static bool Release(string characterId, string hideoutId)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
		{
			LF_Debug.Warn("Organizations", string.Format("lease release refused: %1 has no organization", characterId));
			return false;
		}

		if (!org.Allows(characterId, LF_EOrganizationPermission.BUY_UPGRADE))
		{
			LF_Debug.Warn("Organizations", string.Format("lease release refused: %1 lacks the rank", characterId));
			return false;
		}

		if (StateFor(org.GetId(), hideoutId) != LF_EOrgLease.OURS)
		{
			LF_Debug.Warn("Organizations", string.Format("lease release refused: org=%1 does not hold %2", org.GetId(), hideoutId));
			return false;
		}

		if (!LF_Hideout.Release(hideoutId, "given up"))
			return false;

		LF_Debug.Info("Organizations", string.Format("lease given up org=%1 hideout=%2 by %3", org.GetId(), hideoutId, characterId));
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_OrgInvites's statics (LF_StaticReset finds it by reflection).
class LF_OrgInvites_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_OrgInvites";
	}

	override void Apply()
	{
		LF_OrgInvites.Reset();
	}
}
