//------------------------------------------------------------------------------------------------
//! A prisoner's booking number (#5662, DT-9). The coverall used to print one fixed "NO. 4471" on its
//! texture for everyone. The texture is shared by every coverall, so it cannot carry a per-prisoner
//! number; the number rides on the item instead: the server stamps it into the coverall's
//! LF_PrisonNumberComponent when the outfit goes on (LF_PrisonProperty.Book), it replicates as a plain
//! int RplProp (so a late joiner reads it too), and the inventory hover reads it back
//! (LF_PrisonNumberUIInfo).
//!
//! The number is derived from the character's id (the same key the property bag uses), never stored:
//! the same prisoner is the same number at every booking, restart and client, with nothing to
//! persist. Two prisoners can in theory land on one number (about 1 in 9000 per pair); it is a
//! label, not a key, and nothing looks a prisoner up by it.
class LF_PrisonNumber
{
	static const string FEATURE = "PrisonNumber";
	//! Numbers run 1000 to 9999: four digits, like the old fixed print.
	static const int MIN_NUMBER = 1000;	// lf-fixed: a label range, not a tunable
	static const int SPAN = 9000;	// lf-fixed: a label range, not a tunable
	//! Keeps the rolling hash far below int overflow (31 * MODULUS fits an int with room).
	protected static const int MODULUS = 1000003;	// lf-fixed: hash arithmetic bound

	//------------------------------------------------------------------------------------------------
	//! The booking number for a character key (BagKey of the player), 0 for an empty key.
	static int ForKey(string key)
	{
		if (key.IsEmpty())
			return 0;

		int hash = 7;
		for (int i = 0; i < key.Length(); i++)
		{
			hash = (hash * 31 + key.ToAscii(i)) % MODULUS;
		}

		return MIN_NUMBER + (hash % SPAN);
	}

	//------------------------------------------------------------------------------------------------
	//! "NO. 4471" as a player reads it (a plain number, so it needs no translation).
	static string Label(int number)
	{
		if (number <= 0)
			return "";

		return "NO. " + number.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: stamps `outfit` with the number for this character key. Returns the number, 0 when the
	//! outfit has no number component (an older prefab: logged, the booking goes on without it).
	static int Stamp(IEntity outfit, string key)
	{
		if (!outfit || key.IsEmpty())
			return 0;

		LF_PrisonNumberComponent tag = LF_PrisonNumberComponent.Cast(outfit.FindComponent(LF_PrisonNumberComponent));
		if (!tag)
		{
			LF_Debug.Warn(FEATURE, string.Format("the outfit %1 carries no number component: %2 is booked without a number", LF_Utils.GetPrefabName(outfit), key));
			return 0;
		}

		int number = ForKey(key);
		if (!tag.SetNumber(number))
			return 0;

		LF_Debug.Info(FEATURE, string.Format("%1 wears %2", key, Label(number)));
		return number;
	}

	//------------------------------------------------------------------------------------------------
	//! The number printed on the coverall `body` wears, 0 when none is worn or it carries no number.
	static int WornBy(IEntity body)
	{
		IEntity outfit = LF_PrisonProperty.FindWornOutfit(body);
		if (!outfit)
			return 0;

		LF_PrisonNumberComponent tag = LF_PrisonNumberComponent.Cast(outfit.FindComponent(LF_PrisonNumberComponent));
		if (!tag)
			return 0;

		return tag.GetNumber();
	}
}
