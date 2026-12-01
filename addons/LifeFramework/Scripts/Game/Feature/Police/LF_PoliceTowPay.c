//------------------------------------------------------------------------------------------------
//! The tow pay (#5732, RF-4, D15). A car the police tow truck drops at the impound lot earns the
//! hooking officer the duty-bonus kind POLICE_TOW ($50, LF_DutyBonus.POLICE_TOW_AMOUNT), cut by the
//! rank's hourly cap and paid at clock-out like every bonus. An officer towing a car of their own
//! account earns nothing (the fee would buy a bonus). The tow fee the owner pays at the impound desk goes
//! to the town treasury, never to the officer: there is no treasury store yet, so it leaves the game as
//! a sink logged `treasury +$X` (as fines do, LF_ChargePayment), counted here for the session.
class LF_PoliceTowPay
{
	static const string FEATURE = "PoliceTowPay";

	protected static int s_iTreasury;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iTreasury = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Tow fees paid into the treasury since the last reset.
	static int Treasury()
	{
		return s_iTreasury;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the truck dropped `vehicleId` at the lot; pays the officer with this persistent id.
	//! \return The bonus added to the officer's pending pay (0 when refused or capped).
	static int OnTowed(string officerUid, string vehicleId, int now)
	{
		if (officerUid.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("tow of %1: no officer recorded, no bonus", vehicleId));
			return 0;
		}

		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount officer;
		if (accounts)
			officer = accounts.GetAccount(officerUid);

		if (!officer)
		{
			LF_Debug.Warn(FEATURE, string.Format("tow of %1: no account for officer %2, no bonus", vehicleId, officerUid));
			return 0;
		}

		// The hangar hands a helicopter back for free, so a tow of one would pay a bonus with no fee behind it.
		if (LF_VehicleOwnership.IsHangarVehicle(vehicleId))
		{
			LF_Debug.Warn(FEATURE, string.Format("tow of %1: a hangar helicopter, no bonus", vehicleId));
			return 0;
		}

		return OnTowedAt(officer, LF_VehicleOwnership.GetOwner(vehicleId), vehicleId, now);
	}

	//------------------------------------------------------------------------------------------------
	//! One completed tow: one POLICE_TOW award inside the rank's cap.
	//! \param ownerUid The towed car's owner; an officer's own account earns nothing.
	//! \return The bonus added to the officer's pending pay (0 when refused or capped).
	static int OnTowedAt(LF_PlayerAccount officer, string ownerUid, string vehicleId, int now)
	{
		if (!officer)
		{
			LF_Debug.Error(FEATURE, string.Format("tow of %1: no officer", vehicleId));
			return 0;
		}

		if (LF_DutyBonus.SameAccount(officer.GetPersistentId(), ownerUid))
		{
			LF_Debug.Info(FEATURE, string.Format("tow of %1: %2 towed their own car, no bonus", vehicleId, officer.GetPersistentId()));
			return 0;
		}

		int paid = LF_DutyBonus.AwardAt(officer, LF_DutyBonusKind.POLICE_TOW, now);
		LF_Debug.Info(FEATURE, string.Format("tow of %1 by %2: bonus +$%3", vehicleId, officer.GetPersistentId(), paid));
		return paid;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the impound desk took `fee` for a towed car; it goes to the town treasury.
	static void FeeToTreasury(string vehicleId, string payerUid, int fee)
	{
		if (fee <= 0)
			return;

		s_iTreasury += fee;
		LF_Debug.Info(FEATURE, string.Format("treasury +$%1 (tow fee for %2 from %3)", fee, vehicleId, payerUid));
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PoliceTowPay's statics (LF_StaticReset finds it by reflection).
class LF_PoliceTowPay_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PoliceTowPay";
	}

	override void Apply()
	{
		LF_PoliceTowPay.ResetStatics();
	}
}
