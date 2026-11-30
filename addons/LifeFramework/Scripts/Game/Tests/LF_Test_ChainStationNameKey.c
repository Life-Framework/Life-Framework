// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_HideoutStashBindsDoor,LF_Test_ChainStationNameKey`: RED-OK; with no AdoptEntityName `the unkeyed station takes its entity name as key (expected 'LF_Test_ChainStationNameKey_Rack', got '')`, `the restarted rack is empty (expected -1, got 37)`. Green on --only.
//! persist/chain-station-name-key (#5529): a chain station placed with no m_sStationKey (the drying
//! racks and the still-barn press) is saved under its entity name. A loaded batch rides the real save
//! path ("chainstations" payload), the restarted station is empty, and after the payload is read the
//! batch is back with the same work. A station with its own key keeps it.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ChainStationNameKey : LF_Test
{
	protected static const ResourceName BARREL = "{4C1A9E07B35D8200}Prefabs/Chains/LF_ChainBarrel.et";
	protected static const string NAME = "LF_Test_ChainStationNameKey_Rack";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "persist/chain-station-name-key";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		LF_ChainStationComponent keyed = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_2);
		ctx.NotNull(keyed, "the annex barrel with its own key is registered");
		if (!persistence || !keyed)
			return;

		ctx.False(keyed.AdoptEntityName(keyed.GetOwner()), "a station with its own key keeps it");
		ctx.EqualStr(LF_TestAnnex.CHAINS_BARREL_2, keyed.GetStationKey(), "the keyed barrel's key is unchanged");

		IEntity entity = LF_Utils.SpawnEntityPrefab(BARREL, keyed.GetOwner().GetOrigin() + "0 -25 0");
		ctx.NotNull(entity, "an unkeyed barrel spawns");
		if (!entity)
			return;

		LF_ChainStationComponent station = LF_Component<LF_ChainStationComponent>.Find(entity);
		ctx.NotNull(station, "the barrel carries a chain station");
		if (station)
			RunNamed(ctx, persistence, keyed, entity, station);

		SCR_EntityHelper.DeleteEntityAndChildren(entity);
	}

	//------------------------------------------------------------------------------------------------
	protected void RunNamed(LF_TestContext ctx, LF_PersistenceComponent persistence, LF_ChainStationComponent keyed, IEntity entity, LF_ChainStationComponent station)
	{
		array<ref LF_ChainStationRow> before = LF_ChainStations.ExportAll();

		// As a layer entity: a name and no key, the chain and step from the layer row.
		station.Configure("", keyed.GetSiteId(), keyed.GetChainId(), keyed.GetStepId());
		entity.SetName(NAME);
		if (!RedProof())
			station.AdoptEntityName(entity);

		LF_ChainStations.Register(station);
		ctx.EqualStr(LF_ChainStationComponent.NAME_KEY_PREFIX + NAME, station.GetStationKey(), "the unkeyed station takes name: + its entity name as key");
		ctx.True(LF_ChainStations.Find(LF_ChainStationComponent.NAME_KEY_PREFIX + NAME) == station, "the station is registered under its name");

		LF_ChainStations.ApplyAll(null);
		station.GetProgress().Restore(true, 3, 8);
		ctx.Equal(37, station.GetPercent(), "the rack is loaded and part way");

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(NAME), "the save carries the rack's batch under its name");

		// A restart: the world comes back with empty stations.
		LF_ChainStations.ApplyAll(null);
		ctx.Equal(LF_StationProgress.EMPTY, station.GetPercent(), "the restarted rack is empty");

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		int version;
		loadContext.ReadValue("version", version);
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "chainstations");
		ctx.Equal(3, station.GetProgress().GetWork(), "after the load the rack has the same 3 units of work");
		ctx.Equal(8, station.GetProgress().GetNeeded(), "and the same need");

		LF_ChainStations.ApplyAll(before);
	}
}
