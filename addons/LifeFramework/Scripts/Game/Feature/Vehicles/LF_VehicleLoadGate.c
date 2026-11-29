//------------------------------------------------------------------------------------------------
//! The trunk's own limit for chain goods (#5392). A player can drag an ore sack, a coal sack or a crate into a
//! vehicle's storage on the inventory screen as well as press "Load into the trunk" (LF_VehicleLoad). Every
//! move asks the target storage CanStoreItem on the server that performs it, so the trunk refuses a chain
//! good once it holds its rung's native sacks on the capacity ladder (LF_VehicleLoad.Decide), whatever path
//! the move took. The server's own inserts (the garage putting saved cargo back, LF_ServerInsertScope) pass,
//! and a sack moved inside the same vehicle is not counted twice.
//------------------------------------------------------------------------------------------------
class LF_VehicleLoadGate
{
	//! The last refusal logged ("<vehicle>:<used>"), so a sack held over a full trunk logs once, not every query.
	protected static string s_sLastLogged;

	//------------------------------------------------------------------------------------------------
	//! \return The vehicle whose own storage \p storage is, or null. A storage on an item (a pack lying in the
	//! trunk, a body's pack in a seat) is not the trunk: a chain good never goes into a pack. The climb also stops
	//! at a living character: what an occupant carries is theirs.
	static IEntity VehicleOf(BaseInventoryStorageComponent storage)
	{
		if (!SCR_UniversalInventoryStorageComponent.Cast(storage))
			return null;

		IEntity entity = storage.GetOwner();
		while (entity)
		{
			// A vehicle carries an InventoryItemComponent of its own, so it is matched first.
			if (entity.IsInherited(Vehicle))
				return entity;

			if (LF_VehicleStorageLockGate.IsLiveCharacter(entity) || entity.FindComponent(InventoryItemComponent))
				return null;

			entity = entity.GetParent();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when \p item is a chain good and \p target is a vehicle's own storage (the one the ladder guards).
	static bool IsTrunkFor(IEntity item, BaseInventoryStorageComponent target)
	{
		return LF_VehicleLoad.IsChainGood(item) && VehicleOf(target) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when \p item already rides in \p vehicle's storage (a move between its own slots). A sack
	//! in a seated passenger's hands is the passenger's, not the trunk's.
	static bool IsInside(IEntity item, IEntity vehicle)
	{
		IEntity entity = item.GetParent();
		while (entity)
		{
			if (LF_VehicleStorageLockGate.IsLiveCharacter(entity))
				return false;

			if (entity == vehicle)
				return true;

			entity = entity.GetParent();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when \p storage must refuse \p item: a chain good into a trunk with no room left on the ladder.
	static bool Refuses(BaseInventoryStorageComponent storage, IEntity item)
	{
		if (!LF_VehicleLoad.IsChainGood(item))
			return false;

		IEntity vehicle = VehicleOf(storage);
		if (!vehicle || IsInside(item, vehicle) || LF_ServerInsertScope.IsOpenFor(item))
			return false;

		int capacity = LF_VehicleLoad.Capacity(vehicle, true);
		int used = LF_VehicleLoad.Used(vehicle);
		LF_EVehicleLoadRefusal refusal = LF_VehicleLoad.Decide(true, true, true, true, false, capacity, used);
		if (refusal == LF_EVehicleLoadRefusal.NONE)
			return false;

		// The client copy refuses too, so its screen matches; the log line is written where the move is refused,
		// once per vehicle and fill (the inventory screen asks again on every hover).
		string logged = string.Format("%1:%2", LF_NetworkUtils.GetRplId(vehicle), used);
		if (Replication.IsServer() && logged != s_sLastLogged)
		{
			s_sLastLogged = logged;
			LF_Debug.Warn(LF_VehicleLoad.FEATURE, "store refused: " + LF_VehicleLoad.RefusalText(refusal, vehicle));
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_sLastLogged = "";
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_VehicleLoadGate's statics (LF_StaticReset finds it by reflection).
class LF_VehicleLoadGate_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_VehicleLoadGate";
	}

	override void Apply()
	{
		LF_VehicleLoadGate.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_UniversalInventoryStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!super.CanStoreItem(item, slotID))
			return false;

		return !LF_VehicleLoadGate.Refuses(this, item);
	}
}
