// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveBoxRestock`: RED PROOF OK with the restock ticks skipped and the taken box held again ("a box taken in a run is back in the world save, so a restart keeps it", "the new run day lays the opened box and the taken one again (expected 2, got 0)", "slot 2 has a new box on the rack", "the restock locks the depot again, so a fresh rack is not open to anyone with no run"). Green with `--only`. The two world save record checks were red on the config before its fix (2026-12-01 `--only`: the record used the LF_QuantityComponent config and held no "day"), green after.
//! The reserve vault restocks at the start of each run day (#5712 split of RV-16): one run a real UTC day, so a run
//! that took every box no longer leaves the vault empty until a restart. On a new day with no run live, a slot whose
//! box was opened or taken in a run lays a fresh one; a slot whose box is still on the rack lays none; nothing
//! happens while a run is live or twice on one day. A box taken in a run goes back into the world save (it is the
//! crew's money now), and a freshly laid box is held out of it.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ReserveBoxRestock : LF_Test
{
	static const ResourceName SLOT = "{4E20578608E8F0CC}Prefabs/Items/Haul/LF_ReserveCashBoxSlot.et";
	static const int DAY_1 = 20261201;
	static const int DAY_2 = 20261202;
	static const int DAY_3 = 20261203;
	static const int CLOCK = 1800000000;
	static const string DOOR = "reserve-box-restock-test-door";

	protected static const vector SPOT = "190 0 130";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-box-restock";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ReserveCashBoxSlotComponent Marker(int slot, vector at)
	{
		IEntity marker = LF_Utils.SpawnEntityPrefab(SLOT, at);
		LF_ReserveCashBoxSlotComponent component = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
		if (component)
			component.SetSlotForTests(slot);

		return component;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int liveNow = LF_BigJobLock.Now();
		array<ref LF_BigJobCooldownRow> liveLocks = LF_BigJobLock.ExportAll(liveNow);
		int liveStockDay = LF_ReserveCashBoxStock.StockDay();

		LF_ReserveJobConfig config = LF_ReserveJobConfig.Defaults();
		config.m_iBoxCount = 2;
		LF_ReserveJobSettings.SetConfigForTests(config);
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(CLOCK);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetDayForTests(DAY_1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));

		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		vector at = Vector(SPOT[0], y + 0.5, SPOT[2]);
		LF_ReserveCashBoxSlotComponent first = Marker(1, at);
		LF_ReserveCashBoxSlotComponent second = Marker(2, at + "3 0 0");
		LF_ReserveCashBoxSlotComponent third = Marker(3, at + "6 0 0");
		ctx.True(first && second && third, "fixture: the three slot markers spawn");
		array<IEntity> spawned = {};
		if (first && second && third)
			RunRestock(ctx, first, second, third, spawned);

		foreach (IEntity entity : spawned)
		{
			if (entity && !entity.IsDeleted())
				SCR_EntityHelper.DeleteEntityAndChildren(entity);
		}

		array<LF_ReserveCashBoxSlotComponent> slots = {first, second, third};
		foreach (LF_ReserveCashBoxSlotComponent slot : slots)
		{
			if (!slot)
				continue;

			IEntity box = slot.GetBox();
			if (box && !box.IsDeleted())
				SCR_EntityHelper.DeleteEntityAndChildren(box);

			SCR_EntityHelper.DeleteEntityAndChildren(slot.GetOwner());
		}

		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.ApplyAll(liveLocks, liveNow);
		LF_ReserveJobSettings.SetConfigForTests(null);
		LF_ReserveCashBoxStock.SetStockDayForTests(liveStockDay);
	}

	//------------------------------------------------------------------------------------------------
	//! What the engine's world save writes for \p entity now ("" when it writes nothing).
	protected static string SavedRecord(IEntity entity)
	{
		PersistenceSystem system = PersistenceSystem.GetInstance();
		if (!system || !entity || !system.IsTracked(entity))
			return string.Empty;

		JsonSaveContext save = new JsonSaveContext(false);
		if (system.Serialize(entity, save) != ESerializeResult.OK)
			return string.Empty;

		return save.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunRestock(LF_TestContext ctx, LF_ReserveCashBoxSlotComponent first, LF_ReserveCashBoxSlotComponent second, LF_ReserveCashBoxSlotComponent third, notnull array<IEntity> spawned)
	{
		IEntity box1 = first.Fill();
		IEntity box2 = second.Fill();
		ctx.NotNull(box1, "slot 1 lays its box at the boot");
		ctx.NotNull(box2, "slot 2 lays its box at the boot");
		ctx.True(third.Fill() == null, "slot 3 of a 2-box vault stays empty");
		if (!box1 || !box2)
			return;

		spawned.Insert(box2);
		LF_ReserveCashBoxStock.SetStockDayForTests(DAY_1);
		ctx.Equal(0, LF_ReserveCashBoxStock.Restock(DAY_1, false), "the day the rack was stocked lays nothing more");

		// A run on day 1 takes box 2 off the rack: it is the crew's money and goes back into the world save.
		int now = LF_BigJobLock.Now();
		string code;
		ctx.True(LF_ReserveJob.TryStart("restock-holder", "restock-gang", LF_ReserveJob.MinCrew(), LF_ReserveJob.MinPoliceWeight(), now, code), "the run starts: " + code);
		LF_ReserveCashBoxComponent taken = LF_ReserveCashBox.BoxOf(box2);
		ctx.NotNull(taken, "the laid box is a reserve cash box");
		ctx.False(LF_WorldSaveHold.IsSaved(box2), "a box on the rack is out of the world save");
		if (taken)
		{
			taken.SetHome(box2.GetOrigin());
			taken.StampRun();
			// RedProof(): the box is held again, as before the release (`--red`).
			if (RedProof())
				LF_WorldSaveHold.Hold(box2);
		}

		ctx.Equal(DAY_1, LF_ReserveCashBox.RunOf(box2), "the box is tied to the day 1 run");
		ctx.True(LF_WorldSaveHold.IsSaved(box2), "a box taken in a run is back in the world save, so a restart keeps it");
		ctx.False(LF_WorldSaveHold.IsHeld(box2), "a box taken in a run is no longer held before each save");
		string record = SavedRecord(box2);
		LF_Debug.Info(LF_ReserveJob.FEATURE, "test: the released box's world save record: " + record);
		ctx.True(record.Contains(DAY_1.ToString()), "the released box's world save record carries its run, so a restart that cuts the run takes it back");
		IEntity plain = LF_Utils.SpawnEntityPrefab(LF_ReserveSavePayload.CASH_BOX_PREFAB, box2.GetOrigin() + "0 0 3");
		spawned.Insert(plain);
		LF_ReserveCashBoxComponent plainBox = LF_ReserveCashBox.BoxOf(plain);
		if (plainBox)
			plainBox.RestoreRunDay(DAY_1);

		string plainRecord = SavedRecord(plain);
		LF_Debug.Info(LF_ReserveJob.FEATURE, "test: a plain box's world save record: " + plainRecord);
		ctx.True(plainRecord.Contains(DAY_1.ToString()), "a box spawned plainly saves its run");
		box2.SetOrigin(box2.GetOrigin() + "0 0 20");

		// Box 1 is opened (deleted) during the run.
		SCR_EntityHelper.DeleteEntityAndChildren(box1);

		// Midnight passes with the run still live: the vault stays as it is.
		LF_ReserveJob.SetDayForTests(DAY_2);
		if (!RedProof())
			ctx.Equal(0, LF_ReserveCashBoxStock.Tick(), "no restock while a run is live");

		ctx.Equal(DAY_1, LF_ReserveCashBoxStock.StockDay(), "the stock day waits for the run to end");

		ctx.True(LF_ReserveJob.End(LF_EReserveOutcome.ESCAPED, LF_BigJobLock.Now()), "the run ends");
		// The run blew the depot door; it is still open when the new day comes.
		LF_Breach.Configure(DOOR, 0, "");
		LF_Breach.Apply(LF_BreachRecord.Create(DOOR, true));
		LF_ReserveVault.RegisterDoor(DOOR);
		ctx.True(LF_Breach.IsOpen(DOOR), "fixture: the depot door a run blew is open");
		int laid = 0;
		if (!RedProof())
			laid = LF_ReserveCashBoxStock.Tick();

		ctx.False(LF_Breach.IsOpen(DOOR), "the restock locks the depot again, so a fresh rack is not open to anyone with no run");
		LF_ReserveVault.ForgetForTests(DOOR);
		LF_Breach.Reset(DOOR);

		ctx.Equal(2, laid, "the new run day lays the opened box and the taken one again");
		ctx.Equal(DAY_2, LF_ReserveCashBoxStock.StockDay(), "the rack is stocked for day 2");
		IEntity fresh1 = first.GetBox();
		IEntity fresh2 = second.GetBox();
		ctx.True(fresh1 && first.OnRack(fresh1), "slot 1 has a box on the rack again");
		ctx.True(fresh2 && fresh2 != box2 && second.OnRack(fresh2), "slot 2 has a new box on the rack");
		ctx.True(third.GetBox() == null, "slot 3 stays empty");
		ctx.True(!box2.IsDeleted() && LF_ReserveCashBox.RunOf(box2) == DAY_1, "the box the crew took stays theirs");
		if (fresh1)
			ctx.False(LF_WorldSaveHold.IsSaved(fresh1), "a restocked box is out of the world save");

		ctx.Equal(0, LF_ReserveCashBoxStock.Tick(), "a second tick on the same day lays nothing");

		// Day 3 with both boxes still on the rack: no second box is laid beside one.
		ctx.Equal(0, LF_ReserveCashBoxStock.Restock(DAY_3, false), "a box still on its rack is not laid twice");
		ctx.True(first.GetBox() == fresh1 && second.GetBox() == fresh2, "the boxes on the rack stay the same");
		ctx.Equal(DAY_3, LF_ReserveCashBoxStock.StockDay(), "the rack is stocked for day 3");
	}
}
