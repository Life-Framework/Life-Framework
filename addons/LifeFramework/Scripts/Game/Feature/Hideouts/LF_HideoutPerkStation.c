//------------------------------------------------------------------------------------------------
//! Who may work a hideout machine (HO-6, #5302). A chain station that carries LF_HideoutMachineComponent
//! asks here. The contract for chapter 5: the press is a LF_ChainStationComponent (chain "tobacco", step
//! "press") plus LF_HideoutMachineComponent with the hideout id and required perk PRESS.
class LF_HideoutPerkStation
{
	//------------------------------------------------------------------------------------------------
	//! Server: true when the user may work the machine. NONE keeps the old rule (the holding organization
	//! plus its processing upgrade). A required perk lets every member of the holding organization in, and
	//! only when the hideout offers that perk, so a station on a GARAGE site refuses everyone.
	static bool Allows(IEntity user, LF_HideoutMachineComponent machine)
	{
		if (!machine)
			return false;

		LF_EHideoutPerk required = machine.GetRequiredPerk();
		string hideoutId = machine.GetHideoutId();
		if (required == LF_EHideoutPerk.NONE)
			return LF_Hideout.CanProcessUser(user, hideoutId);

		if (!Replication.IsServer())
			return false;

		if (LF_Hideout.PerkOf(hideoutId) != required)
		{
			LF_Debug.Warn("Hideout", string.Format("perk station refused: hideout %1 offers %2, the station needs %3", hideoutId, typename.EnumToString(LF_EHideoutPerk, LF_Hideout.PerkOf(hideoutId)), typename.EnumToString(LF_EHideoutPerk, required)));
			return false;
		}

		string ownerId = LF_Hideout.GetOwner(hideoutId);
		string characterId = LF_Hideout.CharacterIdOf(user);
		if (ownerId.IsEmpty() || characterId.IsEmpty())
		{
			LF_Debug.Warn("Hideout", string.Format("perk station refused at %1: no holder or no character", hideoutId));
			return false;
		}

		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org || org.GetId() != ownerId)
		{
			LF_Debug.Warn("Hideout", string.Format("perk station refused at %1: the user is not in the holding organization", hideoutId));
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The chain station result for a refusal: a perk station says who may use it, the old rule keeps NO_ACCESS.
	static LF_EChainStation RefusalFor(LF_HideoutMachineComponent machine)
	{
		if (machine && machine.GetRequiredPerk() != LF_EHideoutPerk.NONE)
			return LF_EChainStation.NOT_HOLDER;

		return LF_EChainStation.NO_ACCESS;
	}
}
