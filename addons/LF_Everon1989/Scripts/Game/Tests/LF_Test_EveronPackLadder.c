// red-proof: observed 2026-11-29 (#5265): on the unfixed pack every sold pack failed its rung line (vanilla ALICE 2, M70/Kolobok/IIFS/canvas 4 sacks, not +10 / +20); with the pack children and the canvas weight cap it passes. RedProof() skips the fill, so each line fails (RED-OK).
//! #5265 (0.4.0 WW-5): the ore ladder of a body. Every pack the clothing outlets sell adds exactly
//! its rung on top: small pack +10, large pack +20. Each sold pack is a priced row (one price owner, checked by
//! `validate-shop-price-owners`), and the catalogue sells at least one pack of each tier.
//! Lives in the pack because it reads the pack's catalogue (pack leg).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPackLadder : LF_Test
{
	protected static const ResourceName SANDBAG = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const int SACK_CAP = 80;
	protected static const int SMALL_PACK = 10;
	protected static const int LARGE_PACK = 20;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/pack-ladder";
	}

	//------------------------------------------------------------------------------------------------
	//! Inserts sacks into each given storage until it refuses (native capacity: the weight and volume the prefab
	//! declares).
	//! \return How many went in; the sack entities are appended to outSacks so the caller can delete them.
	protected static int FillStorages(InventoryStorageManagerComponent manager, notnull array<BaseInventoryStorageComponent> storages, vector at, notnull array<IEntity> outSacks)
	{
		int fitted;
		foreach (BaseInventoryStorageComponent target : storages)
		{
			for (int i = 0; i < SACK_CAP; i++)
			{
				IEntity sack = LF_Utils.SpawnEntityPrefab(SANDBAG, at + "0 2 0");
				if (!sack)
					break;

				if (!manager.TryInsertItemInStorage(sack, target))
				{
					LF_TestCharacterFixture.Delete(sack);
					break;
				}

				outSacks.Insert(sack);
				fitted++;
			}
		}

		return fitted;
	}

	//------------------------------------------------------------------------------------------------
	//! The universal storages an entity carries (a body's own pockets, a coat's, a pack's).
	protected static void StoragesOf(IEntity entity, notnull array<BaseInventoryStorageComponent> outStorages)
	{
		array<Managed> found = {};
		entity.FindComponents(BaseInventoryStorageComponent, found);
		foreach (Managed component : found)
		{
			BaseInventoryStorageComponent universal = BaseInventoryStorageComponent.Cast(component);
			if (universal)
				outStorages.Insert(universal);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string Breakdown(notnull array<BaseInventoryStorageComponent> storages)
	{
		string text;
		foreach (BaseInventoryStorageComponent entry : storages)
			text += entry.Type().ToString() + " ";
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteAll(notnull array<IEntity> entities)
	{
		foreach (IEntity entity : entities)
			LF_TestCharacterFixture.Delete(entity);

		entities.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! The pack rung (sacks it adds) the catalogue id is meant to give; 0 for an id that is not a pack.
	protected static int RungOf(string id)
	{
		if (id == "backpack_veshmeshok" || id == "backpack_m70_swiss")
			return SMALL_PACK;
		if (id == "backpack_kolobok" || id == "backpack_alice_medium" || id == "backpack_iifs_fieldpack")
			return LARGE_PACK;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ItemCatalogueConfig catalogue = LF_ItemCatalogueConfig.Get();
		ctx.NotNull(catalogue, "the item catalogue loads");
		if (!catalogue || !catalogue.m_aItems)
			return;

		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(character);
		if (!storage)
		{
			ctx.Fail("the character has an inventory storage manager");
			LF_TestCharacterFixture.Delete(character);
			return;
		}

		// The starter outfit: the kit's clothing, minus its pack (the pack tiers are measured below).
		array<ResourceName> clothing = {};
		array<ResourceName> direct = {};
		ctx.True(LF_StartingKit.Resolve(catalogue, clothing, direct), "the starting kit resolves");
		array<IEntity> worn = {};
		foreach (ResourceName prefab : clothing)
		{
			string path = prefab;
			if (path.Contains("Backpack"))
				continue;

			IEntity piece = LF_Utils.SpawnEntityPrefab(prefab, character.GetOrigin() + "0 2 0");
			if (!piece)
				continue;

			if (storage.TryInsertItem(piece, EStoragePurpose.PURPOSE_LOADOUT_PROXY))
				worn.Insert(piece);
			else
				LF_TestCharacterFixture.Delete(piece);
		}

		array<IEntity> sacks = {};
		array<BaseInventoryStorageComponent> pocketStorages = {};
		StoragesOf(character, pocketStorages);
		foreach (IEntity wornPiece : worn)
			StoragesOf(wornPiece, pocketStorages);

		int pockets = FillStorages(storage, pocketStorages, character.GetOrigin(), sacks);
		ctx.True(pockets >= 1, "the starter outfit's pockets take ore (WW-2 records the real pocket rung; measured here: " + pockets + " in " + pocketStorages.Count() + " storages, " + worn.Count() + " clothes: " + Breakdown(pocketStorages) + ")");

		// Every pack the clothing outlets sell, one at a time, on top of the full pockets.
		int small;
		int large;
		foreach (LF_CatalogueItem item : catalogue.m_aItems)
		{
			if (!item || item.m_bRemoved || !item.m_sId.StartsWith("backpack_"))
				continue;

			int rung = RungOf(item.m_sId);
			ctx.True(rung > 0, "a sold pack has a rung on the ladder: " + item.m_sId);
			ctx.True(item.m_iPrice > 0, "a sold pack is a priced row: " + item.m_sId);
			if (rung == 0)
				continue;

			IEntity pack = LF_Utils.SpawnEntityPrefab(item.m_Prefab, character.GetOrigin() + "0 2 0");
			ctx.NotNull(pack, "the pack spawns: " + item.m_sId);
			if (!pack)
				continue;

			array<IEntity> inPack = {};
			int added;
			// RedProof(): skip the wear step, so no pack adds anything and the rung assertion fails.
			if (!RedProof())
				{
				array<BaseInventoryStorageComponent> packStorages = {};
				StoragesOf(pack, packStorages);
				added = FillStorages(storage, packStorages, character.GetOrigin(), inPack);
			}

			ctx.Equal(rung, added, item.m_sId + " adds +" + rung + " ore sacks");
			if (rung == SMALL_PACK)
				small++;
			else
				large++;

			// Take the pack off again (its sacks go with it), so the next one starts from the full pockets.
			DeleteAll(inPack);
			LF_TestCharacterFixture.Delete(pack);
		}

		ctx.True(small >= 1, "the outlets sell a small pack (" + small + ")");
		ctx.True(large >= 1, "the outlets sell a large pack (" + large + ")");

		DeleteAll(sacks);
		DeleteAll(worn);
		LF_TestCharacterFixture.Delete(character);
	}
}
