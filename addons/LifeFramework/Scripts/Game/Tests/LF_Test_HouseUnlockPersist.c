// red-proof: 2026-11-29 `tools\cli test --no-build --red LF_Test_HouseUnlockPersist` printed `RED-OK houses/unlock-persist`
// with the payload read skipped: `- the loaded book holds the house row`, `- the house keeps its owner after the load
// (expected 'unlock-persist-owner', got '')`. Restart: `tools\cli wt e2e slice-5369` first failed pass 2 with `restart
// proof ... never reached its check` (LF_Test_HouseRegistryPersist's reload boot emptied the whole book before this test
// read its row); it now forgets only its own row and pass 2 prints the restart line.
//! houses/unlock-persist (#5369): a bought house-marker house the owner unlocked at its sign stays unlocked across
//! a restart. A sale locks a marker house (LF_HouseSignOwner's modded SetOwner), and the load re-applies the owner
//! before the lock, so the saved "unlocked" must win over that sale lock. In session: the "houses" payload written
//! with the house unlocked loads into a fresh marker as unlocked and owned. Across a restart (`tools\cli wt e2e`):
//! the save boot owns and unlocks a marker house and removes it; the reload boot finds the row unlocked, and a
//! marker that binds the same identifier comes up unlocked with its owner.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HouseUnlockPersist : LF_Test
{
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const string HOUSE = "unlock-persist-house";
	protected static const string OWNER = "unlock-persist-owner";
	protected static const string E2E_HOUSE = "houses-e2e-unlocked-house";
	protected static const string E2E_OWNER = "houses-e2e-unlocked-owner";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/unlock-persist";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_HouseManagerComponent SpawnMarker(LF_TestContext ctx, string identifier, out IEntity marker)
	{
		marker = LF_Utils.SpawnEntityPrefab(MARKER, "74 0 74");
		ctx.NotNull(marker, "the house marker spawns");
		if (!marker)
			return null;

		LF_HouseManagerComponent house = LF_Component<LF_HouseManagerComponent>.Find(marker);
		ctx.NotNull(house, "the marker carries LF_HouseManagerComponent");
		if (house)
			ctx.True(house.BindIdentifier(identifier), "the marker binds its stable identifier");

		return house;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes one row out of the book and leaves every other row as it was.
	static void ForgetRow(string identifier)
	{
		array<ref LF_HouseLockRecord> kept = {};
		foreach (LF_HouseLockRecord row : LF_Houses.ExportAll())
		{
			if (row.m_sHouseIdentifier != identifier)
				kept.Insert(row);
		}

		LF_Houses.ApplyAll(kept);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));
		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

#ifdef LF_E2E_LOAD_BOOT
		VerifyRestart(ctx);
		return;
#endif

		RunInSession(ctx, persistence);
#ifdef LF_E2E_HOST_STOP
		SeedRestart(ctx);
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! A fresh boot in one session: the payload is written with the house owned and unlocked, the house and
	//! the book are gone, the payload loads, and a new marker binding the identifier takes the saved row.
	protected void RunInSession(LF_TestContext ctx, LF_PersistenceComponent persistence)
	{
		array<ref LF_HouseLockRecord> before = LF_Houses.ExportAll();
		LF_Houses.ApplyAll(null);

		IEntity marker;
		LF_HouseManagerComponent house = SpawnMarker(ctx, HOUSE, marker);
		if (house)
		{
			house.SetOwner(OWNER);
			ctx.True(house.IsHouseLocked(), "the sale locks the marker house");
			house.SetHouseLocked(false);
			ctx.False(house.IsHouseLocked(), "the owner unlocks it at the sign");
		}

		JsonSaveContext saveContext = new JsonSaveContext(false);
		LF_PersistenceComponentSerializer.WritePersistencePayload(persistence, saveContext, "houses");
		string saved = saveContext.SaveToString();

		// The other load order: the marker is live and unowned (a fresh boot) when the rows load.
		if (house)
		{
			array<ref LF_HouseLockRecord> rows = LF_Houses.ExportAll();
			house.SetOwner("");
			house.SetHouseLocked(false);
			LF_Houses.ApplyAll(rows);
			ctx.EqualStr(OWNER, house.GetOwnerKey(), "a live house takes its saved owner from the load");
			ctx.False(house.IsHouseLocked(), "a live house stays unlocked: the load's owner does not lock it again");
		}

		LF_TestCharacterFixture.Delete(marker);
		marker = null;
		LF_Houses.ApplyAll(null);

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		if (!RedProof())
			LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "houses");

		LF_HouseLockRecord row = LF_Houses.Get(HOUSE);
		ctx.NotNull(row, "the loaded book holds the house row");
		if (row)
			ctx.False(row.m_bLocked, "the loaded row is unlocked");

		house = SpawnMarker(ctx, HOUSE, marker);
		if (house)
		{
			ctx.EqualStr(OWNER, house.GetOwnerKey(), "the house keeps its owner after the load");
			ctx.False(house.IsHouseLocked(), "the unlocked house is still unlocked after the load");
		}

		LF_TestCharacterFixture.Delete(marker);
		LF_Houses.ApplyAll(before);
	}

	//------------------------------------------------------------------------------------------------
	//! The save boot: an owned marker house, unlocked by its owner, then gone from the world. Its row waits
	//! in the book for the shutdown save.
	protected void SeedRestart(LF_TestContext ctx)
	{
		IEntity marker;
		LF_HouseManagerComponent house = SpawnMarker(ctx, E2E_HOUSE, marker);
		if (house)
		{
			house.SetOwner(E2E_OWNER);
			house.SetHouseLocked(false);
		}

		LF_TestCharacterFixture.Delete(marker);
		LF_HouseLockRecord row = LF_Houses.Get(E2E_HOUSE);
		ctx.True(row && !row.m_bLocked && row.m_sOwnerKey == E2E_OWNER, "the save boot stored the unlocked, owned e2e house");
	}

	//------------------------------------------------------------------------------------------------
	//! The reload boot: the row came back from the real save, and the marker that binds it is unlocked.
	protected void VerifyRestart(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSeed("unlocked marker house (#5369)", LF_Houses.Get(E2E_HOUSE) != null))
			return;

		LF_HouseLockRecord restored = LF_Houses.Get(E2E_HOUSE);
		ctx.False(restored.m_bLocked, "the unlocked house row is still unlocked after the restart");
		ctx.EqualStr(E2E_OWNER, restored.m_sOwnerKey, "the house row keeps its owner after the restart");

		IEntity marker;
		LF_HouseManagerComponent house = SpawnMarker(ctx, E2E_HOUSE, marker);
		if (house)
		{
			ctx.EqualStr(E2E_OWNER, house.GetOwnerKey(), "the marker house takes its owner after the restart");
			ctx.False(house.IsHouseLocked(), "the marker house is still unlocked after the restart");
			if (!house.IsHouseLocked() && house.GetOwnerKey() == E2E_OWNER)
				LF_Debug.Info(LF_Houses.FEATURE, string.Format("e2e restart: %1 is still unlocked and owned", E2E_HOUSE));
		}

		LF_TestCharacterFixture.Delete(marker);
		ForgetRow(E2E_HOUSE);
	}
}
