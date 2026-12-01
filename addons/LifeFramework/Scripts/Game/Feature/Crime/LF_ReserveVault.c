//------------------------------------------------------------------------------------------------
//! Which part of the reserve depot a breach target is.
enum LF_EReserveRole
{
	//! Not part of the depot: the depot's gate says nothing.
	NONE,
	//! The outer door: takes a breach charge.
	DOOR,
	//! The inner vault (a LF_BankVault with the reserve_vault safe type): takes the drill.
	VAULT
}

//------------------------------------------------------------------------------------------------
//! The reserve depot's outer door and inner vault (RV-5, D14). Server only.
//!
//! Both are plain breach targets: the door is armed with a charge (LF_Breach), the vault is drilled
//! (LF_VaultDrill on the existing LF_BankVault.et with m_sSafeType "reserve_vault"). This class adds
//! the gate and the time:
//!  - Both open only in the BREACH phase of the run (LF_ReserveJob). Out of phase, in PREP, CARRY,
//!    ESCAPE or with no run, an arm or a drill start is refused before a charge is taken or a drill
//!    turns, and the player is told why.
//!  - The inner vault opens only once the outer door is open ("the door, then the vault").
//!  - The vault opening in BREACH moves the run on to CARRY (LF_ReserveJob VAULT_OPEN).
//!  - The door's fuse comes from the safe type row "reserve_door", the vault's drill time from the
//!    "reserve_vault" row, both through the pack overlay. The core falls back to a fixed fuse only
//!    when no row exists.
//!
//! Which targets belong to the depot is not in this file: the door prefab carries
//! LF_ReserveVaultDoorComponent and the vault names its safe type; each registers its own id here
//! (map independence). Hooks (a line each): LF_Breach.Arm (ArmRefusal, FuseFor), LF_Breach.Open
//! (OnOpened), LF_Bank.Rob (ArmRefusal before the drill starts), LF_BankVaultComponent (RegisterVault).
class LF_ReserveVault
{
	static const string FEATURE = "Reserve";
	//! The safe type row of the outer door (pack overlay): its fuse is the charge's burn time.
	static const string TYPE_DOOR = "reserve_door";
	//! The charge fuse when no row exists, seconds.
	static const float DEFAULT_DOOR_FUSE = 20; // lf-fixed: fallback only; the tunable is the reserve_door safe type row

	// Refusal codes: machine-readable, not player text. "" means the target may be breached.
	static const string REFUSE_PHASE = "phase";
	static const string REFUSE_DOOR_FIRST = "door_first";

	protected static ref array<string> s_aDoors = {};
	protected static ref array<string> s_aVaults = {};
	//! Tests only: the safe type table read instead of LF_SafeTypeConfig.Get().
	protected static ref LF_SafeTypeConfig s_TestConfig;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aDoors = {};
		s_aVaults = {};
		s_TestConfig = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: the table DoorFuseSeconds and VaultDrillSeconds read; null goes back to the real one.
	static void SetConfigForTests(LF_SafeTypeConfig config)
	{
		s_TestConfig = config;
	}

	//------------------------------------------------------------------------------------------------
	//! The outer door's breach target id (LF_ReserveVaultDoorComponent registers it). Idempotent.
	static void RegisterDoor(string targetId)
	{
		if (targetId.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "reserve door registered with no id");
			return;
		}

		if (s_aDoors.Find(targetId) == -1)
			s_aDoors.Insert(targetId);
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: forgets a door or vault id a test registered.
	static void ForgetForTests(string targetId)
	{
		s_aDoors.RemoveItem(targetId);
		s_aVaults.RemoveItem(targetId);
	}

	//------------------------------------------------------------------------------------------------
	//! The inner vault's id (LF_BankVaultComponent registers a vault of the reserve_vault type). Idempotent.
	static void RegisterVault(string vaultId)
	{
		if (vaultId.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "reserve vault registered with no id");
			return;
		}

