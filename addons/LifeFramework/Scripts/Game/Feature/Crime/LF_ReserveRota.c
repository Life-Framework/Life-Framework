// LF_ReserveRota.c - the reserve depot's rota papers (RV-4, #5700, D14). At underworld tier 3 the
// outpost quartermaster sells a gang the depot's guard rota for $1,500, valid 7 days. While a gang
// holds valid papers LF_ReserveJob lets that gang start a run (the rota check is installed here).
// The papers are a paper full screen (LF_ReserveRotaSheet) whose shift lines the server sends.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
//! One guard shift on the rota: the hours it covers and the guards on it.
[BaseContainerProps()]
class LF_ReserveRotaShift
{
	[Attribute("6", UIWidgets.EditBox, "Hour the shift starts (0-23, in-game time)", params: "0 23")]
	int m_iStartHour;

	[Attribute("14", UIWidgets.EditBox, "Hour the shift ends (0-23, in-game time; before the start runs past midnight)", params: "0 23")]
	int m_iEndHour;

	[Attribute("2", UIWidgets.EditBox, "Guards on the shift", params: "0 20")]
	int m_iGuards;

	//------------------------------------------------------------------------------------------------
	static LF_ReserveRotaShift Make(int startHour, int endHour, int guards)
	{
		LF_ReserveRotaShift shift = new LF_ReserveRotaShift();
		shift.m_iStartHour = startHour;
		shift.m_iEndHour = endHour;
		shift.m_iGuards = guards;
		return shift;
	}

	//------------------------------------------------------------------------------------------------
	//! "" when usable, else why not.
	string Problem()
	{
		if (m_iStartHour < 0 || m_iStartHour > 23 || m_iEndHour < 0 || m_iEndHour > 23)
			return "an hour is outside 0..23";

		if (m_iStartHour == m_iEndHour)
			return "the shift starts and ends at the same hour";

		if (m_iGuards < 0)
			return "negative guards";

		return string.Empty;
	}
}

//------------------------------------------------------------------------------------------------
//! The rota's numbers and shifts. The core carries D14's numbers and no shifts; a pack overlay
//! (LF_ReserveRota_<pack>.conf) names the outpost that sells it and posts the shifts.
[BaseContainerProps(configRoot: true)]
class LF_ReserveRotaConfig
{
	[Attribute("", UIWidgets.EditBox, "Outpost id (LF_OutpostComponent m_sOutpostId) whose quartermaster sells the rota. Empty: none sells it")]
	string m_sOutpostId;

	[Attribute("1500", UIWidgets.EditBox, "Price in dollars", params: "0 1000000")]
	int m_iPrice;

	[Attribute("3", UIWidgets.EditBox, "Lowest underworld tier that may buy it", params: "-10 10")]
	int m_iMinTier;

	[Attribute("7", UIWidgets.EditBox, "Days the papers stay valid (real days from the sale)", params: "1 60")]
	int m_iValidDays;

	[Attribute("", UIWidgets.Object, "The guard shifts the papers show")]
	ref array<ref LF_ReserveRotaShift> m_aShifts;

	//------------------------------------------------------------------------------------------------
	static LF_ReserveRotaConfig Defaults()
	{
		LF_ReserveRotaConfig config = new LF_ReserveRotaConfig();
		config.m_iPrice = LF_ReserveRota.DEFAULT_PRICE;
		config.m_iMinTier = LF_ReserveRota.DEFAULT_MIN_TIER;
		config.m_iValidDays = LF_ReserveRota.DEFAULT_VALID_DAYS;
		config.m_aShifts = {};
		return config;
	}
}

//------------------------------------------------------------------------------------------------
enum LF_EReserveRotaBuy
{
	//! Sold: the cash is taken and the gang holds the papers.
	OK,
	//! The gang already holds valid papers: shown again, nothing taken.
	HELD,
	BAD_INPUT,
	REFUSED_OFFICER,
	NOT_CIVILIAN,
	NO_GANG,
	NOT_KNOWN,
	CASH_SHORT,
	NOT_SOLD_HERE
}

