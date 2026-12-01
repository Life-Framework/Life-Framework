// red-proof: 2026-12-01 `test --red LF_Test_MedicQualifyingRank,LF_Test_EveronPharmacyMedicGate` RED-OK everon/pharmacy-medic-gate (18 assertions): with the RedProof() hook leaving the buyer off duty, `an on-duty medic buys the morphine (expected 0, got 3)` and `... the saline` fail (3 is NEEDS_JOB).
//! #5065: the dispensary's morphine and saline sell to a medic clocked in at the clinic duty desk, not to
//! the ambulance service ID (no object on Everon issues it). An off-duty civilian is refused, and the slip
//! names the job (the NEEDS_JOB line), not a licence the player cannot get.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPharmacyMedicGate : LF_Test
{
	protected static const string UID = "everon-pharmacy-medic-gate";
	protected static const string OUTLET = "pharmacy_counter";

	override string GetName()
	{
		return "everon/pharmacy-medic-gate";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_ItemCatalogueConfig catalogue = LF_ItemCatalogueConfig.Get();
		ctx.NotNull(catalogue, "the merged item catalogue loads");
		if (!catalogue)
			return;

		array<ResourceName> lines = {LF_MedicRanks.MORPHINE, LF_MedicRanks.SALINE};
		array<string> names = {"morphine", "saline"};
		LF_PlayerAccount account = LF_TestPoliceKit.Account(UID, false);
		LF_Test_PharmacyBuyer buyer = new LF_Test_PharmacyBuyer();
		buyer.m_Account = account;

		foreach (int i, ResourceName prefab : lines)
		{
			LF_CatalogueItem item;
			LF_OutletOffer offer = LF_ItemCatalogue.OfferFor(catalogue, OUTLET, prefab, item);
			ctx.NotNull(offer, "the dispensary sells the " + names[i]);
			if (!offer)
				continue;

			ctx.EqualStr("", offer.m_sLicence, "the " + names[i] + " offer no longer needs a licence nothing issues");
			ctx.EqualStr("MEDIC", offer.m_sJob, "the " + names[i] + " offer is for the medic job");

			string missing;
			ctx.Equal(LF_EOutletGate.NEEDS_JOB, LF_ItemCatalogue.Check(offer, buyer, missing), "an off-duty civilian is refused the " + names[i]);
			ctx.EqualStr(LF_ItemCatalogue.JobNameKey("MEDIC"), missing, "the slip names the medic job for the " + names[i]);
			ctx.Equal(LF_EShopRefusal.NEEDS_JOB, LF_ItemCatalogue.RefusalOf(LF_EOutletGate.NEEDS_JOB), "the till reads the job refusal");
		}

		// Clocked in at the clinic desk is the qualification, at any rank.
		if (!RedProof())
		{
			account.SetFaction(LF_Faction.MEDIC);
			account.SetOnDuty(true);
		}

		foreach (int j, ResourceName line : lines)
		{
			LF_CatalogueItem entry;
			LF_OutletOffer open = LF_ItemCatalogue.OfferFor(catalogue, OUTLET, line, entry);
			if (!open)
				continue;

			string reason;
			ctx.Equal(LF_EOutletGate.OPEN, LF_ItemCatalogue.Check(open, buyer, reason), "an on-duty medic buys the " + names[j]);
		}

		account.SetOnDuty(false);
		LF_CatalogueItem last;
		LF_OutletOffer closed = LF_ItemCatalogue.OfferFor(catalogue, OUTLET, LF_MedicRanks.MORPHINE, last);
		string again;
		if (closed)
			ctx.Equal(LF_EOutletGate.NEEDS_JOB, LF_ItemCatalogue.Check(closed, buyer, again), "a medic who clocked out is refused again");

		account.SetFaction(LF_Faction.CIVILIAN);
		LF_TestPoliceKit.Release(UID);
	}
}
