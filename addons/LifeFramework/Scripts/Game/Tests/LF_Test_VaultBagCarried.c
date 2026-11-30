// red-proof: 2026-11-30 `tools\cli test --no-build --only LF_Test_VaultBagCarried` on the unfixed LF_Bank.FillVaultBag:
//   - a bag carried out of the vault is not filled (expected 250, got 400)
//   - a fresh bag takes the vault's place
// Green with the room check.
//! crime/vault-bag-carried (#5505): the vault haul fills only a money bag that lies in the vault room.
//! A bag carried out keeps what it held and a fresh bag in the vault takes the haul; a bag gone from
//! the vault (a world reset deletes a fresh one) is replaced by another fresh bag in the room.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_VaultBagCarried : LF_Test
{
	protected static const string VAULT_ID = "vault-bag-carried-vault";
	protected static const string VAULT_ID_EARLY = "vault-bag-gone-early-vault";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/vault-bag-carried";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity vault = LF_Places.Find(LF_Bank.PLACE_KIND, LF_TestAnnex.BANK_VAULT);
		if (!vault)
		{
			ctx.NotNull(vault, "the annex vault is placed");
			return;
		}

		ctx.True(LF_Places.Register(LF_Bank.PLACE_KIND, VAULT_ID, vault), "the annex vault stands in for the test vault");
		vector vaultAt = vault.GetOrigin();

		IEntity bag = LF_Utils.SpawnEntityPrefab(LF_Bank.BagPrefab(), vaultAt + "1 0 0", "0 0 0", false);
		IEntity fresh;
		IEntity again;
		ctx.NotNull(bag, "the placed bag spawns");
		if (bag && LF_Places.Register(LF_Bank.BAG_PLACE_KIND, VAULT_ID, bag))
		{
			LF_Bank.FillVaultBag(VAULT_ID, 250);
			ctx.Equal(250, LF_Bank.ReadWorldBagCash(bag), "a bag in the vault is filled");

			// Carried out of the bank: 40 m from the vault.
			bag.SetOrigin(vaultAt + "40 0 0");
			bag.Update();
			LF_Bank.FillVaultBag(VAULT_ID, 400);
			ctx.Equal(250, LF_Bank.ReadWorldBagCash(bag), "a bag carried out of the vault is not filled");

			fresh = LF_Places.Find(LF_Bank.BAG_PLACE_KIND, VAULT_ID);
			ctx.True(fresh != null && fresh != bag, "a fresh bag takes the vault's place");
			if (fresh && fresh != bag)
			{
				ctx.Equal(400, LF_Bank.ReadWorldBagCash(fresh), "the fresh bag holds the haul");
				ctx.True(vector.Distance(fresh.GetOrigin(), vaultAt) <= LF_Bank.VAULT_ROOM_M, "the fresh bag lies in the vault room");

				// A world reset deletes the fresh bag: the next haul still lands in the vault.
				SCR_EntityHelper.DeleteEntityAndChildren(fresh);
				fresh = null;
				LF_Bank.FillVaultBag(VAULT_ID, 300);
				again = LF_Places.Find(LF_Bank.BAG_PLACE_KIND, VAULT_ID);
				ctx.NotNull(again, "a bag gone from the vault is replaced");
				if (again)
					ctx.Equal(300, LF_Bank.ReadWorldBagCash(again), "the replacement holds the haul");
			}
		}
		else
		{
			ctx.True(false, "the bag is placed under the test vault id");
		}

		if (again)
			SCR_EntityHelper.DeleteEntityAndChildren(again);

		if (fresh && fresh != bag)
			SCR_EntityHelper.DeleteEntityAndChildren(fresh);

		if (bag)
			SCR_EntityHelper.DeleteEntityAndChildren(bag);

		LF_Places.Unregister(LF_Bank.BAG_PLACE_KIND, VAULT_ID);
		LF_Places.Unregister(LF_Bank.PLACE_KIND, VAULT_ID);

		RunGoneBeforeFirstHaul(ctx, vault);
	}

	//------------------------------------------------------------------------------------------------
	//! The bag's home is noted at world start: a bag deleted before the first haul is still replaced.
	protected void RunGoneBeforeFirstHaul(LF_TestContext ctx, IEntity vault)
	{
		ctx.True(LF_Places.Register(LF_Bank.PLACE_KIND, VAULT_ID_EARLY, vault), "the annex vault stands in for the second test vault");
		IEntity bag = LF_Utils.SpawnEntityPrefab(LF_Bank.BagPrefab(), vault.GetOrigin() + "1 0 0", "0 0 0", false);
		IEntity fresh;
		if (bag && LF_Places.Register(LF_Bank.BAG_PLACE_KIND, VAULT_ID_EARLY, bag))
		{
			LF_Bank.RememberBagHome(VAULT_ID_EARLY);
			SCR_EntityHelper.DeleteEntityAndChildren(bag);
			bag = null;

			LF_Bank.FillVaultBag(VAULT_ID_EARLY, 500);
			fresh = LF_Places.Find(LF_Bank.BAG_PLACE_KIND, VAULT_ID_EARLY);
			ctx.NotNull(fresh, "a bag gone before the first haul is replaced");
			if (fresh)
				ctx.Equal(500, LF_Bank.ReadWorldBagCash(fresh), "the replacement holds the first haul");
		}
		else
		{
			ctx.True(false, "the second bag is placed under its test vault id");
		}

		if (fresh)
			SCR_EntityHelper.DeleteEntityAndChildren(fresh);

		if (bag)
			SCR_EntityHelper.DeleteEntityAndChildren(bag);

		LF_Places.Unregister(LF_Bank.BAG_PLACE_KIND, VAULT_ID_EARLY);
		LF_Places.Unregister(LF_Bank.PLACE_KIND, VAULT_ID_EARLY);
	}
}
