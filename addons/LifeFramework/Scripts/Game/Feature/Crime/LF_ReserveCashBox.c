//------------------------------------------------------------------------------------------------
//! Why a cash box did not open. NONE: it opens.
enum LF_EReserveBoxRefusal
{
	NONE,
	NOT_SERVER,
	NO_USER,
	NOT_A_BOX,
	OPENED,
	HELD,
	TOO_FAR,
	AT_VAULT,
	NO_INVENTORY
}

//------------------------------------------------------------------------------------------------
//! The reserve depot's cash boxes (RV-7, #5703, D14). A box is a two-handed shoulder load
//! (LF_ShoulderCarryComponent kind KIND): hoisting it puts it in the hand-carry storage, which holsters the
//! weapon and drops the box when a weapon is drawn, and it keeps out of every pack. "Load into the trunk"
//! (LF_VehicleLoad) takes it like a chain good. Set down away from the vault (SAFE_DISTANCE_M from its home
//! spot), "Open the cash box" pays its marked notes (LF_MarkedCash, never cash or the ledger) once and the box
//! is gone. Server decides; each step logs `[LFDebug:Reserve]`.
class LF_ReserveCashBox
{
	static const string KIND = "cashbox";
	static const string REASON = "reserve_box";
	static const string LOOT_KIND = "reserve_box";
	//! Opening is refused this close to where the box first lay (the vault): a box is opened at a safe place.
	static const float SAFE_DISTANCE_M = 300; // lf-fixed: D14 design rule (the safe place), not a pack number
	//! How far from the box the opener may stand (the action's own reach is about 2 m).
	static const float REACH_M = 4; // lf-fixed: anti-cheat reach slack, not a gameplay tunable

	protected static int s_iOpens;
	protected static int s_iPaid;

