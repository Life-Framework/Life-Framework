// red-proof: #6227 (2026-12-03): with the card contexts back on the mesh-less root (the old prefab) `tools\cli test --only LF_Test_TownBoardWorld --no-cache` fails
// red-proof: on "the mesh-less root hosts no card contexts" and "a child of the board (the cork) has the actions manager"; green with the cork hosting them.
// red-proof: [LFTEST] RED-OK townboard/board-world (fails with the hook on, 39 assertions) (tools/cli test --no-build --red, 2026-11-16)
// red-proof: Observed 2026-11-16 with `tools\cli test --no-build --only LF_Test_TownBoardWorld --world Worlds/GridWorld/GridWorld.ent`
// before the grid cell placed the post_office sign: `a card pointed at the post office sign finds it through LF_Places`. Green with the cell.
//! The town board prop: one card context over each face slot (where LF_TownBoardFace draws the card),
//! each carrying the read action for its own slot, an empty slot offering nothing; and a card pointed
//! at a placed sign finds it through LF_Places and reads a distance and a direction from the board.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_TownBoardWorld : LF_Test
{
	static const ResourceName PREFAB = "{EE587A113AF85FC5}Prefabs/Props/Signs/LF_TownBoard.et";

	override string GetName()
	{
		return "townboard/board-world";
	}

	protected static BaseContainer FindContext(BaseContainerList contexts, string name)
	{
		for (int i = 0; i < contexts.Count(); i++)
		{
			string have;
			contexts.Get(i).Get("ContextName", have);
			if (have == name)
				return contexts.Get(i);
		}

		return null;
	}

	override void Run(LF_TestContext ctx)
	{
		LF_TownBoardConfig config = new LF_TownBoardConfig();
		config.m_aCards = {};
		for (int i = 0; i < 3; i++)
		{
			LF_TownBoardCard card = new LF_TownBoardCard();
			card.m_sId = "c" + i.ToString();
			card.m_sTitle = "Card " + i.ToString();
			card.m_sPlaceKind = LF_SignComponent.PLACE_KIND;
			card.m_sPlaceId = "post_office";
			config.m_aCards.Insert(card);
		}

		LF_TownBoard.UseConfig(config);
		IEntity board = LF_Utils.SpawnEntityPrefab(PREFAB, "0 -50 0");
		ctx.True(board != null, "the town board spawns");
		if (!board)
		{
			LF_TownBoard.UseConfig(null);
			return;
		}

		LF_TownBoardComponent face = LF_TownBoardComponent.Cast(board.FindComponent(LF_TownBoardComponent));
		ctx.True(face != null, "the board draws a face");
		// The cards are read through the cork child, not the mesh-less root: the engine's interaction pick finds an actions
		// manager only on an entity with its own mesh and collider (the aim ray hit the cork, and the root's twelve contexts
		// were never offered on Saint-Philippe or Provins, #6227). A headless server builds no cork child, so the placement is
		// read from the prefab data, which is what every rendering client instantiates.
		ctx.True(board.FindComponent(BaseActionsManagerComponent) == null, "the mesh-less root hosts no card contexts");
		Resource resource = Resource.Load(PREFAB);
		IEntitySource root;
		if (resource && resource.IsValid())
			root = resource.GetResource().ToEntitySource();

		ctx.True(root != null, "the town board prefab loads");
		IEntityComponentSource manager;
		vector corkAt;
		if (root)
		{
			for (int c = 0; c < root.GetNumChildren() && !manager; c++)
			{
				IEntitySource child = root.GetChild(c);
				for (int k = 0; k < child.GetComponentCount() && !manager; k++)
				{
					if (child.GetComponent(k).GetClassName() == "ActionsManagerComponent")
					{
						manager = child.GetComponent(k);
						child.Get("coords", corkAt);
					}
				}
			}
		}

		ctx.True(manager != null, "a child of the board (the cork) has the actions manager");
		if (face && manager)
		{
			BaseContainerList contexts = manager.GetObjectArray("ActionContexts");
			BaseContainerList actions = manager.GetObjectArray("additionalActions");
			ctx.Equal(LF_TownBoard.MAX_CARDS, contexts.Count(), "a context for every slot");
			ctx.Equal(LF_TownBoard.MAX_CARDS, actions.Count(), "a read action for every slot");
			int shown = 0;
			for (int i2 = 0; i2 < actions.Count(); i2++)
			{
				BaseContainer action = actions.Get(i2);
				int slot;
				action.Get("m_iSlot", slot);
				array<string> parents = {};
				action.Get("ParentContextList", parents);
				ctx.True(parents.Count() == 1 && parents[0] == "LF_TownCard" + slot.ToString(), "the action reads its own context's slot " + slot.ToString());
				BaseContainer context = FindContext(contexts, "LF_TownCard" + slot.ToString());
				ctx.True(context != null, "slot " + slot.ToString() + " has its context");
				if (!context)
					continue;

				vector offset;
				context.GetObject("Position").Get("Offset", offset);
				// In the board's own space: the contexts are on the cork child, the face offset is the board's.
				vector atBoard = corkAt + offset;
				vector expected = face.GetFaceOffset() + LF_TownBoardFace.SlotCentreMeters(slot, face.GetFaceScale());
				float off = vector.Distance(Vector(atBoard[0], atBoard[1], 0), Vector(expected[0], expected[1], 0));
				ctx.True(off < 0.02, string.Format("card %1's context sits on its card (%2 m off)", slot, off));
				ctx.True(atBoard[2] < face.GetFaceOffset()[2], "card " + slot.ToString() + "'s context is in front of the cork");
				if (LF_TownBoard.CardAt(slot) != null)
					shown++;
			}

			ctx.Equal(3, shown, "three cards offer three reads; the empty slots offer nothing");
		}

		SCR_EntityHelper.DeleteEntityAndChildren(board);

		// The card's place is the post office sign, found by component.
		vector place;
		bool found = false;
		if (!RedProof())
			found = LF_TownBoard.FindPlace(LF_TownBoard.CardAt(0), place);

		ctx.True(found, "a card pointed at the post office sign finds it through LF_Places");
		if (found)
		{
			vector from = place + Vector(0, 0, -100);
			string where = LF_TownBoard.WhereText(LF_TownBoard.CardAt(0), from);
			ctx.True(where.Contains("100") && where.Contains(LF_TownBoard.Text("#LF-TownBoard_Dir_N")), "100 m south of it, the card reads 100 m north: " + where);
			ctx.True(LF_Waypoint.Mark("c0", LF_TownBoard.PlaceName(LF_TownBoard.CardAt(0)), place), "the place can be marked");
			ctx.True(LF_Waypoint.Arrive(place + Vector(2, 0, 2)), "standing at the sign arrives");
		}

		LF_Waypoint.ResetStatics();
		LF_TownBoard.UseConfig(null);
	}
}
