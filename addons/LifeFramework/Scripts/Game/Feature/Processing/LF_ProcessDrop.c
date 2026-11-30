//------------------------------------------------------------------------------------------------
//! Where a machine puts the goods it drops (the sawmill's boards, the smelter's bars): on the side of
//! the machine the operator stands, as far out as the prefab's drop offset reaches. The offset used to be
//! added in world axes, whatever way the machine was turned, and always on one side: the boards landed
//! 2.8 m from a player 1 m east of the woodlot saw and 4.3 m from one 2.5 m east, past the 3 m pickup
//! reach (11-27 dry run 3). The offset is a machine-local point now (rotated by the machine's transform)
//! and the drop swings to the worker's side of the machine.
class LF_ProcessDrop
{
	//! A user closer to the machine than this (horizontally) has no side; the machine-local offset is used.
	// lf-fixed: geometry guard against a zero-length direction, not a gameplay tunable
	static const float NO_SIDE_M = 0.05;

	//! Server: the goods machines dropped this session, so "Pack a crate" (#5397) takes a station's own output and
	//! never a store shelf's stock or a placed prop. Pruned of gone entities when it grows past PRUNE_AT.
	protected static ref set<EntityID> s_Drops;
	// lf-fixed: bookkeeping bound, not a gameplay tunable
	protected static const int PRUNE_AT = 512;

	//------------------------------------------------------------------------------------------------
	//! Server: records \p item as a machine's drop.
	static void Mark(IEntity item)
	{
		if (!item || !Replication.IsServer())
			return;

		if (!s_Drops)
			s_Drops = new set<EntityID>();
		if (s_Drops.Count() >= PRUNE_AT)
			Prune();
		s_Drops.Insert(item.GetID());
	}

	//------------------------------------------------------------------------------------------------
	//! \return Whether \p item is a machine's drop (server only; false on a client).
	static bool IsDrop(IEntity item)
	{
		return item && s_Drops && s_Drops.Contains(item.GetID());
	}

	//------------------------------------------------------------------------------------------------
	protected static void Prune()
	{
		set<EntityID> kept = new set<EntityID>();
		BaseWorld world = GetGame().GetWorld();
		foreach (EntityID id : s_Drops)
		{
			if (world && world.FindEntityByID(id))
				kept.Insert(id);
		}

		s_Drops = kept;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Drops = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The drop point for a machine at \p machineOrigin worked by a user at \p userOrigin: the
	//! horizontal length of \p offset from the machine toward the user, at the offset's height. \p fallback
	//! (the offset in the machine's own frame, in world coordinates) when the offset has no horizontal
	//! length or the user stands on the machine.
	static vector Point(vector machineOrigin, vector userOrigin, vector offset, vector fallback)
	{
		float reach = Math.Sqrt(offset[0] * offset[0] + offset[2] * offset[2]);
		if (reach < NO_SIDE_M)
			return fallback;

		float dx = userOrigin[0] - machineOrigin[0];
		float dz = userOrigin[2] - machineOrigin[2];
		float length = Math.Sqrt(dx * dx + dz * dz);
		if (length < NO_SIDE_M)
			return fallback;

		vector point = machineOrigin;
		point[0] = machineOrigin[0] + dx / length * reach;
		point[1] = machineOrigin[1] + offset[1];
		point[2] = machineOrigin[2] + dz / length * reach;
		return point;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The drop point of \p machine for \p user: the operator-side point, or the machine-local
	//! \p offset turned by the machine's transform when there is no user.
	static vector PointFor(IEntity machine, IEntity user, vector offset)
	{
		if (!machine)
			return offset;

		vector local = machine.CoordToParent(offset);
		if (!user)
			return local;

		return Point(machine.GetOrigin(), user.GetOrigin(), offset, local);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ProcessDrop's statics (LF_StaticReset finds it by reflection).
class LF_ProcessDrop_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ProcessDrop";
	}

	override void Apply()
	{
		LF_ProcessDrop.ResetStatics();
	}
}
