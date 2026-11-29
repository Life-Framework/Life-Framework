//------------------------------------------------------------------------------------------------
//! The one perk a base site offers its lessee (#5291, epic #4146). Set on the site's door
//! (LF_HideoutDoorComponent, layer data), never saved. Append new perks at the end: a layer stores the number.
enum LF_EHideoutPerk
{
	NONE,
	//! HO-6: the press.
	PRESS,
	GARAGE,
	BIG_STASH,
	RADIO_RELAY
}

//------------------------------------------------------------------------------------------------
//! Read side of the hideouts the map places (#5291): every base site, its perk and its holder, found by
//! component through LF_Places (LF_Hideout.PLACE_KIND_BASE_DOOR), never by name or coordinates. The
//! leases themselves stay in LF_Hideout (Assign, Release, the saved "hideout" records); an organization
//! holds at most LF_Hideout.MAX_BASE_LEASES base leases. The hideout perks (HO-2 to HO-6) read this and
//! subscribe to LF_OnHideoutLeased / LF_OnHideoutReleased instead of editing LF_Hideout.
class LF_HideoutRegistry
{
	//------------------------------------------------------------------------------------------------
	//! Every base site the map places, by hideout id: the primary first, then by id.
	static array<string> All()
	{
		array<string> ids = {};
		LF_Hideout.BaseSiteIds(ids);
		return ids;
	}

	//------------------------------------------------------------------------------------------------
	//! The perk the site's door offers; NONE for a site no door marks as a base.
	static LF_EHideoutPerk PerkOf(string hideoutId)
	{
		return LF_Hideout.PerkOf(hideoutId);
	}

	//------------------------------------------------------------------------------------------------
	//! The organization that leases the site; "" when nobody does.
	static string HolderOf(string hideoutId)
	{
		return LF_Hideout.GetOwner(hideoutId);
	}

	//------------------------------------------------------------------------------------------------
	//! Every site the organization holds: its base leases and its captured ground (#2816).
	static array<string> SitesOf(string orgId)
	{
		return LF_Hideout.SitesOf(orgId);
	}

	//------------------------------------------------------------------------------------------------
	//! True when a site the organization holds offers the perk. NONE is never "had".
	static bool HasPerk(string orgId, LF_EHideoutPerk perk)
	{
		if (perk == LF_EHideoutPerk.NONE)
			return false;

		foreach (string hideoutId : LF_Hideout.SitesOf(orgId))
		{
			if (LF_Hideout.PerkOf(hideoutId) == perk)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Why the last lease or release was refused (LF_Hideout.GetLastRefusal).
	static string GetLastRefusal()
	{
		return LF_Hideout.GetLastRefusal();
	}
}
