// red-proof: observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_PrisonProperty` (Book and Restore skipped):
// RED PROOF OK, e.g. `both pocket items are carried, none copied (expected 2, got 1)`, `the bag survives the save round
// trip`, `the second booking bagged the clothes again`. Hook off: green.

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonProperty : LF_Test
{
	//! The vanilla one-piece coverall the pack uses, named here so the test does not need the pack's overlay.
	static const ResourceName OUTFIT = "{1D99585CF8E34D91}Prefabs/Characters/Uniforms/Suit_Tanker_US_01/Suit_Tanker_US_01.et";
	static const ResourceName MISSING_OUTFIT = "{00000000DEADBEEF}Prefabs/Characters/Uniforms/NoSuchPrisonOutfit.et";
	static const ResourceName POCKET_ITEM = "{3E8A5C1D7B2F4096}Prefabs/Items/Roleplay/LF_Receipt.et";

	override string GetName()
	{
		return "police/prison-property";
	}

	override void Run(LF_TestContext ctx)
	{
		string key = "prison-property-prisoner";
		LF_PrisonProperty.ClearBag(key);
		LF_PrisonProperty.SetOutfitForTests(OUTFIT);

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
		{
			LF_PrisonProperty.ClearOutfitOverride();
			return;
		}

		InventoryStorageManagerComponent manager = LF_Component<InventoryStorageManagerComponent>.Find(body);
		ctx.True(manager != null, "the character has an inventory manager");
		string civilian = WornList(body);
		IEntity pocketed;
		if (manager)
			pocketed = PutInPocket(manager, FirstWorn(body));

		ctx.True(pocketed != null, "a pocket item goes into the jacket before booking");
		EntityID pocketedId = EntityID.INVALID;
		if (pocketed)
			pocketedId = pocketed.GetID();

		ctx.True(!civilian.IsEmpty(), "the character wears clothes before booking: " + civilian);
		if (ctx.FailureCount() > 0)
		{
			Finish(body, key);
			return;
		}

		// Booking.
		if (!RedProof())
			LF_PrisonProperty.Book(key, body);

		LF_StorageSnapshotRecord bag = LF_PrisonProperty.GetBag(key);
		ctx.True(bag != null, "booking holds a property bag");
		ctx.EqualStr(civilian, BagRootList(bag), "every worn piece is in the bag");
		ctx.EqualStr(LF_Utils.GetPrefabName(LF_PrisonProperty.FindWornOutfit(body)) + ";", WornList(body), "the prisoner wears the outfit and nothing else");
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) != null, "the outfit is worn");
		ctx.True(bag && bag.CountPrefab(POCKET_ITEM) == 0, "the pocket item is not bagged: it fits the outfit");
		ctx.True(OnBody(body, pocketedId), "the jacket's pocket item moved into the outfit as the same entity");

		// Something gathered in the cell, in the outfit's pocket: it comes out as the same entity.
		IEntity gathered;
		if (manager)
			gathered = PutInPocket(manager, LF_PrisonProperty.FindWornOutfit(body));

		ctx.True(gathered != null, "an item goes into the outfit's pocket");
		EntityID gatheredId = EntityID.INVALID;
		if (gathered)
			gatheredId = gathered.GetID();

		// Release.
		if (!RedProof())
			LF_PrisonProperty.Restore(key, body);

		ctx.EqualStr(civilian, WornList(body), "release puts the same pieces back on");
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) == null, "release takes the outfit off");
		ctx.False(LF_PrisonProperty.HasBag(key), "release empties the bag");
		ctx.True(OnBody(body, gatheredId), "the outfit's pocket item is the same entity, now on the body");
		ctx.True(OnBody(body, pocketedId), "the pocket item from before booking is the same entity, still carried");
		ctx.Equal(2, LF_InventoryUtils.FindItemsByPrefab(manager, POCKET_ITEM).Count(), "both pocket items are carried, none copied");

		ctx.False(LF_PrisonProperty.Restore(key, body), "a second release does nothing");
		ctx.EqualStr(civilian, WornList(body), "a second release adds no piece");

		// Save round trip: the bag is a carried-store record; a load applied twice keeps one bag.
		if (!RedProof())
			LF_PrisonProperty.Book(key, body);

		int bagged;
		if (LF_PrisonProperty.GetBag(key))
			bagged = LF_PrisonProperty.GetBag(key).m_aItems.Count();

		array<ref LF_StorageSnapshotRecord> saved = LF_StorageSnapshot.ExportAll();
		LF_StorageSnapshot.ApplyAll(saved);
		LF_StorageSnapshot.ApplyAll(saved);
		ctx.True(LF_PrisonProperty.HasBag(key), "the bag survives the save round trip");
		ctx.True(bagged > 0, "the second booking bagged the clothes again");
		if (LF_PrisonProperty.GetBag(key))
			ctx.Equal(bagged, LF_PrisonProperty.GetBag(key).m_aItems.Count(), "a load applied twice does not duplicate a piece");

		LF_PrisonProperty.Restore(key, body);
		ctx.EqualStr(civilian, WornList(body), "the reloaded bag puts back each piece once");

		// A missing outfit books without the swap.
		LF_PrisonProperty.SetOutfitForTests(MISSING_OUTFIT);
		int unswapped = LF_PrisonProperty.GetUnswappedCount();
		ctx.False(LF_PrisonProperty.Book(key, body), "a missing outfit prefab does not swap");
		ctx.Equal(unswapped + 1, LF_PrisonProperty.GetUnswappedCount(), "a missing outfit prefab logs LF_Debug.Error");
		ctx.False(LF_PrisonProperty.HasBag(key), "a missing outfit holds no bag");
		ctx.EqualStr(civilian, WornList(body), "a missing outfit leaves the clothes on");

		// The jail's own hooks: an arrest books, a served sentence hands the bag back and the slip moves with it.
		LF_PrisonProperty.SetOutfitForTests(OUTFIT);
		LF_Jail.SyncPlacedCell();
		if (LF_Jail.HasCell())
			RunJailPath(ctx, body, key, civilian);
		else
			ctx.Fail("the DebugWorld cell is placed");

		Finish(body, key);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunJailPath(LF_TestContext ctx, IEntity body, string key, string civilian)
	{
		string officerUid = "prison-property-officer";
		LF_Jail.Configure(60, 300, 1, 8);
		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(officerUid);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(key);
		prisoner.SetWantedLevel(1);

		ctx.True(LF_Jail.Arrest(officerUid, key, body), "the arrest sentences the stand-in");
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) != null, "the arrest dresses the outfit");
		ctx.True(LF_PrisonProperty.HasBag(key), "the arrest holds the bag");

		array<LF_JailSlipComponent> slips = {};
		LF_JailSlip.FindCarried(body, slips);
		ctx.Equal(1, slips.Count(), "the slip is handed into the outfit");

		array<string> online = {key};
		LF_Jail.TickOnline(LF_Jail.GetRemaining(key) + 1, online);
		ctx.False(LF_Jail.IsServing(key), "the sentence is served");
		ctx.EqualStr(civilian, WornList(body), "the served release puts the clothes back on");
		ctx.False(LF_PrisonProperty.HasBag(key), "the served release empties the bag");
		LF_JailSlip.FindCarried(body, slips);
		ctx.Equal(1, slips.Count(), "the stamped slip stays carried");
		if (slips.Count() == 1)
			ctx.True(slips[0].IsReleased(), "the carried slip is the stamped one");
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the pocket item into a storage of the piece. \return It, or null when it did not go in.
	static IEntity PutInPocket(InventoryStorageManagerComponent manager, IEntity piece)
	{
		if (!piece)
			return null;

		BaseInventoryStorageComponent pocket = BaseInventoryStorageComponent.Cast(piece.FindComponent(BaseInventoryStorageComponent));
		IEntity item = LF_Utils.SpawnEntityPrefab(POCKET_ITEM, piece.GetOrigin());
		if (!pocket || !item)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(item);
			return null;
		}

		if (manager.TryInsertItemInStorage(item, pocket))
			return item;

		SCR_EntityHelper.DeleteEntityAndChildren(item);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static bool OnBody(IEntity body, EntityID id)
	{
		if (id == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return false;

		IEntity entity = GetGame().GetWorld().FindEntityByID(id);
		return entity && LF_InventoryUtils.GetStorageHierachyRoot(entity) == body;
	}

	//------------------------------------------------------------------------------------------------
	static IEntity FirstWorn(IEntity body)
	{
		array<Managed> components = {};
		body.FindComponents(BaseInventoryStorageComponent, components);
		foreach (Managed component : components)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(component);
			if (!storage)
				continue;

			for (int slot = 0; slot < storage.GetSlotsCount(); slot++)
			{
				IEntity item = storage.Get(slot);
				if (LF_PrisonProperty.IsCloth(item))
					return item;
			}
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(IEntity body, string key)
	{
		LF_PrisonProperty.ClearBag(key);
		LF_PrisonProperty.ClearOutfitOverride();
		LF_TestCharacterFixture.Delete(body);
	}

	//------------------------------------------------------------------------------------------------
	//! The worn clothes' prefabs, sorted and joined.
	static string WornList(IEntity body)
	{
		array<string> names = {};
		if (!body)
			return string.Empty;

		array<Managed> components = {};
		body.FindComponents(BaseInventoryStorageComponent, components);
		array<IEntity> seen = {};
		foreach (Managed component : components)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(component);
			if (!storage)
				continue;

			for (int slot = 0; slot < storage.GetSlotsCount(); slot++)
			{
				IEntity item = storage.Get(slot);
				if (!item || seen.Find(item) != -1)
					continue;

				seen.Insert(item);
				if (LF_PrisonProperty.IsCloth(item))
					names.Insert(LF_Utils.GetPrefabName(item));
			}
		}

		return Join(names);
	}

	//------------------------------------------------------------------------------------------------
	static string BagRootList(LF_StorageSnapshotRecord bag)
	{
		array<string> names = {};
		if (bag)
		{
			foreach (LF_StorageItemRecord item : bag.m_aItems)
			{
				if (item && item.m_iParent == -1)
					names.Insert(item.m_sPrefab);
			}
		}

		return Join(names);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Join(array<string> names)
	{
		names.Sort();
		string joined;
		foreach (string name : names)
			joined += name + ";";

		return joined;
	}
}
