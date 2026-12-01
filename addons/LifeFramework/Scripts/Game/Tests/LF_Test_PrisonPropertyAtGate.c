// red-proof: observed 2026-12-01 with `tools\cli test --no-build --red LF_Test_PrisonPropertyAtGate` (the first ArriveAtGate
// and Restore skipped): RED PROOF OK, e.g. `release takes the coverall off`, `release empties the bag`. Hook off: green.

//! #5660 (DT-8): a prisoner who reaches the Correctional Center gate in their own clothes changes into
//! the coverall there; the property clerk holds the bag against the character id (not the account
//! uid, the two keyspaces differ), a save and load in between keeps it once, and release returns
//! every piece and pocket item.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonPropertyAtGate : LF_Test
{
	static const string UID = "prison-gate-prisoner-uid";

	override string GetName()
	{
		return "police/prison-property-at-gate";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(UID);
		LF_PlayerCharacter character = LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", "Gate", "Prisoner", 30);
		account.AddCharacter(character, true);
		string key = LF_PrisonProperty.BagKey(UID);
		ctx.True(!key.IsEmpty() && key != UID, "the bag key is the character id, not the account uid: " + key);
		LF_PrisonProperty.ClearBag(UID);

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
		{
			Finish(null);
			return;
		}

		InventoryStorageManagerComponent manager = LF_Component<InventoryStorageManagerComponent>.Find(body);
		string civilian = LF_Test_PrisonProperty.WornList(body);
		IEntity pocketed;
		if (manager)
			pocketed = LF_Test_PrisonProperty.PutInPocket(manager, LF_Test_PrisonProperty.FirstWorn(body));

		EntityID pocketedId = EntityID.INVALID;
		if (pocketed)
			pocketedId = pocketed.GetID();

		ctx.True(!civilian.IsEmpty() && pocketed != null, "the prisoner arrives in their own clothes with a pocket item");
		if (ctx.FailureCount() > 0)
		{
			Finish(body);
			return;
		}

		// No pack outfit at the station booking: they reach the gate in their own clothes.
		LF_PrisonProperty.SetOutfitForTests(ResourceName.Empty);
		ctx.False(LF_PrisonProperty.Book(UID, body), "the station books without a swap when no outfit is set");
		LF_PrisonProperty.SetOutfitForTests(LF_Test_PrisonProperty.OUTFIT);

		// Arrival at the gate.
		bool arrived;
		if (!RedProof())
			arrived = LF_PrisonProperty.ArriveAtGate(UID, body);

		ctx.True(arrived, "the gate arrival books the prisoner");
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) != null, "the coverall goes on at the gate");
		LF_StorageSnapshotRecord bag = LF_StorageSnapshot.Get(key, LF_PrisonProperty.SLOT);
		ctx.True(bag != null, "the clerk holds the bag under the character id");
		ctx.True(LF_StorageSnapshot.Get(UID, LF_PrisonProperty.SLOT) == null, "nothing is held under the account uid");
		ctx.EqualStr(civilian, LF_Test_PrisonProperty.BagRootList(bag), "every worn piece is in the bag");
		ctx.True(LF_Test_PrisonProperty.OnBody(body, pocketedId), "the pocket item moved into the coverall as the same entity");

		int bagged;
		if (bag)
			bagged = bag.m_aItems.Count();

		// A second arrival (the tick fires again, a relog at the gate) bags nothing twice.
		LF_PrisonProperty.ArriveAtGate(UID, body);
		bag = LF_PrisonProperty.GetBag(UID);
		if (bag)
			ctx.Equal(bagged, bag.m_aItems.Count(), "a second arrival leaves the bag as it was");

		// Restart in between: the store is saved, wiped and loaded twice.
		array<ref LF_StorageSnapshotRecord> saved = LF_StorageSnapshot.ExportAll();
		LF_PrisonProperty.ClearBag(UID);
		LF_StorageSnapshot.ApplyAll(saved);
		LF_StorageSnapshot.ApplyAll(saved);
		bag = LF_PrisonProperty.GetBag(UID);
		ctx.True(bag != null, "the bag survives the save and load");
		if (bag)
			ctx.Equal(bagged, bag.m_aItems.Count(), "the reloaded bag holds every record once");

		// Release returns every item.
		if (!RedProof())
			LF_PrisonProperty.Restore(UID, body);

		ctx.EqualStr(civilian, LF_Test_PrisonProperty.WornList(body), "release puts every piece back on");
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) == null, "release takes the coverall off");
		ctx.False(LF_PrisonProperty.HasBag(UID), "release empties the bag");
		ctx.True(LF_Test_PrisonProperty.OnBody(body, pocketedId), "the pocket item is still carried as the same entity");
		if (manager)
			ctx.Equal(1, LF_InventoryUtils.FindItemsByPrefab(manager, LF_Test_PrisonProperty.POCKET_ITEM).Count(), "the pocket item is carried once");

		Finish(body);
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(IEntity body)
	{
		LF_PrisonProperty.ClearBag(UID);
		LF_PrisonProperty.ClearOutfitOverride();
		if (body)
			LF_TestCharacterFixture.Delete(body);

		if (LF_PlayerAccountManager.GetInstance())
			LF_PlayerAccountManager.GetInstance().RemoveFromCache(UID);
	}
}
