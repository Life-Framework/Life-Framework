// red-proof: 2026-11-29 `tools/cli test --no-build --red LF_Test_HideoutPerkStationPress`: RED PROOF OK with the machine left on required perk NONE (the old CanProcessUser rule): `the holder works the press (expected 0, got 2)`, `the holder carries the juice (expected 1, got 0)`. Green with the PRESS machine, 2 of 2 on `--only`.
//! hideouts/perk-station-press (#5302, HO-6, D4): a chain station whose LF_HideoutMachineComponent requires
//! the PRESS perk. A member of the holding organization works it with no processing upgrade bought (load,
//! eight units of work, collect the juice); a member of another organization and a stranger are refused
//! with NOT_HOLDER; the same station pointed at a GARAGE hideout refuses everyone, the holder too. The
//! step is the core "cider" press (core data, not pack data); the tobacco press is only config rows.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutPerkStationPress : LF_Test
{
	protected static const ResourceName STATION = "{E1B3D4AFB814C43E}Prefabs/Debug/LF_TestPressStation.et";
	protected static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
	protected static const ResourceName JUICE = "{1DBD99E6347DE1AD}Prefabs/Items/Drinks/AppleJuice.et";
	static const string SITE_PRESS = "test.perkpress.press";
	static const string SITE_GARAGE = "test.perkpress.garage";
	protected static const string STATION_KEY = "test-perk-press-station";
	protected static const string CHAIN_SITE = "test-perk-press-chain-site";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/perk-station-press";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Anchor(vector at)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = at;
		return GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;
		IEntity pressDoor = Anchor("3300 0 3200");
		IEntity garageDoor = Anchor("3310 0 3200");
		IEntity member = LF_TestCharacterFixture.Spawn(ctx);
		IEntity other = LF_TestCharacterFixture.Spawn(ctx);
		IEntity stranger = LF_TestCharacterFixture.Spawn(ctx);
		IEntity stationEntity;
		if (member)
			stationEntity = LF_Utils.SpawnEntityPrefab(STATION, member.GetOrigin() + "30 0 0");

		LF_ChainStationComponent station;
		LF_HideoutMachineComponent machine;
		if (stationEntity)
		{
			station = LF_Component<LF_ChainStationComponent>.Find(stationEntity);
			machine = LF_Component<LF_HideoutMachineComponent>.Find(stationEntity);
		}

		ctx.NotNull(station, "the press fixture spawns with its chain station");
		ctx.NotNull(machine, "the press fixture spawns with its hideout machine");
		if (pressDoor && garageDoor && member && other && stranger && station && machine)
			RunWiped(ctx, pressDoor, garageDoor, member, other, stranger, station, machine);

		LF_ChainSites.Remove(CHAIN_SITE);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_PRESS);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_GARAGE);
		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

		LF_TestCharacterFixture.Delete(member);
		LF_TestCharacterFixture.Delete(other);
		LF_TestCharacterFixture.Delete(stranger);
		if (stationEntity)
			SCR_EntityHelper.DeleteEntityAndChildren(stationEntity);

		SCR_EntityHelper.DeleteEntityAndChildren(pressDoor);
		SCR_EntityHelper.DeleteEntityAndChildren(garageDoor);
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWiped(LF_TestContext ctx, IEntity pressDoor, IEntity garageDoor, IEntity member, IEntity other, IEntity stranger, LF_ChainStationComponent station, LF_HideoutMachineComponent machine)
	{
		LF_OrganizationManager.Reset();
		LF_Hideout.Reset();

		ctx.True(LF_Hideout.MarkBaseDoor(SITE_PRESS, pressDoor, LF_EHideoutPerk.PRESS), "the press door is a base site");
		ctx.True(LF_Hideout.MarkBaseDoor(SITE_GARAGE, garageDoor, LF_EHideoutPerk.GARAGE), "the garage door is a base site");

		string founder = "perkpress-founder";
		string memberId = "perkpress-member";
		string otherFounder = "perkpress-other-founder";
		string strangerId = "perkpress-stranger";
		LF_Organization holders = LF_OrganizationManager.Create(founder, "Press Holders");
		LF_Organization rivals = LF_OrganizationManager.Create(otherFounder, "Press Rivals");
		ctx.NotNull(holders, "the holding organization exists");
		ctx.NotNull(rivals, "the other organization exists");
		if (!holders || !rivals)
			return;

		ctx.True(LF_OrganizationManager.Invite(holders.GetId(), founder, memberId), "the founder adds a member");
		ctx.True(LF_Hideout.Assign(SITE_PRESS, holders.GetId()), "the holders lease the press site");
		ctx.True(LF_Hideout.Assign(SITE_GARAGE, holders.GetId()), "the holders lease the garage site");
		ctx.False(holders.HasProcessingSlot(), "the holders bought no processing upgrade");

		LF_Hideout.BindCharacter(member, memberId);
		LF_Hideout.BindCharacter(other, otherFounder);
		LF_Hideout.BindCharacter(stranger, strangerId);

		vector spot = station.GetOwner().GetOrigin();
		station.Configure(STATION_KEY, CHAIN_SITE, "cider", "press");
		LF_ChainSites.Register(CHAIN_SITE, "cider", spot);
		LF_ChainSites.ClearHeat(CHAIN_SITE);
		if (!RedProof())
			machine.Configure(SITE_PRESS, LF_EHideoutPerk.PRESS);
		else
			machine.Configure(SITE_PRESS, LF_EHideoutPerk.NONE);

		member.SetOrigin(spot + "0.8 0 0");
		other.SetOrigin(spot + "-0.8 0 0");
		stranger.SetOrigin(spot + "0 0 0.8");

		InventoryStorageManagerComponent bag = LF_InventoryUtils.GetResponsibleStorageManager(member);
		InventoryStorageManagerComponent otherBag = LF_InventoryUtils.GetResponsibleStorageManager(other);
		InventoryStorageManagerComponent strangerBag = LF_InventoryUtils.GetResponsibleStorageManager(stranger);
		ctx.NotNull(bag, "the member has an inventory");
		ctx.NotNull(otherBag, "the other organization's member has an inventory");
		ctx.NotNull(strangerBag, "the stranger has an inventory");
		if (!bag || !otherBag || !strangerBag)
			return;

		LF_InventoryUtils.AddAmount(bag, APPLE, 4);
		LF_InventoryUtils.AddAmount(otherBag, APPLE, 4);
		LF_InventoryUtils.AddAmount(strangerBag, APPLE, 4);

		// Outsiders first: a refusal takes nothing and loads nothing.
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerLoad(other, 1000), "a member of another organization is refused the press");
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerLoad(stranger, 1000), "a stranger is refused the press");
		ctx.Equal(4, LF_InventoryUtils.GetAmount(otherBag, APPLE), "the refused member keeps the apples");
		ctx.Equal(4, LF_InventoryUtils.GetAmount(strangerBag, APPLE), "the refused stranger keeps the apples");
		ctx.EqualStr("#LF-Hideout_PressHoldersOnly", LF_ChainStationComponent.RefusalKey(LF_EChainStation.NOT_HOLDER), "the refusal has the press words");

		// The holder with no upgrade works the press end to end.
		ctx.Equal(LF_EChainStation.OK, station.ServerLoad(member, 1000), "a holder without the processing upgrade loads the press");
		float now = 1000;
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerWork(other, now + 1), "another organization cannot work the loaded press");
		for (int round = 0; round < 8; round++)
		{
			now += 2;
			ctx.Equal(LF_EChainStation.OK, station.ServerWork(member, now), "the holder works the press");
		}

		int juiceBefore = LF_InventoryUtils.GetAmount(bag, JUICE);
		ctx.Equal(LF_EChainStation.OK, station.ServerCollect(member, now + 3), "the holder collects the output");
		ctx.Equal(juiceBefore + 1, LF_InventoryUtils.GetAmount(bag, JUICE), "the holder carries the juice");

		// The same station in a GARAGE hideout: the perk does not match, nobody gets in.
		machine.Configure(SITE_GARAGE, LF_EHideoutPerk.PRESS);
		LF_InventoryUtils.AddAmount(bag, APPLE, 4);
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerLoad(member, now + 10), "the holder is refused a press station in a garage hideout");
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerLoad(other, now + 10), "another organization is refused in the garage hideout");
		ctx.Equal(LF_EChainStation.NOT_HOLDER, station.ServerLoad(stranger, now + 10), "a stranger is refused in the garage hideout");

		LF_ChainSites.ClearHeat(CHAIN_SITE);
		LF_Hideout.Reset();
		LF_OrganizationManager.Reset();
	}
}
