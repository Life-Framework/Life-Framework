// red-proof: observed 2026-11-29 (#5401): before stacks weighed their quantity, every WORN pack took all 60 sacks (59 merged into the first, which still weighed one sack: pack weight 10.65 of 205); with LF_QuantityComponent.ApplyStackWeight the starter canvas takes 4, the small packs 10 and the large packs 20. RedProof() counts every sack without inserting it (the unfixed behavior: nothing refuses), so every rung line fails (RED-OK).
//! #5401 (0.4.0 chapter 4): the carry ladder while the pack is WORN, filled the way a player does (each sack
//! picked up into the pack on the back; the second sack merges into the first stack). Small pack +10, large +20;
//! the free starter canvas pack holds less than the small tier, so the paid one is worth buying.
//! Lives in the pack because it reads the pack's catalogue and starter kit prefab (pack leg).
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronWornCarry : LF_Test
{
	protected static const ResourceName SANDBAG = "{5B10C0DE7A11E030}Prefabs/Items/Resources/Sandbag.et";
	protected static const ResourceName STARTER_PACK = "{50CB86DB07B14FE6}Prefabs/Items/Equipment/LF_CanvasBackpackBlack_Everon1989.et";
	//! Well past the largest rung, so a cap that does not hold shows as this number.
	protected static const int SACK_CAP = 60;
	protected static const int SMALL_PACK = 10;
	protected static const int LARGE_PACK = 20;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/worn-carry";
	}

	//------------------------------------------------------------------------------------------------
	//! Picks sacks up into `target` (null: wherever the inventory finds room) until it refuses.
	protected int Fill(InventoryStorageManagerComponent manager, BaseInventoryStorageComponent target, vector at, notnull array<IEntity> outSacks)
	{
		int fitted;
		for (int i = 0; i < SACK_CAP; i++)
		{
			IEntity sack = LF_Utils.SpawnEntityPrefab(SANDBAG, at + "0 2 0");
			if (!sack)
				break;

			// RedProof(): each sack goes on the ground first and is counted without any stack against the cap.
			if (RedProof())
			{
				outSacks.Insert(sack);
				fitted++;
				continue;
			}

			bool ok;
			if (target)
				ok = manager.TryInsertItemInStorage(sack, target);
			else
				ok = manager.TryInsertItem(sack);
			if (!ok)
			{
				LF_TestCharacterFixture.Delete(sack);
				break;
			}

			outSacks.Insert(sack);
			fitted++;
		}

		return fitted;
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteAll(notnull array<IEntity> entities)
	{
		foreach (IEntity entity : entities)
		{
			if (entity)
				LF_TestCharacterFixture.Delete(entity);
		}

		entities.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! The pack rung the catalogue id is meant to give; 0 for an id that is not a sold pack.
	protected static int RungOf(string id)
	{
		if (id == "backpack_veshmeshok" || id == "backpack_m70_swiss")
			return SMALL_PACK;
		if (id == "backpack_kolobok" || id == "backpack_alice_medium" || id == "backpack_iifs_fieldpack")
			return LARGE_PACK;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Wears the pack, fills it on the back and returns how many sacks it took (-1 when it cannot be worn).
	//! Also checks a pick-up "anywhere" lands the same rung plus what the pockets hold.
	protected int WornRung(LF_TestContext ctx, IEntity character, InventoryStorageManagerComponent manager, ResourceName prefab, string label, int pockets)
	{
		IEntity pack = LF_Utils.SpawnEntityPrefab(prefab, character.GetOrigin() + "0 2 0");
		ctx.NotNull(pack, "the pack spawns: " + label);
		if (!pack)
			return -1;

		SCR_UniversalInventoryStorageComponent packStorage = SCR_UniversalInventoryStorageComponent.Cast(pack.FindComponent(SCR_UniversalInventoryStorageComponent));
		bool worn = manager.TryInsertItem(pack, EStoragePurpose.PURPOSE_LOADOUT_PROXY);
		ctx.True(worn && packStorage && pack.GetParent() == character, "the character wears " + label);
		if (!worn || !packStorage)
		{
			LF_TestCharacterFixture.Delete(pack);
			return -1;
		}

		array<IEntity> sacks = {};
		int rung = Fill(manager, packStorage, character.GetOrigin(), sacks);
		// The storage's total includes the pack itself; the engine's cap (IsAdditionalWeightOk) leaves that out.
		float own;
		SCR_ItemAttributeCollection attributes = SCR_ItemAttributeCollection.Cast(packStorage.GetAttributes());
		if (attributes)
			own = attributes.GetWeight();
		float load = packStorage.GetTotalWeight() - own;
		ctx.True(load <= packStorage.GetMaxLoad(), string.Format("%1 on the back stays under its weight cap (%2 of %3)", label, load, packStorage.GetMaxLoad()));
		DeleteAll(sacks);

		int anywhere = Fill(manager, null, character.GetOrigin(), sacks);
		ctx.Equal(rung + pockets, anywhere, label + ": a pick-up fills the pack and the pockets, no more");
		DeleteAll(sacks);

		LF_TestCharacterFixture.Delete(pack);
		return rung;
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

		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(character);
		array<IEntity> sacks = {};
		int pockets = Fill(manager, null, character.GetOrigin(), sacks);
		DeleteAll(sacks);
		ctx.True(pockets < SMALL_PACK, "the pockets alone hold less than a small pack (" + pockets + ")");

		int starter = WornRung(ctx, character, manager, STARTER_PACK, "the starter canvas pack", pockets);
		ctx.True(starter >= 1 && starter < SMALL_PACK, "the free starter pack holds less than the paid small pack (" + starter + ")");

		foreach (LF_CatalogueItem item : catalogue.m_aItems)
		{
			if (!item || item.m_bRemoved || !item.m_sId.StartsWith("backpack_"))
				continue;

			int expected = RungOf(item.m_sId);
			if (expected == 0)
				continue;

			ctx.Equal(expected, WornRung(ctx, character, manager, item.m_Prefab, item.m_sId, pockets), item.m_sId + " worn takes +" + expected + " ore sacks");
		}

		LF_TestCharacterFixture.Delete(character);
	}
}