	//------------------------------------------------------------------------------------------------
	//! Pure: the one open rule. First refusal wins.
	static LF_EReserveBoxRefusal Decide(bool server, bool hasUser, bool isBox, bool opened, bool held, float distance, bool hasHome, float fromHome, bool hasInventory)
	{
		if (!server)
			return LF_EReserveBoxRefusal.NOT_SERVER;

		if (!hasUser)
			return LF_EReserveBoxRefusal.NO_USER;

		if (!isBox)
			return LF_EReserveBoxRefusal.NOT_A_BOX;

		if (opened)
			return LF_EReserveBoxRefusal.OPENED;

		if (held)
			return LF_EReserveBoxRefusal.HELD;

		if (distance > REACH_M)
			return LF_EReserveBoxRefusal.TOO_FAR;

		if (hasHome && fromHome < SAFE_DISTANCE_M)
			return LF_EReserveBoxRefusal.AT_VAULT;

		if (!hasInventory)
			return LF_EReserveBoxRefusal.NO_INVENTORY;

		return LF_EReserveBoxRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	static LF_ReserveCashBoxComponent BoxOf(IEntity item)
	{
		if (!item)
			return null;

		return LF_Component<LF_ReserveCashBoxComponent>.Find(item);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsBox(IEntity item)
	{
		return BoxOf(item) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p user could open \p box now (the client words the offer with it; the server decides).
	static LF_EReserveBoxRefusal Check(IEntity user, IEntity box, bool server)
	{
		LF_ReserveCashBoxComponent component = BoxOf(box);
		bool held = false;
		float distance = 0;
		bool hasHome = false;
		float fromHome = 0;
		if (box)
		{
			InventoryItemComponent item = LF_Component<InventoryItemComponent>.Find(box);
			held = item && item.GetParentSlot() != null;
			if (user)
				distance = vector.Distance(user.GetOrigin(), box.GetOrigin());
		}

		if (component)
		{
			vector home;
			hasHome = component.GetHome(home);
			if (hasHome)
				fromHome = vector.Distance(home, box.GetOrigin());
		}

		bool opened = component && component.IsOpened();
		bool hasInventory = user && LF_InventoryUtils.GetResponsibleStorageManager(user) != null;
		return Decide(server, user != null, component != null, opened, held, distance, hasHome, fromHome, hasInventory);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: opens \p box for \p user: its marked notes go to the user (overflow at their feet), the box is
	//! deleted. The box is marked spent before it pays, so nothing can pay it twice.
	static LF_EReserveBoxRefusal Open(IEntity user, IEntity box)
	{
		LF_EReserveBoxRefusal refusal = Check(user, box, Replication.IsServer());
		if (refusal != LF_EReserveBoxRefusal.NONE)
		{
			LF_Debug.Warn(LF_ReserveJob.FEATURE, "cash box open refused: " + typename.EnumToString(LF_EReserveBoxRefusal, refusal));
			// The client cannot see the home spot, so the server says why in words.
			if (user && refusal != LF_EReserveBoxRefusal.NOT_SERVER)
				LF_Utils.NotifyEntity(user, RefusalKey(refusal), "#LF-ReserveCashBox_Name", 4.0);

			return refusal;
		}

		LF_ReserveCashBoxComponent component = BoxOf(box);
		if (!component.MarkOpened())
			return LF_EReserveBoxRefusal.OPENED;

		int cash = component.GetCash();
		int paid = LF_MarkedCash.Add(user, cash, REASON, true);
		if (paid <= 0)
		{
			// A broken marked-notes slot pays nothing: the box stays shut and whole rather than eat the money.
			component.UnmarkOpened();
			LF_Debug.Error(LF_ReserveJob.FEATURE, "cash box open paid nothing (" + LF_MarkedCash.GetLastError() + "); the box stays shut");
			LF_Utils.NotifyEntity(user, RefusalKey(LF_EReserveBoxRefusal.NO_INVENTORY), "#LF-ReserveCashBox_Name", 4.0);
			return LF_EReserveBoxRefusal.NO_INVENTORY;
		}

		string uid = LF_Utils.GetPlayerUID(user);
		s_iOpens = s_iOpens + 1;
		s_iPaid = s_iPaid + paid;
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("cash box opened by %1: %2 marked notes of %3", uid, paid, cash));
		LF_EventBus.Publish(LF_OnHeistLoot.Create(uid, LF_ReserveJob.JOB_KEY, LOOT_KIND, paid, ""));
		SCR_EntityHelper.DeleteEntityAndChildren(box);
		return LF_EReserveBoxRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_EReserveBoxRefusal refusal)
	{
		switch (refusal)
		{
			case LF_EReserveBoxRefusal.HELD: return "#LF-ReserveCashBox_SetDown";
			case LF_EReserveBoxRefusal.AT_VAULT: return "#LF-ReserveCashBox_AtVault";
			case LF_EReserveBoxRefusal.OPENED: return "#LF-ReserveCashBox_Opened";
		}

		return "#LF-ReserveCashBox_Cannot";
	}

	//------------------------------------------------------------------------------------------------
	static int GetOpens()
	{
		return s_iOpens;
	}

	//------------------------------------------------------------------------------------------------
	static int GetPaid()
	{
		return s_iPaid;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iOpens = 0;
		s_iPaid = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveCashBox's statics (LF_StaticReset finds it by reflection).
class LF_ReserveCashBox_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveCashBox";
	}

	override void Apply()
	{
		LF_ReserveCashBox.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! "Open the cash box": on a reserve cash box set down on the ground. The client only words the offer;
//! PerformAction runs on the server, which checks everything again (LF_ReserveCashBox.Open).
class LF_ReserveCashBoxOpenAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return user && LF_ReserveCashBox.IsBox(GetOwner()) && !LF_ShoulderCarry.Carried(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		LF_EReserveBoxRefusal refusal = LF_ReserveCashBox.Check(user, GetOwner(), true);
		if (refusal == LF_EReserveBoxRefusal.NONE)
			return true;

		SetCannotPerformReason(LF_ReserveCashBox.RefusalKey(refusal));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-ReserveCashBox_Open";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
		{
			LF_Debug.Error(LF_ReserveJob.FEATURE, "cash box open performed without a box or a user");
			return;
		}

		if (!Replication.IsServer())
			return;

		LF_ReserveCashBox.Open(pUserEntity, pOwnerEntity);
	}
}
