//------------------------------------------------------------------------------------------------
//! A prisoner's booking number (#5662, DT-9). The coverall used to print one fixed "NO. 4471" on its
//! texture for everyone. A texture is shared by every entity that uses it, so the pack ships a small set
//! of coverall variants (child prefabs, each with its own texture printed with its own number, the
//! pack's m_aOutfitVariants). The booking picks a variant from the character's id (the same key the
//! property bag uses): the same prisoner gets the same variant at every booking, restart and client,
//! with nothing to persist. The number is whatever that variant prints (LF_PrisonNumberComponent
//! m_iPrintedNumber, prefab data), so the chest and the inventory hover (LF_PrisonNumberUIInfo) can
//! never disagree. Two prisoners can wear the same variant (the set is small); the number is a label,
//! not a key, and nothing looks a prisoner up by it.
//!
//! A pack with no variants dresses the plain coverall instead; then the server stamps a number derived
//! from the character id (ForKey, 1000 to 9999) into the component, for the hover only.
class LF_PrisonNumber
{
	static const string FEATURE = "PrisonNumber";
	//! Numbers run 1000 to 9999: four digits, like the old fixed print.
	static const int MIN_NUMBER = 1000;	// lf-fixed: a label range, not a tunable
	static const int SPAN = 9000;	// lf-fixed: a label range, not a tunable
	//! Keeps the rolling hash far below int overflow (31 * MODULUS fits an int with room).
	protected static const int MODULUS = 1000003;	// lf-fixed: hash arithmetic bound

	//------------------------------------------------------------------------------------------------
	protected static int HashOf(string key)
	{
		int hash = 7;
		for (int i = 0; i < key.Length(); i++)
		{
			hash = (hash * 31 + key.ToAscii(i)) % MODULUS;
		}

		return hash;
	}

	//------------------------------------------------------------------------------------------------
	//! The stamped booking number for a character key (BagKey of the player), 0 for an empty key. Only a
	//! coverall with no printed number gets it.
	static int ForKey(string key)
	{
		if (key.IsEmpty())
			return 0;

		return MIN_NUMBER + (HashOf(key) % SPAN);
	}

	//------------------------------------------------------------------------------------------------
	//! Which of `count` coverall variants the character key is booked into, -1 for an empty key or no
	//! variants. The same key always picks the same index.
	static int PickIndex(string key, int count)
	{
		if (key.IsEmpty() || count <= 0)
			return -1;

		return HashOf(key) % count;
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
	//! Server: the number this prisoner's coverall carries. A variant prints its own number (it wins, the
	//! booking never overwrites the print); a plain coverall is stamped with the number for this
	//! character key. Returns the number, 0 when the outfit has no number component (an older prefab:
	//! logged, the booking goes on without it).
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

		int number = tag.GetPrintedNumber();
		if (number > 0)
		{
			LF_Debug.Info(FEATURE, string.Format("%1 wears the coverall printed %2", key, Label(number)));
			return number;
		}

		number = ForKey(key);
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