//------------------------------------------------------------------------------------------------
//! The rota check LF_ReserveJob asks before a run: the gang's papers are valid at `now`.
class LF_ReserveRotaCheck : LF_ReserveJobRotaCheck
{
	//------------------------------------------------------------------------------------------------
	//! Ignores the job's `now` (LF_BigJobLock.Now is world time, which restarts at 0 every boot): the
	//! papers run on unix time, LF_ReserveRota.Now.
	override bool IsValid(string gangId, int now)
	{
		return LF_ReserveRota.IsValid(gangId, LF_ReserveRota.Now());
	}
}

//------------------------------------------------------------------------------------------------
//! The rota papers, server state: gang id -> the second the papers expire. Server only.
class LF_ReserveRota
{
	static const string FEATURE = "ReserveRota";
	static const string REASON_BUY = "reserve-rota";
	static const string TITLE_KEY = "#LF-ReserveRota_Title";
	static const int DEFAULT_PRICE = 1500; // lf-fixed: D14 default when no pack overlay
	static const int DEFAULT_MIN_TIER = 3; // lf-fixed: D14 default when no pack overlay
	static const int DEFAULT_VALID_DAYS = 7; // lf-fixed: D14 default when no pack overlay
	static const int SECONDS_PER_DAY = 86400; // lf-fixed: a calendar day
	//! How far from the outpost's site the selling quartermaster may stand.
	static const float OUTPOST_RANGE = 80; // lf-fixed: an outpost camp's size

