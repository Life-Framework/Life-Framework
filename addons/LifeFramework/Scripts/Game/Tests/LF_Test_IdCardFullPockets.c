// red-proof: observed 2026-12-01 with `tools\cli test --no-build --only LF_Test_IdCardFullPockets` on the unfixed
// LF_IdCard.Grant (it deleted the card and returned false when TryInsertItem failed): `FAIL creation/id-card-full-pockets`,
// `- a character with full pockets is still handed their card (it lies at their feet)`; green once the card stays at the feet.

//! creation/id-card-full-pockets (checklist batch 2): the clerk's quest hands the card over once. With full pockets the
//! card used to be deleted (`card not granted: no room`) and the registry never printed it, so the player lost it for
//! good (the clerk replaces only a card that was issued). Now it lies at their feet, numbered and in the registry.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_IdCardFullPockets : LF_Test
{
	protected static const string HOLDER = "creation-id-card-full-pockets-holder";
	protected static const int MAX_FILL = 80;
	protected static const ResourceName KEY = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";

	protected ref array<IEntity> m_aFound = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "creation/id-card-full-pockets";
	}

	//------------------------------------------------------------------------------------------------
	//! Inserts copies of the prefab until one does not fit. \return How many went in.
	protected int Fill(InventoryStorageManagerComponent storage, IEntity character, ResourceName prefab)
	{
		int count;
		for (int i = 0; i < MAX_FILL; i++)
		{
			IEntity filler = LF_Utils.SpawnEntityPrefab(prefab, character.GetOrigin() + "0 2 0");
			if (!filler)
				break;

			LF_IdCardComponent filling = LF_Component<LF_IdCardComponent>.Find(filler);
			if (filling)
				filling.Issue("creation-id-card-filler-" + i, "Fill", "Er", 30);

			if (!storage.TryInsertItem(filler))
			{
				LF_TestCharacterFixture.Delete(filler);
				break;
			}

			count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnEntity(IEntity entity)
	{
		LF_IdCardComponent card = LF_Component<LF_IdCardComponent>.Find(entity);
		if (card && card.GetHolderId() == HOLDER && !entity.GetParent())
			m_aFound.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity character = LF_TestCharacterFixture.Spawn(ctx);
		if (!character)
			return;

		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(character);
		ctx.NotNull(storage, "the character has an inventory");
		if (!storage)
		{
			LF_TestCharacterFixture.Delete(character);
			return;
		}

		// Big items first, then house keys, then other holders' cards (a card is a gadget: it would otherwise go in a hand).
		int filled = Fill(storage, character, LF_TestCharacterFixture.JACKET_PREFAB) + Fill(storage, character, KEY) + Fill(storage, character, LF_IdCard.Prefab());
		ctx.True(filled > 0 && filled < 3 * MAX_FILL, "the pockets filled up before the cap (" + filled + " items)");

		bool granted = LF_IdCard.Grant(character, HOLDER, "Ada", "Lovelace", 36);
		ctx.True(granted, "a character with full pockets is still handed their card (it lies at their feet)");

		LF_PhotoIdRow row = LF_PhotoIdCard.Current(HOLDER);
		ctx.True(row != null, "the card is in the registry, so the clerk can replace it later");

		array<LF_IdCardComponent> carried = {};
		LF_IdCard.FindCarried(character, carried);
		int own;
		foreach (LF_IdCardComponent held : carried)
		{
			if (held.GetHolderId() == HOLDER)
				own++;
		}

		ctx.Equal(0, own, "the card is not carried (pockets and hands are full)");

		m_aFound.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(character.GetOrigin(), 3, OnEntity, null, EQueryEntitiesFlags.ALL);
		ctx.Equal(1, m_aFound.Count(), "the card lies within 3 m of the character");
		foreach (IEntity lying : m_aFound)
		{
			LF_TestCharacterFixture.Delete(lying);
		}

		LF_TestCharacterFixture.Delete(character);
	}
}
