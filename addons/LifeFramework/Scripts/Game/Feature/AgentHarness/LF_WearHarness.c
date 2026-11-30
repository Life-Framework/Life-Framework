// Harness verb `wear` (#5211, replay round A): put on a piece of clothing a character carries, the way the
// inventory screen's Equip button does, so a proof can see the worn look (a mask, a coverall) without a mouse.
//   wear <part>     put on the first carried clothing item whose prefab path contains <part> (case-insensitive);
//                   what sits in that slot goes into the pack in its place. `ok wear <file> area=<slot> replaced=<file|none>`
//   wear list       what the loadout wears now: `ok worn n=<count> [<file>,<file>]`
// It runs on the client the command lands on, through SCR_InventoryStorageManagerComponent.EquipCloth (the
// call the screen makes), so the server's own access checks decide. A part that names no carried clothing item,
// or one already worn, changes nothing and answers `error ...` or `ok wear <file> already_worn`.

//------------------------------------------------------------------------------------------------
class LF_WearHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "wear";
	static const string MODE_LIST = "list";

	//------------------------------------------------------------------------------------------------
	static string FileOf(IEntity entity)
	{
		if (!entity || !entity.GetPrefabData())
			return "none";

		return FilePath.StripPath(entity.GetPrefabData().GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	//! `ok worn n=<count> [<file>,<file>]`: every piece in the loadout slots.
	static string Worn(IEntity user)
	{
		EquipedLoadoutStorageComponent loadout = LF_Component<EquipedLoadoutStorageComponent>.Find(user);
		if (!loadout)
			return "error no_loadout";

		string names;
		int count;
		for (int slot = 0; slot < loadout.GetSlotsCount(); slot++)
		{
			IEntity item = loadout.Get(slot);
			if (!item)
				continue;

			if (count > 0)
				names += ",";

			names += FileOf(item);
			count++;
		}

		return string.Format("ok worn n=%1 [%2]", count, names);
	}

	//------------------------------------------------------------------------------------------------
	//! Put on the first carried clothing item matching `part`.
	//! \return "ok wear ..." or "error <reason>"; a refusal changes nothing.
	static string Wear(IEntity user, string part)
	{
		if (!user)
			return "error no_character";

		if (part.IsEmpty())
			return "error usage_wear_part_or_list";

		if (part == MODE_LIST)
			return Worn(user);

		SCR_InventoryStorageManagerComponent manager = LF_Component<SCR_InventoryStorageManagerComponent>.Find(user);
		EquipedLoadoutStorageComponent loadout = LF_Component<EquipedLoadoutStorageComponent>.Find(user);
		if (!manager || !loadout)
			return "error no_inventory";

		string wanted = part;
		wanted.ToLower();
		array<IEntity> carried = {};
		manager.GetItems(carried);
		foreach (IEntity item : carried)
		{
			if (!item || !item.GetPrefabData())
				continue;

			string lower = item.GetPrefabData().GetPrefabName();
			lower.ToLower();
			if (!lower.Contains(wanted))
				continue;

			BaseLoadoutClothComponent cloth = LF_Component<BaseLoadoutClothComponent>.Find(item);
			if (!cloth || !cloth.GetAreaType())
				continue;

			typename area = cloth.GetAreaType().Type();
			IEntity inSlot = loadout.GetClothFromArea(area);
			if (inSlot == item)
			{
				LF_Debug.Info(FEATURE, string.Format("wear %1: already worn", FileOf(item)));
				return string.Format("ok wear %1 already_worn area=%2", FileOf(item), area.ToString());
			}

			manager.EquipCloth(item);
			LF_Debug.Info(FEATURE, string.Format("wear %1 in %2, replacing %3", FileOf(item), area.ToString(), FileOf(inSlot)));
			return string.Format("ok wear %1 area=%2 replaced=%3", FileOf(item), area.ToString(), FileOf(inSlot));
		}

		LF_Debug.Error(FEATURE, string.Format("wear refused: no carried clothing item matches '%1'", part));
		return "error no_clothing_carried " + part;
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_WearHarness.VERB)
			return super.Handle(cmd);

		string reply = LF_WearHarness.Wear(LF_Utils.GetLocalCharacter(), cmd.Arg1);
		if (reply.StartsWith("ok "))
			LF_AgentHarness.Answer(cmd.Id, "ok", reply.Substring(3, reply.Length() - 3)); // lf-bounded: a short reply
		else
			LF_AgentHarness.Answer(cmd.Id, "error", reply.Substring(6, reply.Length() - 6)); // lf-bounded: a short reply

		return true;
	}
}
