// red-proof: 2026-11-29 `test --no-build --red LF_Test_EveronDryingRack` RED-OK everon/drying-rack (fails with the hook on, 14 assertions): the `RedProof()` hook spawns an apple where the rack goes, so `the rack carries a chain station` and `the rack has an RplComponent` fail; with the real rack it is green.
//! #5263 (0.4.0 SO-8): the leaf chain's three plant stages, the dried leaf bundle and the drying rack. Each
//! stage and the dried leaf spawn with a mesh; the dried leaf carries the tobacco contraband marker; the rack
//! carries a chain station for the tobacco "dry" step and an RplComponent. Deletes what it spawns.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronDryingRack : LF_Test
{
	static const ResourceName STAGE1 = "{7E31A0B94C52D8F6}Prefabs/Vegetation/Crops/LF_TobaccoLeaf_Stage1.et";
	static const ResourceName STAGE2 = "{3B90C7E1A4D2685F}Prefabs/Vegetation/Crops/LF_TobaccoLeaf_Stage2.et";
	static const ResourceName STAGE3 = "{D4A86F23B1097C5E}Prefabs/Vegetation/Crops/LF_TobaccoLeaf_Stage3.et";
	static const ResourceName DRIED = "{9A2D7F4E1B65C380}Prefabs/Items/Contraband/LF_TobaccoLeafDried.et";
	static const ResourceName RACK = "{58C1E9A07D3B4F26}Prefabs/Chains/LF_DryingRack.et";
	static const ResourceName APPLE = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/drying-rack";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnChecked(LF_TestContext ctx, ResourceName prefab, string label)
	{
		IEntity entity = LF_Utils.SpawnEntityPrefab(prefab, "0 0 0");
		ctx.True(entity != null, label + " spawns");
		return entity;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckMesh(LF_TestContext ctx, IEntity entity, string label)
	{
		if (!entity)
			return;

		ctx.True(entity.GetVObject() != null, label + " has a mesh");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ResourceName> stages = {STAGE1, STAGE2, STAGE3};
		foreach (int i, ResourceName stage : stages)
		{
			IEntity plant = SpawnChecked(ctx, stage, string.Format("leaf stage %1", i + 1));
			CheckMesh(ctx, plant, string.Format("leaf stage %1", i + 1));
			LF_TestCharacterFixture.Delete(plant);
		}

		IEntity dried = SpawnChecked(ctx, DRIED, "the dried leaf");
		CheckMesh(ctx, dried, "the dried leaf");
		ctx.Equal(LF_EVehicleSearchGoodsClass.TOBACCO, LF_VehicleSearchGoods.ClassOf(dried), "the dried leaf is tobacco contraband without any registration");
		LF_TestCharacterFixture.Delete(dried);

		ResourceName rackPrefab = RACK;
		if (RedProof())
			rackPrefab = APPLE;

		IEntity rack = SpawnChecked(ctx, rackPrefab, "the drying rack");
		CheckMesh(ctx, rack, "the drying rack");
		if (rack)
		{
			LF_ChainStationComponent station = LF_ChainStationComponent.Cast(rack.FindComponent(LF_ChainStationComponent));
			ctx.True(station != null, "the rack carries a chain station");
			if (station)
			{
				ctx.EqualStr("tobacco", station.GetChainId(), "the rack runs the tobacco chain");
				ctx.EqualStr("dry", station.GetStepId(), "the rack runs the dry step");
			}

			ctx.True(rack.FindComponent(RplComponent) != null, "the rack has an RplComponent");
			LF_TestCharacterFixture.Delete(rack);
		}
	}
}
