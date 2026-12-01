// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveVaultBreach` must print `RED-OK`; RedProof() skips the vault opening, so the run never reaches CARRY and the "vault opening in the breach phase moves the run to CARRY" assertion fails.
//! #5701 (RV-5, D14): the reserve depot's outer door and inner vault. Both are refused with no run
//! and in every phase but BREACH; in BREACH the door opens first and only then the vault; the vault
//! opening moves the run on to CARRY; the door's fuse and the vault's drill time come from the safe
//! type rows. Pure logic: fixed clock, fixed day, a fixed rota check, the breach targets configured
//! with no world entity.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveVaultBreach : LF_Test
{
	protected static const string GANG = "rv5-test-gang";
	protected static const string HOLDER = "rv5-test-holder";
	protected static const string DOOR = "rv5-test-door";
	protected static const string VAULT = "rv5-test-vault";
	protected static const string OTHER = "rv5-test-other-door";
	protected static const int DAY = 20261201;
	protected static const string NOT_YET = "#LF-Reserve_NotYet";
	protected static const string DOOR_FIRST = "#LF-Reserve_DoorFirst";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-vault-breach";
	}

	//------------------------------------------------------------------------------------------------
	protected void Fresh(int now)
	{
		LF_ReserveJob.ResetStatics();
		LF_ReserveVault.ResetStatics();
		LF_BigJobLock.ResetStatics();
		// No LF_Breach.ResetStatics(): it drops every door the world configured and fails the placed-door tests after this one.
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_ReserveVault.RegisterDoor(DOOR);
		LF_ReserveVault.RegisterVault(VAULT);
		LF_Breach.Configure(DOOR, 0, "");
		LF_Breach.Configure(VAULT, 0, "");
		LF_Breach.Configure(OTHER, 0, "");
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveJob.ResetStatics();
		LF_ReserveVault.ResetStatics();
		LF_BigJobLock.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetOpen(string targetId, bool open)
	{
		LF_Breach.Apply(LF_BreachRecord.Create(targetId, open));
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 1000;
		Fresh(now);

		// What is part of the depot.
		ctx.True(LF_ReserveVault.RoleOf(DOOR) == LF_EReserveRole.DOOR, "the registered door is the outer door");
		ctx.True(LF_ReserveVault.RoleOf(VAULT) == LF_EReserveRole.VAULT, "the registered vault is the inner vault");
		ctx.True(LF_ReserveVault.RoleOf(OTHER) == LF_EReserveRole.NONE, "any other door is not the depot's");
		ctx.True(LF_ReserveVault.RoleOf("") == LF_EReserveRole.NONE, "an empty id is not the depot's");

		// The pure gate: nothing outside BREACH, the vault only behind an open door.
		ctx.EqualStr("", LF_ReserveVault.Refusal(LF_EReserveRole.NONE, LF_EReservePhase.NONE, false), "a target outside the depot is never refused");
		ctx.EqualStr(LF_ReserveVault.REFUSE_PHASE, LF_ReserveVault.Refusal(LF_EReserveRole.DOOR, LF_EReservePhase.PREP, false), "the door is refused in PREP");
		ctx.EqualStr(LF_ReserveVault.REFUSE_PHASE, LF_ReserveVault.Refusal(LF_EReserveRole.DOOR, LF_EReservePhase.CARRY, true), "the door is refused in CARRY");
		ctx.EqualStr(LF_ReserveVault.REFUSE_PHASE, LF_ReserveVault.Refusal(LF_EReserveRole.VAULT, LF_EReservePhase.ESCAPE, true), "the vault is refused in ESCAPE");
		ctx.EqualStr("", LF_ReserveVault.Refusal(LF_EReserveRole.DOOR, LF_EReservePhase.BREACH, false), "the door is open to a breach in BREACH");
		ctx.EqualStr(LF_ReserveVault.REFUSE_DOOR_FIRST, LF_ReserveVault.Refusal(LF_EReserveRole.VAULT, LF_EReservePhase.BREACH, false), "the vault waits for the door");
		ctx.EqualStr("", LF_ReserveVault.Refusal(LF_EReserveRole.VAULT, LF_EReservePhase.BREACH, true), "the vault is open to a drill behind an open door");

		// Out of phase on the server: no run at all.
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(DOOR), "with no run the door is refused");
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(VAULT), "with no run the vault is refused");
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(OTHER), "a door outside the depot is not gated");
		LF_ReserveVault.OnOpened(VAULT);
		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE, "a vault open with no run starts nothing");

		// PREP: still refused.
		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "the run starts in PREP");
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(DOOR), "in PREP the door is refused");
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(VAULT), "in PREP the vault is refused");
		LF_ReserveVault.OnOpened(VAULT);
		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.PREP, "a vault open in PREP does not move the run");

		// BREACH: the door first, then the vault.
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "the crew reaches the door: BREACH");
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(DOOR), "in BREACH the door takes a charge");
		ctx.EqualStr(DOOR_FIRST, LF_ReserveVault.ArmRefusal(VAULT), "in BREACH the vault waits for the door");
		SetOpen(DOOR, true);
		LF_ReserveVault.OnOpened(DOOR);
		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.BREACH, "the door opening leaves the run in BREACH");
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(VAULT), "behind the open door the vault takes the drill");

		// The vault opens: the run moves on to CARRY.
		SetOpen(VAULT, true);
		if (!RedProof())
			LF_ReserveVault.OnOpened(VAULT);

		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.CARRY, "the vault opening in the breach phase moves the run to CARRY");

		// CARRY: both refused again (a repaired door cannot be blown twice in one run).
		SetOpen(DOOR, false);
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(DOOR), "in CARRY the door is refused");
		ctx.EqualStr(NOT_YET, LF_ReserveVault.ArmRefusal(VAULT), "in CARRY the vault is refused");

		// Not the server: no decision (a client never arms).
		LF_ReserveJob.SetAuthorityForTests(0);
		ctx.EqualStr("", LF_ReserveVault.ArmRefusal(DOOR), "off the server the gate says nothing");

		// The times come from the safe type rows.
		LF_SafeTypeConfig table = new LF_SafeTypeConfig();
		table.m_aTypes = {};
		LF_SafeTypeRow doorRow = LF_SafeTypeRow.Make(LF_ReserveVault.TYPE_DOOR);
		doorRow.m_fFuseSeconds = 31;
		LF_SafeTypeRow vaultRow = LF_SafeTypeRow.Make(LF_SafeTypeConfig.TYPE_RESERVE_VAULT);
		vaultRow.m_fDrillSeconds = 77;
		table.m_aTypes.Insert(doorRow);
		table.m_aTypes.Insert(vaultRow);
		LF_ReserveVault.SetConfigForTests(table);
		ctx.EqualFloat(31, LF_ReserveVault.DoorFuseSeconds(), 0.001, "the door's fuse is the reserve_door row's");
		ctx.EqualFloat(77, LF_ReserveVault.VaultDrillSeconds(), 0.001, "the vault's drill time is the reserve_vault row's");
		ctx.EqualFloat(31, LF_ReserveVault.FuseFor(DOOR, 5), 0.001, "a charge on the outer door burns the row's fuse");
		ctx.EqualFloat(5, LF_ReserveVault.FuseFor(VAULT, 5), 0.001, "the vault keeps its own fuse");
		ctx.EqualFloat(5, LF_ReserveVault.FuseFor(OTHER, 5), 0.001, "a door outside the depot keeps its fuse");

		LF_ReserveVault.SetConfigForTests(new LF_SafeTypeConfig());
		ctx.EqualFloat(LF_ReserveVault.DEFAULT_DOOR_FUSE, LF_ReserveVault.DoorFuseSeconds(), 0.001, "with no reserve_door row the door falls back to the default fuse");

		// The real tables: the core reserve_vault row's drill time, and the door fuse the pack row (or the fallback) gives.
		LF_ReserveVault.SetConfigForTests(null);
		LF_SafeTypeConfig real = LF_SafeTypeConfig.Get();
		ctx.NotNull(real, "the core safe type table loads");
		if (real)
		{
			LF_SafeTypeRow realVault = real.Find(LF_SafeTypeConfig.TYPE_RESERVE_VAULT);
			ctx.NotNull(realVault, "the core table has the reserve_vault row");
			if (realVault)
				ctx.EqualFloat(realVault.m_fDrillSeconds, LF_ReserveVault.VaultDrillSeconds(), 0.001, "the live drill time is the reserve_vault row's");
		}

		ctx.True(LF_ReserveVault.DoorFuseSeconds() > 0, "the live door fuse is positive");

		Cleanup();
	}
}
