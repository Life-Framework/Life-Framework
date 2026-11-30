// LF_NewspaperEditionShops.c: the "shops open to newcomers" story of the Courier's first edition (#5368).
//
// The shops come from LF_Places: every LF_ShopComponent registers its entity under PLACE_KIND, so the
// edition finds a shop by component, never by an entity, layer or place name. A shop is open to a
// newcomer when a fresh player can buy something there: not a fence, not a back room, and at least one
// line with no license, job, rank or organization-right gate. The name printed is the shop's own name
// (a key the pack translates) and the nearest settlement the map names; the core holds neither.

//------------------------------------------------------------------------------------------------
//! One printed shop: its name and its town, both already read as text. Plain values only.
class LF_NewspaperShopRow
{
	string m_sName;
	//! The nearest settlement, or empty in open country.
	string m_sTown;

	//------------------------------------------------------------------------------------------------
	static LF_NewspaperShopRow Make(string name, string town)
	{
		LF_NewspaperShopRow row = new LF_NewspaperShopRow();
		row.m_sName = name;
		row.m_sTown = town;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
class LF_NewspaperEditionShops
{
	//! The LF_Places kind every shop registers under (LF_ShopComponent.OnPostInit). No map row: it is
	//! never drawn, only read by the Courier.
	static const string PLACE_KIND = "ShopCounter";
	static const string KEY_HEADLINE = "#LF-NewspaperEdition_ShopsHeadline";
	static const string KEY_LINE = "#LF-NewspaperEdition_ShopsLine";
	static const string KEY_LINE_NO_TOWN = "#LF-NewspaperEdition_ShopsLineNoTown";
	static const int MAX_LINES = 5; // lf-fixed: a first page of a few lines per story

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a fresh player can buy this offer: it names no license, job, rank or organization right.
	static bool OfferOpen(LF_OutletOffer offer)
	{
		if (!offer || offer.m_bRemoved)
			return false;

		return offer.m_sLicence.IsEmpty() && offer.m_sJob.IsEmpty() && offer.m_sOrgRight.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether an outlet has at least one live offer a fresh player can buy.
	static bool OutletOpen(LF_ItemCatalogueConfig config, string outlet)
	{
		array<LF_OutletOffer> offers = {};
		LF_ItemCatalogue.Offers(config, outlet, offers);
		foreach (LF_OutletOffer offer : offers)
		{
			if (OfferOpen(offer))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a stock has at least one line with no crime-record threshold.
	static bool StockOpen(LF_ShopStock stock)
	{
		if (!stock || !stock.m_aItems)
			return false;

		foreach (LF_ShopStockItem line : stock.m_aItems)
		{
			if (line && !line.m_Prefab.IsEmpty() && line.m_iMinCrimes <= 0)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the rows deduplicated by name and town, sorted by name then town, at most maxLines, as one
	//! body (a line per shop, "|" between: the page reads it as a list). A shop with no name is left off.
	static string Body(notnull array<ref LF_NewspaperShopRow> rows, int maxLines)
	{
		array<string> keys = {};
		foreach (LF_NewspaperShopRow row : rows)
		{
			if (!row || row.m_sName.IsEmpty())
				continue;

			string key = LF_NewspaperEdition.Clean(row.m_sName) + "\n" + LF_NewspaperEdition.Clean(row.m_sTown);
			if (keys.Find(key) < 0)
				keys.Insert(key);
		}

		keys.Sort();

		string body;
		int printed;
		foreach (string sorted : keys)
		{
			if (printed >= LF_Utils.MaxInt(maxLines, 1))
				break;

			array<string> parts = {};
			sorted.Split("\n", parts, false);
			string name = parts[0];
			string town;
			if (parts.Count() > 1)
				town = parts[1];

			string line;
			if (town.IsEmpty())
				line = LF_Terms.Text(KEY_LINE_NO_TOWN, "", name);
			else
				line = LF_Terms.Text(KEY_LINE, town, name);

			if (!body.IsEmpty())
				body += "|";

			body += line;
			printed++;
		}

		return body;
	}

	//------------------------------------------------------------------------------------------------
	//! A display value that may be a "#" key, as text.
	protected static string Read(string value)
	{
		if (LF_SignCatalog.IsKey(value))
			return LF_Terms.Text(value);

		return value;
	}

	//------------------------------------------------------------------------------------------------
	//! Every shop LF_Places holds that a fresh player can use, with its name and town.
	static void Gather(notnull array<ref LF_NewspaperShopRow> into)
	{
		array<IEntity> places = {};
		LF_Places.FindAll(PLACE_KIND, places);
		foreach (IEntity entity : places)
		{
			LF_ShopComponent shop = LF_ShopComponent.Cast(entity.FindComponent(LF_ShopComponent));
			if (!shop || !shop.IsOpenToNewcomer())
				continue;

			string town = LF_NamedPlaces.NearestSettlement(entity.GetOrigin());
			into.Insert(LF_NewspaperShopRow.Make(Read(shop.GetShopName()), Read(town)));
		}
	}
}