	//! Gang id -> unix second the papers expire. Created on first use.
	protected static ref map<string, int> s_mExpiry;
	protected static ref LF_ReserveRotaConfig s_Config;
	protected static ref LF_ReserveRotaConfig s_ConfigOverride;
	//! Tests only: -1 the real unix clock, otherwise this second.
	protected static int s_iClockOverride = -1;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mExpiry = null;
		s_Config = null;
		s_ConfigOverride = null;
		s_iClockOverride = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! The papers' clock: unix seconds, so a 7-day expiry means 7 real days across restarts.
	static int Now()
	{
		if (s_iClockOverride >= 0)
			return s_iClockOverride;

		return System.GetUnixTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fix the clock (negative: the real unix clock).
	static void SetClockForTests(int seconds)
	{
		s_iClockOverride = seconds;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> Expiries()
	{
		if (!s_mExpiry)
			s_mExpiry = new map<string, int>();

		return s_mExpiry;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: use this config (null: the pack's).
	static void SetConfigForTests(LF_ReserveRotaConfig config)
	{
		s_ConfigOverride = config;
	}

	//------------------------------------------------------------------------------------------------
	//! The rota config: the last pack overlay's, else D14's defaults with no shifts.
	static LF_ReserveRotaConfig Config()
	{
		if (s_ConfigOverride)
			return s_ConfigOverride;

		if (s_Config)
			return s_Config;

		s_Config = LF_ReserveRotaConfig.Defaults();
		array<ref Resource> resources = {};
		array<ResourceName> names = {};
		LF_ConfigOverlay.LoadPackOverlays(ResourceName.Empty, LF_ReserveRotaConfig, FEATURE, resources, names);
		foreach (int i, Resource resource : resources)
		{
			LF_ReserveRotaConfig overlay = LF_ReserveRotaConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!overlay)
				continue;

			if (overlay.m_iPrice < 0 || overlay.m_iValidDays < 1)
			{
				LF_Debug.Error(FEATURE, string.Format("rota overlay %1 has price %2 and %3 valid days; skipped", names[i], overlay.m_iPrice, overlay.m_iValidDays));
				continue;
			}

			array<ref LF_ReserveRotaShift> shifts = {};
			if (overlay.m_aShifts)
			{
				foreach (LF_ReserveRotaShift shift : overlay.m_aShifts)
				{
					if (!shift)
						continue;

					string problem = shift.Problem();
					if (!problem.IsEmpty())
					{
						LF_Debug.Error(FEATURE, string.Format("rota shift in %1 is unusable: %2", names[i], problem));
						continue;
					}

					shifts.Insert(shift);
				}
			}

			overlay.m_aShifts = shifts;
			s_Config = overlay;
			LF_Debug.Info(FEATURE, string.Format("rota overlay %1: outpost '%2', $%3 at tier %4, %5 days, %6 shifts", names[i], overlay.m_sOutpostId, overlay.m_iPrice, overlay.m_iMinTier, overlay.m_iValidDays, shifts.Count()));
		}

		return s_Config;
	}

	//------------------------------------------------------------------------------------------------
	//! True when `gangId` holds papers that have not expired at `now` (unix seconds, Now).
	static bool IsValid(string gangId, int now)
	{
		return ExpiresAt(gangId) > now;
	}

	//------------------------------------------------------------------------------------------------
	//! The second the gang's papers expire, 0 for none.
	static int ExpiresAt(string gangId)
	{
		if (gangId.IsEmpty())
			return 0;

		int expiry;
		if (!Expiries().Find(gangId, expiry))
			return 0;

		return expiry;
	}

	//------------------------------------------------------------------------------------------------
	//! Records papers for `gangId` until `expiresAt` and installs the rota check on the reserve job.
	//! Also RV-12's load seam: idempotent; an expiry at or below 0 removes the gang's papers.
	static void Apply(string gangId, int expiresAt)
	{
		if (gangId.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "rota papers for an empty gang id ignored");
			return;
		}

		if (expiresAt <= 0)
		{
			Expiries().Remove(gangId);
			return;
		}

		Expiries().Set(gangId, expiresAt);
		Install();
	}

	//------------------------------------------------------------------------------------------------
	//! RV-12's save seam: every gang with papers and their expiry.
	static void GetAll(notnull array<string> gangIds, notnull array<int> expiries)
	{
		gangIds.Clear();
		expiries.Clear();
		foreach (string gangId, int expiry : Expiries())
		{
			gangIds.Insert(gangId);
			expiries.Insert(expiry);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Puts this rota's check on LF_ReserveJob (the shell refuses every gang until then).
	static void Install()
	{
		LF_ReserveJob.SetRotaCheck(new LF_ReserveRotaCheck());
	}

	//------------------------------------------------------------------------------------------------
	//! The pure gate: OK when a gang at `tier` may buy, HELD when its papers are still valid.
	static LF_EReserveRotaBuy Gate(string gangId, int tier, int now, notnull LF_ReserveRotaConfig config)
	{
		if (gangId.IsEmpty())
			return LF_EReserveRotaBuy.NO_GANG;

		if (tier < config.m_iMinTier)
			return LF_EReserveRotaBuy.NOT_KNOWN;

		if (IsValid(gangId, now))
			return LF_EReserveRotaBuy.HELD;

		return LF_EReserveRotaBuy.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the quartermaster at `traderPos` stands at the outpost the config names. Off the
	//! server (no outpost registry) it says yes; the server decides the sale.
	static bool SoldAt(vector traderPos)
	{
		string outpostId = Config().m_sOutpostId;
		if (outpostId.IsEmpty())
			return false;

		vector site;
		if (!LF_Places.FindOrigin(LF_Outpost.PLACE_KIND, outpostId, site))
			return !Replication.IsServer();

		return vector.DistanceXZ(site, traderPos) <= OUTPOST_RANGE;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `buyer` asks for the rota. Order: the outpost's officer refusal, civilians only, the
	//! gang and tier gate, the cash; then the papers. HELD shows the papers again for nothing.
	//! \param gangId The buyer's gang (server state, LF_OrgWarKills.OrgIdOfUid in play).
	//! \param tier The buyer's underworld tier (server state, LF_OutpostStock.TierOf in play).
	//! \param[out] paid Dollars taken; 0 unless OK.
	static LF_EReserveRotaBuy Buy(IEntity buyer, string gangId, int tier, vector traderPos, int now, out int paid)
	{
		paid = 0;
		if (!LF_ReserveJob.IsAuthority())
			return LF_EReserveRotaBuy.BAD_INPUT;

		if (!buyer)
		{
			LF_Debug.Error(FEATURE, "rota buy with no buyer refused");
			return LF_EReserveRotaBuy.BAD_INPUT;
		}

		if (LF_Outpost.RefusesService(buyer, traderPos))
		{
			LF_Outpost.NotifyRefusal(buyer, traderPos);
			return LF_EReserveRotaBuy.REFUSED_OFFICER;
		}

		string uid = LF_Utils.GetPlayerUid(buyer);
		if (!LF_RobAction.IsFactionAllowedToRob(uid))
		{
			LF_Debug.Info(FEATURE, string.Format("rota buy by %1 refused: not a civilian", uid));
			return LF_EReserveRotaBuy.NOT_CIVILIAN;
		}

		LF_ReserveRotaConfig config = Config();
		LF_EReserveRotaBuy gate = Gate(gangId, tier, now, config);
		if (gate != LF_EReserveRotaBuy.OK)
		{
			LF_Debug.Info(FEATURE, string.Format("rota buy by %1 (gang '%2'): %3", uid, gangId, typename.EnumToString(LF_EReserveRotaBuy, gate)));
			return gate;
		}

		int taken;
		if (config.m_iPrice > 0)
		{
			taken = LF_MoneyUtils.RemoveAmount(buyer, config.m_iPrice, REASON_BUY, gangId);
			if (taken != config.m_iPrice)
			{
				if (taken > 0)
					LF_MoneyUtils.AddCash(buyer, taken, REASON_BUY, gangId, true);

				LF_Debug.Info(FEATURE, string.Format("rota buy by %1 refused: had %2 of %3, refunded", uid, taken, config.m_iPrice));
				return LF_EReserveRotaBuy.CASH_SHORT;
			}
		}

		paid = taken;
		Apply(gangId, now + config.m_iValidDays * SECONDS_PER_DAY);
		LF_Debug.Info(FEATURE, string.Format("%1 bought the rota for gang %2 at %3; valid until %4", uid, gangId, paid, ExpiresAt(gangId)));
		return LF_EReserveRotaBuy.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! The shifts as the wire carries them: "start-end-guards" joined by ";". Short by design.
	static string EncodeShifts(array<ref LF_ReserveRotaShift> shifts)
	{
		string wire;
		if (!shifts)
			return wire;

		foreach (LF_ReserveRotaShift shift : shifts)
		{
			if (!shift)
				continue;

			if (!wire.IsEmpty())
				wire += ";";

			wire += string.Format("%1-%2-%3", shift.m_iStartHour, shift.m_iEndHour, shift.m_iGuards);
		}

		return wire;
	}

	//------------------------------------------------------------------------------------------------
	//! The shifts back from the wire; a malformed entry is skipped.
	static void DecodeShifts(string wire, notnull array<ref LF_ReserveRotaShift> outShifts)
	{
		outShifts.Clear();
		array<string> entries = {};
		wire.Split(";", entries, true);
		foreach (string entry : entries)
		{
			array<string> parts = {};
			entry.Split("-", parts, false);
			if (parts.Count() != 3)
				continue;

			outShifts.Insert(LF_ReserveRotaShift.Make(parts[0].ToInt(), parts[1].ToInt(), parts[2].ToInt()));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: what the papers say for `gangId` at `now`; null when the gang holds none.
	static LF_ReserveRotaSheetData SheetData(string gangId, int now)
	{
		if (!IsValid(gangId, now))
			return null;

		LF_ReserveRotaSheetData data = new LF_ReserveRotaSheetData();
		data.m_sShifts = EncodeShifts(Config().m_aShifts);
		data.m_iDaysLeft = DaysLeft(ExpiresAt(gangId), now);
		return data;
	}

	//------------------------------------------------------------------------------------------------
	//! Whole days left, rounded up: 7 on the day of the sale, 1 on the last day, 0 once expired.
	static int DaysLeft(int expiresAt, int now)
	{
		int left = expiresAt - now;
		if (left <= 0)
			return 0;

		return (left + SECONDS_PER_DAY - 1) / SECONDS_PER_DAY;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sends `reader` the papers of `gangId`. False when the gang holds none or no controller.
	static bool SendSheet(IEntity reader, string gangId, RplId trader, int now)
	{
		LF_ReserveRotaSheetData data = SheetData(gangId, now);
		if (!data || !reader)
			return false;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(reader);
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!controller)
		{
			LF_Debug.Warn(FEATURE, string.Format("rota papers for gang %1: the reader has no player controller", gangId));
			return false;
		}

		controller.LF_SendReserveRota(trader, data);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The `#` key that tells the buyer a result.
	static string ResultKey(LF_EReserveRotaBuy result)
	{
		switch (result)
		{
			case LF_EReserveRotaBuy.OK:
				return "#LF-ReserveRota_Bought";
			case LF_EReserveRotaBuy.HELD:
				return "#LF-ReserveRota_Held";
			case LF_EReserveRotaBuy.NO_GANG:
				return "#LF-Reserve_NeedGang";
			case LF_EReserveRotaBuy.NOT_CIVILIAN:
				return "#LF-Reserve_CiviliansOnly";
			case LF_EReserveRotaBuy.NOT_KNOWN:
				return "#LF-OutpostStock_NotKnown";
			case LF_EReserveRotaBuy.CASH_SHORT:
				return "#LF-OutpostStock_NoCash";
		}

		return "#LF-OutpostStock_Unavailable";
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveRota's statics (LF_StaticReset finds it by reflection).
class LF_ReserveRota_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveRota";
	}

	override void Apply()
	{
		LF_ReserveRota.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The quartermaster's "Ask about the depot rota" row. Server: sells the papers or, to a gang that
//! holds valid ones, shows them again; either way the papers open on the buyer's screen.
class LF_ReserveRotaBuyAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_ReserveRota.SoldAt(GetOwner().GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = WidgetManager.Translate("#LF-ReserveRota_Buy", LF_MoneyFormat.FormatMoney(LF_ReserveRota.Config().m_iPrice));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		vector traderPos = pOwnerEntity.GetOrigin();
		if (!LF_ReserveRota.SoldAt(traderPos))
		{
			LF_Debug.Warn(LF_ReserveRota.FEATURE, "rota asked for at a quartermaster outside the selling outpost; refused");
			LF_Utils.NotifyEntity(pUserEntity, LF_ReserveRota.ResultKey(LF_EReserveRotaBuy.NOT_SOLD_HERE), LF_ReserveRota.TITLE_KEY, 5.0);
			return;
		}

		int now = LF_ReserveRota.Now();
		string gangId = LF_OrgWarKills.OrgIdOfUid(LF_Utils.GetPlayerUid(pUserEntity));
		int paid;
		LF_EReserveRotaBuy result = LF_ReserveRota.Buy(pUserEntity, gangId, LF_OutpostStock.TierOf(pUserEntity), traderPos, now, paid);
		if (result == LF_EReserveRotaBuy.REFUSED_OFFICER)
			return;

		string arg;
		if (result == LF_EReserveRotaBuy.OK)
			arg = LF_MoneyFormat.FormatMoney(paid);

		LF_Utils.NotifyEntity(pUserEntity, LF_ReserveRota.ResultKey(result), LF_ReserveRota.TITLE_KEY, 5.0, arg);
		if (result != LF_EReserveRotaBuy.OK && result != LF_EReserveRotaBuy.HELD)
			return;

		RplId traderId = RplId.Invalid();
		RplComponent rpl = RplComponent.Cast(pOwnerEntity.FindComponent(RplComponent));
		if (rpl)
			traderId = rpl.Id();

		LF_ReserveRota.SendSheet(pUserEntity, gangId, traderId, now);
	}
}
