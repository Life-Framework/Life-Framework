// red-proof: observed with `tools\cli test --no-build --red LF_Test_NewspaperShops` (RedProof skips Gather and the
// edition build: no shop row and no "Shops open to newcomers" story, so the assertions fail). On main (before #5368)
// the first edition had no shops story and a shop was not in LF_Places at all.

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_NewspaperShops : LF_Test
{
	static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week
	static const ResourceName CHANDLER = "{B4D3E8205A917C6F}Prefabs/Props/Commercial/LF_Chandler.et";
	static const ResourceName GUN_COUNTER = "{F7EEC900E44C3CCA}Prefabs/Props/Commercial/LF_GunCounter.et";
	static const ResourceName FENCE_STALL = "{4855AC571C89CA6D}Prefabs/Props/Commercial/LF_FenceStall.et";

	override string GetName()
	{
		return "newspaper/shops";
	}

	override void Run(LF_TestContext ctx)
	{
		RunPure(ctx);
		RunWorld(ctx);
	}

	//------------------------------------------------------------------------------------------------
	//! The body: deduplicated, sorted by name, capped, a shop with no name left off, a line with and without a town.
	protected void RunPure(LF_TestContext ctx)
	{
		array<ref LF_NewspaperShopRow> rows = {};
		rows.Insert(LF_NewspaperShopRow.Make("Zed Goods", "Town"));
		rows.Insert(LF_NewspaperShopRow.Make("Bakery", "Town"));
		rows.Insert(LF_NewspaperShopRow.Make("Bakery", "Town"));
		rows.Insert(LF_NewspaperShopRow.Make("", "Town"));
		rows.Insert(LF_NewspaperShopRow.Make("Cafe", ""));

		string expected = LF_Terms.Text(LF_NewspaperEditionShops.KEY_LINE, "Town", "Bakery") + "|" + LF_Terms.Text(LF_NewspaperEditionShops.KEY_LINE_NO_TOWN, "", "Cafe");
		ctx.EqualStr(expected, LF_NewspaperEditionShops.Body(rows, 2), "two lines, sorted, no duplicate, no nameless shop, a town-less line");
		ctx.True(LF_NewspaperEditionShops.Body(rows, 5).Contains("Zed Goods"), "a higher cap prints the last shop");
		ctx.True(LF_NewspaperEditionShops.Body(new array<ref LF_NewspaperShopRow>(), 5).IsEmpty(), "no shop prints nothing");

		LF_OutletOffer open = new LF_OutletOffer();
		ctx.True(LF_NewspaperEditionShops.OfferOpen(open), "an offer with no gate is open to a newcomer");

		LF_OutletOffer licensed = new LF_OutletOffer();
		licensed.m_sLicence = "FIREARM_PERMIT";
		ctx.True(!LF_NewspaperEditionShops.OfferOpen(licensed), "a licensed offer is not");

		LF_OutletOffer job = new LF_OutletOffer();
		job.m_sJob = "POLICE";
		job.m_iMinRank = 1;
		ctx.True(!LF_NewspaperEditionShops.OfferOpen(job), "a job or rank gated offer is not");

		LF_OutletOffer right = new LF_OutletOffer();
		right.m_sOrgRight = "WITHDRAW";
		ctx.True(!LF_NewspaperEditionShops.OfferOpen(right), "an organization-right gated offer is not");
	}

	//------------------------------------------------------------------------------------------------
	//! Spawned shops register as places; the open one is listed and printed, the licensed counter and the fence are not.
	protected void RunWorld(LF_TestContext ctx)
	{
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperBackIssues.ResetStatics();
		LF_Newspaper.ResetStatics();
		LF_NewspaperEdition.SetClock(NOW);

		IEntity anchor = LF_Places.Find(LF_Bank.PLACE_KIND, LF_TestAnnex.BANK_VAULT);
		ctx.NotNull(anchor, "the annex vault is placed, to spawn the shops near");
		if (!anchor)
			return;

		vector at = anchor.GetOrigin() + "0 -40 0";
		IEntity chandler = LF_Utils.SpawnEntityPrefab(CHANDLER, at, "0 0 0", false);
		IEntity guns = LF_Utils.SpawnEntityPrefab(GUN_COUNTER, at + "6 0 0", "0 0 0", false);
		IEntity fence = LF_Utils.SpawnEntityPrefab(FENCE_STALL, at + "12 0 0", "0 0 0", false);
		ctx.True(chandler && guns && fence, "the three shops spawn");
		if (!chandler || !guns || !fence)
		{
			Cleanup(chandler, guns, fence);
			return;
		}

		LF_ShopComponent chandlerShop = LF_ShopComponent.Cast(chandler.FindComponent(LF_ShopComponent));
		LF_ShopComponent gunShop = LF_ShopComponent.Cast(guns.FindComponent(LF_ShopComponent));
		LF_ShopComponent fenceShop = LF_ShopComponent.Cast(fence.FindComponent(LF_ShopComponent));
		ctx.True(chandlerShop && gunShop && fenceShop, "each carries a shop component");
		if (!chandlerShop || !gunShop || !fenceShop)
		{
			Cleanup(chandler, guns, fence);
			return;
		}

		array<IEntity> places = {};
		LF_Places.FindAll(LF_NewspaperEditionShops.PLACE_KIND, places);
		ctx.True(places.Find(chandler) >= 0 && places.Find(guns) >= 0 && places.Find(fence) >= 0, "every shop is a place LF_Places finds");

		ctx.True(chandlerShop.IsOpenToNewcomer(), "the chandler sells to a newcomer");
		ctx.True(!gunShop.IsOpenToNewcomer(), "the gun counter sells only behind a license");
		ctx.True(!fenceShop.IsOpenToNewcomer(), "the fence is not open to a newcomer");

		array<ref LF_NewspaperShopRow> rows = {};
		if (!RedProof())
			LF_NewspaperEditionShops.Gather(rows);

		string chandlerName = LF_Terms.Text(chandlerShop.GetShopName());
		string gunName = LF_Terms.Text(gunShop.GetShopName());
		bool listsChandler;
		bool listsGuns;
		foreach (LF_NewspaperShopRow row : rows)
		{
			if (row.m_sName == chandlerName)
				listsChandler = true;
			if (row.m_sName == gunName)
				listsGuns = true;
		}

		ctx.True(listsChandler, "the open shop is listed by its name");
		ctx.True(!listsGuns, "the licensed counter is not listed");

		LF_NewspaperIssue issue;
		if (!RedProof())
			issue = LF_NewspaperEdition.BuildFirstEdition(LF_NewspaperEdition.WeekOf(NOW));

		bool story;
		if (issue)
		{
			foreach (LF_NewspaperStory page : issue.m_aStories)
			{
				if (page.m_sHeadline == LF_NewspaperEditionShops.KEY_HEADLINE && !page.m_sBody.IsEmpty())
					story = true;
			}
		}

		ctx.True(story, "the first edition prints the shops story");

		Cleanup(chandler, guns, fence);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup(IEntity a, IEntity b, IEntity c)
	{
		SCR_EntityHelper.DeleteEntityAndChildren(a);
		SCR_EntityHelper.DeleteEntityAndChildren(b);
		SCR_EntityHelper.DeleteEntityAndChildren(c);
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperBackIssues.ResetStatics();
		LF_Newspaper.ResetStatics();
	}
}
