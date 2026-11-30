// LF_HangarPad.c - the hangar: a helicopter sold, kept and taken out at one pad (WW-12, #5286, decision D7).
//
// A hangar prop carries LF_HangarPadComponent (its lot id, "hangar" by default) and an
// LF_VehicleSpawnPointComponent whose pad id is the same id. The catalogue is the vehicle-price config:
// a row with that lot id is what the hangar sells (the pack sells the civil UH-1H at $14,000). A buyer
// needs the pilot licence; the server checks it before any money moves.
//
// No new save data: a hangar helicopter is an ordinary owned-vehicle record (LF_VehicleOwnership) whose
// shop id is the hangar's lot id. "Bought" registers it and puts it straight into storage; "Put away"
// stores it, "Take out" retrieves it onto the hangar pad. A stored record survives a restart through the
// `vehicles` payload like a garaged car (the record holds the stable vehicle id, never an EntityID).
// The hangar lists only records with its own lot id, so a car never comes out of the hangar.

//------------------------------------------------------------------------------------------------
enum LF_EHangarResult
{
	OK,
	REFUSED,	//!< the reason key says why; nothing changed
	BUSY		//!< a buy for this player is already being taken; nothing charged
}

//------------------------------------------------------------------------------------------------
class LF_HangarPad
{
	static const string FEATURE = "Hangar";
	static const string DEFAULT_LOT_ID = "hangar";
	static const string TITLE = "#LF-Hangar_Title";
	static const string KEY_NEEDS_PILOT = "#LF-Hangar_NeedsPilot";
	static const string KEY_NOT_SOLD = "#LF-Hangar_NotSold";
	static const string KEY_BUSY = "#LF-Hangar_Busy";
	static const string KEY_BOUGHT = "#LF-Hangar_Bought";
	static const string KEY_NOTHING_STORED = "#LF-Hangar_NothingStored";
	static const string KEY_PAD_BUSY = "#LF-Hangar_PadBusy";
	static const string KEY_TOOK_OUT = "#LF-Hangar_TookOut";
	static const string KEY_NONE_ON_PAD = "#LF-Hangar_NoneOnPad";
	static const string KEY_PUT_AWAY = "#LF-Hangar_PutAway";
	//! How close the player's helicopter must stand to the pad to be put away, in meters.
	static const float PAD_REACH = 25;	// lf-fixed: a UH-1H's rotor span around the pad with room to land off-center
	//! A second buy by the same player within this many milliseconds is the same request (a double press).
	static const int BUY_GAP_MS = 3000;	// lf-fixed: longer than a double press and the action's round trip

	//! uid -> world time (ms) of the last buy that went through or is being taken.
	protected static ref map<string, int> s_mLastBuy;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mLastBuy = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static int NowMs()
	{
		if (!GetGame() || !GetGame().GetWorld())
			return 0;

		return GetGame().GetWorld().GetWorldTime();
	}

