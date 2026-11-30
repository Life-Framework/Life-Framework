// red-proof: a bug fix (review of #5560). On the unfixed LF_PrisonProperty.Book the second booking deleted the jacket
// the escapee changed into (`the jacket worn at the re-arrest still exists` failed); with the fix it lies at the feet.

//! An escapee keeps the prison outfit and the bag waits for the next spawn (#5331). One who changes out of the outfit
//! and is arrested again is booked with the bag already held: the clothes they wear then are theirs and must never be
//! deleted.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonPropertyRearrest : LF_Test
{
	override string GetName()
	{
		return "police/prison-property-rearrest";
	}

	override void Run(LF_TestContext ctx)
	{
		string key = "prison-property-rearrest";
		LF_PrisonProperty.ClearBag(key);
		LF_PrisonProperty.SetOutfitForTests(LF_Test_PrisonProperty.OUTFIT);

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
		{
			LF_PrisonProperty.ClearOutfitOverride();
			return;
		}

		InventoryStorageManagerComponent manager = LF_Component<InventoryStorageManagerComponent>.Find(body);
		IEntity firstPiece = LF_Test_PrisonProperty.FirstWorn(body);
		ResourceName jacketPrefab;
		if (firstPiece)
			jacketPrefab = LF_Utils.GetPrefabName(firstPiece);

		ctx.True(manager != null && !jacketPrefab.IsEmpty(), "the character wears a piece of clothing");
		if (ctx.FailureCount() > 0)
		{
			Finish(body, key, EntityID.INVALID);
			return;
		}

		// First arrest: booked, the bag is held.
		LF_PrisonProperty.Book(key, body);
		ctx.True(LF_PrisonProperty.HasBag(key), "the first booking holds the bag");
		IEntity outfit = LF_PrisonProperty.FindWornOutfit(body);
		ctx.True(outfit != null, "the first booking dresses the outfit");

		// The escape: the outfit comes off and the escapee wears a jacket of their own (bought or looted on the run).
		if (outfit)
		{
			InventoryItemComponent outfitItem = LF_Component<InventoryItemComponent>.Find(outfit);
			if (outfitItem && outfitItem.GetParentSlot())
				manager.TryRemoveItemFromStorage(outfit, outfitItem.GetParentSlot().GetStorage());

			SCR_EntityHelper.DeleteEntityAndChildren(outfit);
		}

		IEntity jacket = LF_Utils.SpawnEntityPrefab(jacketPrefab, body.GetOrigin());
		bool worn;
		if (jacket)
		{
			EntityID scope = LF_ServerInsertScope.Begin(jacket);
			worn = manager.TryInsertItem(jacket, EStoragePurpose.PURPOSE_LOADOUT_PROXY);
			LF_ServerInsertScope.End(scope);
		}

		ctx.True(worn, "the escapee wears a jacket of their own");
		EntityID jacketId = EntityID.INVALID;
		if (jacket)
			jacketId = jacket.GetID();

		if (!worn)
		{
			Finish(body, key, jacketId);
			return;
		}

		// The re-arrest: the bag is still held, the escapee does not wear the outfit.
		LF_PrisonProperty.Book(key, body);
		ctx.True(LF_PrisonProperty.FindWornOutfit(body) != null, "the re-arrest dresses the outfit");
		IEntity after = GetGame().GetWorld().FindEntityByID(jacketId);
		ctx.True(after != null, "the jacket worn at the re-arrest still exists");
		if (after)
			ctx.True(vector.Distance(after.GetOrigin(), body.GetOrigin()) < 3, "the jacket lies at the prisoner's feet");

		Finish(body, key, jacketId);
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(IEntity body, string key, EntityID jacketId)
	{
		if (jacketId != EntityID.INVALID && GetGame() && GetGame().GetWorld())
		{
			IEntity jacket = GetGame().GetWorld().FindEntityByID(jacketId);
			if (jacket && LF_InventoryUtils.GetStorageHierachyRoot(jacket) != body)
				SCR_EntityHelper.DeleteEntityAndChildren(jacket);
		}

		LF_PrisonProperty.ClearBag(key);
		LF_PrisonProperty.ClearOutfitOverride();
		LF_TestCharacterFixture.Delete(body);
	}
}
