//! Where an aging station's batch comes from (#5726 follow-up). A barrel or a seasoning stack takes a batch bigger than
//! one player carries (64 bottles, 200 planks), so its load counts more than the worker's pockets:
//!   1. the worker's own inventory, a goods crate or chain sack they hold or carry on the shoulder counted as its pieces;
//!   2. then one vehicle backed up to the station (LF_FeedFromVehicle: its box within 3 m), loose pieces and the
//!      crates in its trunk alike. A locked vehicle gives nothing, whoever owns it, as at the feed from the truck.
//! The worker's share comes first; the vehicle tops up the rest. Every input leaves both together or none does. Crates
//! open where they sit (LF_HaulSack.OpenFor) before the pieces go, so a part-used crate leaves its rest loose in the same
//! storage and nothing is ever dropped or duplicated. Only aging steps (LF_ChainStepDef.IsAging) look past the pockets:
//! a still or a press loads as it always has. The server decides; the client check only shapes the offer.
class LF_ChainLoad
{
	//------------------------------------------------------------------------------------------------
	//! Pure: splits each input's amount between the worker (\p own, taken first) and the vehicle (\p trunk).
	//! \return False when the two together fall short of any input; the out arrays are then incomplete.
	static bool Split(array<int> own, array<int> trunk, array<ref LF_ProcessingInput> inputs, notnull array<int> fromOwn, notnull array<int> fromTrunk)
	{
		fromOwn.Clear();
		fromTrunk.Clear();
		if (!inputs || inputs.IsEmpty())
			return false;

		for (int i = 0; i < inputs.Count(); i++)
		{
			LF_ProcessingInput input = inputs[i];
			if (!input || input.m_iInputAmount < 1)
				return false;

			int mine = 0;
			if (own && i < own.Count())
				mine = LF_Utils.MaxInt(0, own[i]);
			int theirs = 0;
			if (trunk && i < trunk.Count())
				theirs = LF_Utils.MaxInt(0, trunk[i]);

			int take = LF_Utils.MinInt(mine, input.m_iInputAmount);
			int rest = input.m_iInputAmount - take;
			if (rest > theirs)
				return false;

			fromOwn.Insert(take);
			fromTrunk.Insert(rest);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Fresh input rows with \p amounts, leaving out the rows of 0; the catalog rows are never changed.
	static array<ref LF_ProcessingInput> WithAmounts(array<ref LF_ProcessingInput> inputs, array<int> amounts)
	{
		array<ref LF_ProcessingInput> rows = new array<ref LF_ProcessingInput>();
		if (!inputs || !amounts)
			return rows;

		for (int i = 0; i < inputs.Count() && i < amounts.Count(); i++)
		{
			if (!inputs[i] || amounts[i] < 1)
				continue;

			LF_ProcessingInput row = new LF_ProcessingInput();
			row.m_InputPrefab = inputs[i].m_InputPrefab;
			row.m_iInputAmount = amounts[i];
			rows.Insert(row);
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<int> Amounts(array<ref LF_ProcessingInput> inputs)
	{
		array<int> amounts = {};
		foreach (LF_ProcessingInput input : inputs)
		{
			if (input)
				amounts.Insert(input.m_iInputAmount);
			else
				amounts.Insert(0);
		}

		return amounts;
	}

	//------------------------------------------------------------------------------------------------
	//! \return "3/7" style text of \p counts for a log line (few inputs, so short).
	protected static string Counts(array<int> counts)
	{
		string text;
		foreach (int i, int count : counts)
		{
			if (i > 0)
				text += "/";
			text += count.ToString();
		}

		if (text.IsEmpty())
			return "0";

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The worker's storage manager (pockets, packs and, through LF_HaulSack.SacksIn, the shoulder), or null.
	static InventoryStorageManagerComponent OwnStorage(IEntity user)
	{
		if (!user)
			return null;

		return LF_Component<InventoryStorageManagerComponent>.Find(user);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The vehicle backed up to \p station that may top the batch up, or null (none in reach).
	static IEntity VehicleAt(IEntity station)
	{
		return LF_FeedFromVehicle.FindVehicle(station);
	}

	//------------------------------------------------------------------------------------------------
	//! Client and server: true when the worker, with a backed-up vehicle when \p useVehicle, covers \p inputs. A locked
	//! vehicle counts only when \p countLocked (the offer asks so to say "locked" rather than "missing").
	static bool Covers(IEntity station, IEntity user, array<ref LF_ProcessingInput> inputs, bool useVehicle, bool countLocked = false)
	{
		array<int> own = LF_ProcessAction.HeldAmounts(OwnStorage(user), inputs);
		array<int> trunk = {};
		if (useVehicle)
		{
			IEntity vehicle = VehicleAt(station);
			if (vehicle && (countLocked || !LF_FeedFromVehicle.IsLocked(vehicle)))
				trunk = LF_ProcessAction.HeldAmounts(LF_FeedFromVehicle.StorageOf(vehicle), inputs);
		}

		array<int> fromOwn = {};
		array<int> fromTrunk = {};
		return Split(own, trunk, inputs, fromOwn, fromTrunk);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The loose pieces of each input in \p manager (crates not counted), in the order of \p inputs.
	protected static array<int> LooseAmounts(InventoryStorageManagerComponent manager, array<ref LF_ProcessingInput> inputs)
	{
		array<int> loose = {};
		foreach (LF_ProcessingInput input : inputs)
		{
			if (input && manager)
				loose.Insert(LF_InventoryUtils.GetAmount(manager, input.m_InputPrefab));
			else
				loose.Insert(0);
		}

		return loose;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: takes \p inputs for a batch at \p station, from the worker first and, when \p useVehicle, a backed-up
	//! vehicle for the rest. All or none. The worker's crates open first and the split is made again on what actually
	//! opened, so a crate with no room in the pockets leaves its share to the vehicle; the vehicle's crates open only
	//! after the worker's share is taken. \return OK, MISSING_INPUTS, or VEHICLE_LOCKED when the batch needs a locked
	//! vehicle. \p fromVehicle is the pieces the vehicle gave.
	static LF_EChainStation ServerTake(IEntity station, IEntity user, array<ref LF_ProcessingInput> inputs, bool useVehicle, out string source, out int fromVehicle)
	{
		source = "inventory";
		fromVehicle = 0;
		InventoryStorageManagerComponent own = OwnStorage(user);
		if (!own || !inputs)
			return LF_EChainStation.MISSING_INPUTS;

		IEntity vehicle;
		InventoryStorageManagerComponent trunk;
		array<int> trunkHeld = {};
		if (useVehicle)
		{
			vehicle = VehicleAt(station);
			trunk = LF_FeedFromVehicle.StorageOf(vehicle);
			if (trunk)
				trunkHeld = LF_ProcessAction.HeldAmounts(trunk, inputs);
		}

		array<int> ownHeld = LF_ProcessAction.HeldAmounts(own, inputs);
		array<int> fromOwn = {};
		array<int> fromTrunk = {};
		if (!Split(ownHeld, trunkHeld, inputs, fromOwn, fromTrunk))
		{
			string trunkText = "no vehicle is backed up";
			if (trunk)
				trunkText = "the vehicle holds " + Counts(trunkHeld);
			LF_Debug.Info(LF_ChainSites.FEATURE, string.Format("load refused: short of the batch of %1, the worker holds %2 and %3", Counts(Amounts(inputs)), Counts(ownHeld), trunkText));
			return LF_EChainStation.MISSING_INPUTS;
		}

		// The worker's crates and sacks open into the pockets; one that does not fit stays closed and says so. The split
		// is made again on the loose pieces, so what did not open falls to the vehicle.
		LF_ProcessAction.OpenSacksFor(own, WithAmounts(inputs, fromOwn), user);
		ownHeld = LooseAmounts(own, inputs);
		if (!Split(ownHeld, trunkHeld, inputs, fromOwn, fromTrunk))
		{
			LF_Debug.Info(LF_ChainSites.FEATURE, string.Format("load refused: a carried crate did not open (no room), the worker holds %1 loose of %2", Counts(ownHeld), Counts(Amounts(inputs))));
			return LF_EChainStation.MISSING_INPUTS;
		}

		array<ref LF_ProcessingInput> ownRows = WithAmounts(inputs, fromOwn);
		array<ref LF_ProcessingInput> trunkRows = WithAmounts(inputs, fromTrunk);
		// The take removes items directly, so the storage lock gate never runs: this is the lock check.
		if (!trunkRows.IsEmpty() && (!trunk || LF_FeedFromVehicle.IsLocked(vehicle)))
		{
			LF_Debug.Info(LF_ChainSites.FEATURE, string.Format("load refused: the vehicle at the station is locked (%1)", LF_Utils.GetPrefabName(vehicle)));
			return LF_EChainStation.VEHICLE_LOCKED;
		}

		if (!LF_ProcessAction.TryConsumeInputs(own, ownRows))
			return LF_EChainStation.MISSING_INPUTS;

		if (trunkRows.IsEmpty())
			return LF_EChainStation.OK;

		// The vehicle's crates open only now, so a refused load never opens a crate in someone's trunk.
		LF_ProcessAction.OpenSacksFor(trunk, trunkRows, user);
		if (!LF_ProcessAction.TryConsumeInputs(trunk, trunkRows))
		{
			LF_ProcessAction.RestoreInputs(own, ownRows);
			LF_Debug.Warn(LF_ChainSites.FEATURE, "load refused: the vehicle came up short after the worker's share went; it is back with the worker");
			return LF_EChainStation.MISSING_INPUTS;
		}

		foreach (int amount : fromTrunk)
			fromVehicle += amount;

		source = "inventory and vehicle";
		if (ownRows.IsEmpty())
			source = "vehicle";

		return LF_EChainStation.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: hands a finished aging batch out. A batch is a vehicle load, so it goes into the unlocked vehicle backed up
	//! to \p station first, then the worker, and what still does not fit is dropped as carried bundles at the station
	//! (LF_FeedFromVehicle.DeliverOutputs: on a short delivery every piece given is taken back). \return True when every
	//! output was delivered; \p intoVehicle is true when a vehicle took part.
	static bool ServerDeliver(IEntity station, IEntity user, array<ref LF_ProcessingOutput> outputs, out bool intoVehicle)
	{
		intoVehicle = false;
		InventoryStorageManagerComponent trunk;
		IEntity vehicle = VehicleAt(station);
		if (vehicle && !LF_FeedFromVehicle.IsLocked(vehicle))
			trunk = LF_FeedFromVehicle.StorageOf(vehicle);

		intoVehicle = trunk != null;
		return LF_FeedFromVehicle.DeliverOutputs(trunk, user, station, outputs, false, vector.Zero, vector.Zero);
	}
}