	//------------------------------------------------------------------------------------------------
	//! The first catalogue row the hangar with this lot id sells, or null. Only rows that name the
	//! lot: a row with no lot id is a car sold at every lot and never a hangar's.
	static LF_VehicleOffer OfferFor(string lotId)
	{
		LF_VehiclePricesConfig config = LF_VehiclePricesConfig.Get();
		if (!config || !config.m_aVehicles || lotId.IsEmpty())
			return null;

		foreach (LF_VehiclePriceEntry entry : config.m_aVehicles)
		{
			if (entry && entry.m_sLotId == lotId && !entry.m_Prefab.IsEmpty())
				return LF_VehicleOffer.FromRow(entry);
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The player's helicopter kept in this hangar, newest first, or empty. One left out at a restart
	//! (owned, not stored, no entity) counts too: the hangar hands it back, the car impound never does (#5384).
	static string StoredHere(string uid, string lotId)
	{
		array<ref LF_VehicleRecord> stored = LF_VehicleOwnership.StoredFor(uid, true);
		for (int i = stored.Count() - 1; i >= 0; i--)
		{
			if (stored[i].m_sShopId == lotId)
				return stored[i].m_sVehicleId;
		}

		array<ref LF_VehicleRecord> left = LF_VehicleOwnership.ImpoundedFor(uid, true);
		for (int j = left.Count() - 1; j >= 0; j--)
		{
			if (left[j].m_sShopId == lotId)
				return left[j].m_sVehicleId;
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sell the hangar's helicopter. Refused, with nothing charged, without the pilot licence,
	//! when the hangar sells nothing, the pad is taken, or the money is short. A second buy by the same
	//! player inside BUY_GAP_MS is BUSY and charges nothing. On OK the helicopter is owned and stored here.
	//! \param[in] buyer The buyer's character (the licence, the cash and the key go there).
	static LF_EHangarResult Buy(notnull LF_HangarPadComponent hangar, IEntity buyer, string uid, out string vehicleId, out int charged, out string reasonKey)
	{
		vehicleId = string.Empty;
		charged = 0;
		reasonKey = KEY_NOT_SOLD;
		if (!Replication.IsServer() || uid.IsEmpty() || !buyer)
		{
			LF_Debug.Error(FEATURE, string.Format("buy refused: server %1, account '%2', buyer %3", Replication.IsServer(), uid, buyer));
			return LF_EHangarResult.REFUSED;
		}

		if (!s_mLastBuy)
			s_mLastBuy = new map<string, int>();

		int now = NowMs();
		int last;
		if (s_mLastBuy.Find(uid, last) && now - last < BUY_GAP_MS)
		{
			reasonKey = KEY_BUSY;
			LF_Debug.Warn(FEATURE, string.Format("buy refused for %1: a buy %2 ms ago is the same request", uid, now - last));
			return LF_EHangarResult.BUSY;
		}

		if (!LF_FlightCheck.HoldsPilotLicence(buyer, uid))
		{
			reasonKey = KEY_NEEDS_PILOT;
			LF_Debug.Info(FEATURE, string.Format("buy refused for %1: no pilot licence", uid));
			return LF_EHangarResult.REFUSED;
		}

		string lotId = hangar.GetLotId();
		LF_VehicleOffer offer = OfferFor(lotId);
		if (!offer)
		{
			LF_Debug.Error(FEATURE, string.Format("buy refused: no catalogue row has lot id '%1'", lotId));
			return LF_EHangarResult.REFUSED;
		}

		vector origin;
		if (!LF_VehicleSpawnPointComponent.FindFreeOrigin(lotId, origin))
		{
			reasonKey = KEY_PAD_BUSY;
			return LF_EHangarResult.REFUSED;
		}

		// Taken before the money moves, so a second press in the same frame or the next sees it.
		s_mLastBuy.Set(uid, now);
		int bankBefore = BankOf(uid);
		int cashCharged;
		string buyReason;
		if (!LF_VehicleOwnership.Buy(uid, offer.GetPrefab(), offer.GetSpawnPrefab(), offer.GetPrice(), hangar.GetCashCeiling(), lotId, offer.GetNameKey(), origin, buyer, vehicleId, cashCharged, buyReason))
		{
			s_mLastBuy.Remove(uid);
			reasonKey = buyReason;
			LF_Debug.Info(FEATURE, string.Format("buy refused for %1: %2", uid, buyReason));
			return LF_EHangarResult.REFUSED;
		}

		charged = cashCharged + LF_Utils.MaxInt(bankBefore - BankOf(uid), 0);
		// Into the hangar at once: the buyer takes it out on the pad when ready to fly.
		if (!LF_VehicleOwnership.Store(vehicleId, uid))
			LF_Debug.Warn(FEATURE, string.Format("bought %1 for %2 but it could not be put away; it stands on the pad", vehicleId, uid));

		reasonKey = KEY_BOUGHT;
		LF_Debug.Info(FEATURE, string.Format("sold %1 (%2) to %3 for %4 at %5", vehicleId, offer.GetPrefab(), uid, charged, lotId));
		return LF_EHangarResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	protected static int BankOf(string uid)
	{
		LF_BankAccount account = LF_ATMManager.GetOrCreate(uid);
		if (!account)
			return 0;

		return account.GetBalance();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: put the player's stored hangar helicopter on the pad.
	static LF_EHangarResult TakeOut(notnull LF_HangarPadComponent hangar, IEntity player, string uid, out string vehicleId, out string reasonKey)
	{
		reasonKey = KEY_NOTHING_STORED;
		vehicleId = StoredHere(uid, hangar.GetLotId());
		if (vehicleId.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("take out refused for %1: nothing stored at %2", uid, hangar.GetLotId()));
			return LF_EHangarResult.REFUSED;
		}

		if (!LF_VehicleOwnership.Retrieve(vehicleId, uid, hangar.GetLotId(), player))
		{
			reasonKey = KEY_PAD_BUSY;
			LF_Debug.Info(FEATURE, string.Format("take out refused for %1: the pad at %2 is not clear", uid, hangar.GetLotId()));
			return LF_EHangarResult.REFUSED;
		}

		// A helicopter the tow system took off the street leaves the hangar free of its tow state, like a collected car.
		LF_VehicleStateRow state = LF_VehicleOwnership.StateOf(vehicleId);
		if (state && state.m_iTowState == LF_EVehicleTowState.TOWED)
			LF_VehicleOwnership.SetState(vehicleId, LF_EVehicleTowState.NONE, 0, state.m_iInspectedAt, state.m_iCompartment);

		reasonKey = KEY_TOOK_OUT;
		LF_Debug.Info(FEATURE, string.Format("%1 took %2 out at %3", uid, vehicleId, hangar.GetLotId()));
		return LF_EHangarResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: store the player's hangar helicopter standing by the pad. It stays owned.
	static LF_EHangarResult PutAway(notnull LF_HangarPadComponent hangar, string uid, out string vehicleId, out string reasonKey)
	{
		reasonKey = KEY_NONE_ON_PAD;
		vehicleId = OnPad(hangar, uid);
		if (vehicleId.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("put away refused for %1: no helicopter of theirs by the pad at %2", uid, hangar.GetLotId()));
			return LF_EHangarResult.REFUSED;
		}

		if (!LF_VehicleOwnership.Store(vehicleId, uid))
		{
			reasonKey = "#LF-Hangar_StoreRefused";
			return LF_EHangarResult.REFUSED;
		}

		reasonKey = KEY_PUT_AWAY;
		LF_Debug.Info(FEATURE, string.Format("%1 put %2 away at %3", uid, vehicleId, hangar.GetLotId()));
		return LF_EHangarResult.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! The player's in-world hangar helicopter within PAD_REACH of the pad, or empty. A car of theirs
	//! parked there is not a helicopter from this hangar and is never stored here.
	static string OnPad(notnull LF_HangarPadComponent hangar, string uid)
	{
		IEntity owner = hangar.GetOwner();
		if (!owner)
			return string.Empty;

		foreach (LF_VehicleRecord record : LF_VehicleOwnership.InWorldFor(uid))
		{
			if (record.m_sShopId != hangar.GetLotId())
				continue;

			IEntity vehicle = LF_VehicleOwnership.GetVehicle(record.m_sVehicleId);
			if (vehicle && vector.Distance(vehicle.GetOrigin(), owner.GetOrigin()) <= PAD_REACH)
				return record.m_sVehicleId;
		}

		return string.Empty;
	}
}

//------------------------------------------------------------------------------------------------
//! World reset: drop the double-press stamps.
class LF_HangarPadStaticReset : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HangarPad";
	}

	override void Apply()
	{
		LF_HangarPad.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
class LF_HangarPadComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! The hangar marker. Its lot id names the catalogue rows it sells and the pad (an
//! LF_VehicleSpawnPointComponent with the same pad id) where its helicopters come out.
class LF_HangarPadComponent : ScriptComponent
{
	[Attribute(LF_HangarPad.DEFAULT_LOT_ID, UIWidgets.EditBox, "Lot id: the catalogue rows this hangar sells and its pad id")]
	protected string m_sLotId;

	[Attribute("0", UIWidgets.Auto, "Highest price paid in cash; above it the bank pays (0: always the bank)", params: "0 1000000")]
	protected int m_iCashCeiling;

	protected static ref array<LF_HangarPadComponent> s_aAll = {};

	//------------------------------------------------------------------------------------------------
	string GetLotId()
	{
		return m_sLotId;
	}

	//------------------------------------------------------------------------------------------------
	int GetCashCeiling()
	{
		return m_iCashCeiling;
	}

	//------------------------------------------------------------------------------------------------
	//! The hangar with this lot id, or null.
	static LF_HangarPadComponent Find(string lotId)
	{
		foreach (LF_HangarPadComponent hangar : s_aAll)
		{
			if (hangar && hangar.GetLotId() == lotId)
				return hangar;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!s_aAll)
			s_aAll = {};
		s_aAll.Insert(this);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (s_aAll)
			s_aAll.RemoveItem(this);
		super.OnDelete(owner);
	}
}