		if (s_aVaults.Find(vaultId) == -1)
			s_aVaults.Insert(vaultId);
	}

	//------------------------------------------------------------------------------------------------
	//! What \p targetId is in the depot.
	static LF_EReserveRole RoleOf(string targetId)
	{
		if (targetId.IsEmpty())
			return LF_EReserveRole.NONE;

		if (s_aDoors.Find(targetId) != -1)
			return LF_EReserveRole.DOOR;

		if (s_aVaults.Find(targetId) != -1)
			return LF_EReserveRole.VAULT;

		return LF_EReserveRole.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: locks the depot again, the outer doors and the inner vault (the vault through LF_Bank.Restock, as
	//! the bank relocks its own), so a rack stocked afresh is not lying behind a door a past run blew. Never while
	//! a run is live (the caller checks). \return How many targets were open.
	static int LockAll()
	{
		int opened;
		foreach (string doorId : s_aDoors)
		{
			if (LF_Breach.IsOpen(doorId))
				opened++;

			LF_Breach.Reset(doorId);
		}

		foreach (string vaultId : s_aVaults)
		{
			if (LF_Breach.IsOpen(vaultId))
				opened++;

			LF_Bank.Restock(vaultId);
			LF_Breach.Reset(vaultId);
		}

		if (opened > 0)
			LF_Debug.Info(FEATURE, string.Format("reserve depot locked again: %1 open door(s) or vault(s) closed", opened));

		return opened;
	}

	//------------------------------------------------------------------------------------------------
	//! True when every registered outer door is open (and there is one).
	static bool DoorsOpen()
	{
		if (s_aDoors.IsEmpty())
			return false;

		foreach (string doorId : s_aDoors)
		{
			if (!LF_Breach.IsOpen(doorId))
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the depot's alarm sounds: the first registered outer door, the zero vector with none.
	static vector DoorSite()
	{
		if (s_aDoors.IsEmpty())
			return vector.Zero;

		return LF_Breach.TargetOrigin(s_aDoors[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: why a breach of \p role may not start now, as a REFUSE_* code; "" when it may.
	static string Refusal(LF_EReserveRole role, LF_EReservePhase phase, bool doorOpen)
	{
		if (role == LF_EReserveRole.NONE)
			return string.Empty;

		if (phase != LF_EReservePhase.BREACH)
			return REFUSE_PHASE;

		if (role == LF_EReserveRole.VAULT && !doorOpen)
			return REFUSE_DOOR_FIRST;

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! The string-table key the robber is told for a refusal code, empty for "".
	static string RefusalKey(string code)
	{
		if (code == REFUSE_PHASE)
			return "#LF-Reserve_NotYet";

		if (code == REFUSE_DOOR_FIRST)
			return "#LF-Reserve_DoorFirst";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Breach.Arm and LF_Bank.Rob: the player text when breaching \p targetId is
	//! refused; empty for a target that is not the depot's, or when the phase and the door allow it. The running
	//! gang (\p gangId) may arm the outer door in PREP too: that charge brings the run to the door (#5900).
	static string ArmRefusal(string targetId, string gangId = "")
	{
		LF_EReserveRole role = RoleOf(targetId);
		if (role == LF_EReserveRole.NONE || !LF_ReserveJob.IsAuthority())
			return string.Empty;

		if (LF_ReserveRun.CrewAtDoorInPrep(targetId, gangId, LF_BigJobLock.Now()))
			return string.Empty;

		string code = Refusal(role, LF_ReserveJob.Phase(LF_BigJobLock.Now()), DoorsOpen());
		if (code.IsEmpty())
			return string.Empty;

		LF_Debug.Info(FEATURE, string.Format("breach of %1 refused: %2", targetId, code));
		return RefusalKey(code);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_SafeTypeRow Row(string typeId)
	{
		LF_SafeTypeConfig config = s_TestConfig;
		if (!config)
			config = LF_SafeTypeConfig.Get();

		if (!config)
			return null;

		return config.Find(typeId);
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the charge on the outer door burns: the reserve_door row, else DEFAULT_DOOR_FUSE.
	static float DoorFuseSeconds()
	{
		LF_SafeTypeRow row = Row(TYPE_DOOR);
		if (row && row.m_fFuseSeconds > 0)
			return row.m_fFuseSeconds;

		return DEFAULT_DOOR_FUSE;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the drill runs on the inner vault: the reserve_vault row, else the safe type default.
	static float VaultDrillSeconds()
	{
		LF_SafeTypeRow row = Row(LF_SafeTypeConfig.TYPE_RESERVE_VAULT);
		if (row && row.m_fDrillSeconds > 0)
			return row.m_fDrillSeconds;

		return LF_SafeTuning.DEFAULT_DRILL_SECONDS;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Breach.Arm: the fuse a charge on \p targetId burns. The outer door's is the
	//! row's; every other target keeps \p fallback (the vault opens inside the drill's own time).
	static float FuseFor(string targetId, float fallback)
	{
		if (RoleOf(targetId) == LF_EReserveRole.DOOR)
			return DoorFuseSeconds();

		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_Breach.Open: \p targetId came open. The inner vault opening in BREACH moves the
	//! run on to CARRY; the door opening is logged. An opening out of phase (a vault left open by a
	//! world edit) moves nothing.
	static void OnOpened(string targetId)
	{
		LF_EReserveRole role = RoleOf(targetId);
		if (role == LF_EReserveRole.NONE || !LF_ReserveJob.IsAuthority())
			return;

		int now = LF_BigJobLock.Now();
		LF_EReservePhase phase = LF_ReserveJob.Phase(now);
		if (phase != LF_EReservePhase.BREACH)
		{
			LF_Debug.Warn(FEATURE, string.Format("%1 opened outside the breach phase; the run is not moved", targetId));
			return;
		}

		if (role == LF_EReserveRole.DOOR)
		{
			LF_Debug.Info(FEATURE, string.Format("outer door %1 is open; the vault is next", targetId));
			// The door going raises the alarm: every officer on duty is called, the timer runs (RV-10).
			LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_DOOR, LF_Breach.TargetOrigin(targetId), now);
			return;
		}

		LF_ReserveJob.Advance(LF_EReserveEvent.VAULT_OPEN, now);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveVault's statics (LF_StaticReset finds it by reflection).
class LF_ReserveVault_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveVault";
	}

	override void Apply()
	{
		LF_ReserveVault.ResetStatics();
	}
}
