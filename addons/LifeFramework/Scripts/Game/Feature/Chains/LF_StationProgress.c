//------------------------------------------------------------------------------------------------
//! The progress of one station (one barrel, one still, one press). Pure: no entities, no time.
//! Progress belongs to the station, not to a worker: every accepted piece of hands-on work adds
//! to the same number, so two workers on one barrel finish it in half the time of one.
class LF_StationProgress
{
	//! Percent while empty.
	static const int EMPTY = -1;
	//! Percent when the batch is finished and waits to be collected.
	static const int READY = 100;

	protected bool m_bLoaded;
	protected int m_iWork;
	protected int m_iNeeded;

	//------------------------------------------------------------------------------------------------
	bool IsLoaded()
	{
		return m_bLoaded;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDone()
	{
		return m_bLoaded && m_iWork >= m_iNeeded;
	}

	//------------------------------------------------------------------------------------------------
	int GetWork()
	{
		return m_iWork;
	}

	//------------------------------------------------------------------------------------------------
	int GetNeeded()
	{
		return m_iNeeded;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a batch needing `needed` units of work. Refused while a batch is loaded.
	bool Load(int needed)
	{
		if (m_bLoaded || needed < 1)
			return false;

		m_bLoaded = true;
		m_iWork = 0;
		m_iNeeded = needed;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds units of work. \return True when this call finished the batch.
	bool AddWork(int units)
	{
		if (!m_bLoaded || IsDone() || units < 1)
			return false;

		m_iWork = Math.Min(m_iWork + units, m_iNeeded);
		return IsDone();
	}

	//------------------------------------------------------------------------------------------------
	//! A timed batch (#5519): needed is the cure in seconds and work the seconds passed since the load.
	//! Never moves back, so a clock read twice in one second or a test's later time cannot undo it.
	//! \return True when this call finished the batch.
	bool SetElapsed(int seconds)
	{
		if (!m_bLoaded || IsDone())
			return false;

		m_iWork = LF_Utils.ClampInt(LF_Utils.MaxInt(m_iWork, seconds), 0, m_iNeeded);
		return IsDone();
	}

	//------------------------------------------------------------------------------------------------
	//! Work saved against `savedNeeded` scaled to a batch of `needed` (#5519: a rack saved while its
	//! step was 6 Work presses restores as the same share of the 1800 s cure). A finished batch stays
	//! finished.
	static int Rescale(int work, int savedNeeded, int needed)
	{
		if (savedNeeded < 1 || needed < 1)
			return 0;

		if (work >= savedNeeded)
			return needed;

		if (work < 1)
			return 0;

		// The share is taken in floats (#5715): work * needed overflows an int once an aging step runs for
		// hours (24 h retuned to 12 h at 60000 s is 2.6e9). The share is below 1 and needed is config seconds,
		// far under 2^24; rounding to the nearest second absorbs the float error (0.6944 * 43200 = 29999.99).
		float share = work; // lf-float: a ratio below 1, not a unix time
		share = share / savedNeeded;
		int scaled = share * needed + 0.5;
		return LF_Utils.ClampInt(scaled, 0, needed - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! An aging batch's clock start after a restart (#5715): the batch had `restoredWork` seconds at the
	//! save written at `savedUnix`, and the downtime since counts, so the clock runs from
	//! `savedUnix - restoredWork`. A save stamped in the future (the host clock went back) counts no
	//! downtime rather than holding the batch back. Unix seconds stay ints (LF_Utils, never Math.Min).
	static int AgedFromUnix(int savedUnix, int restoredWork, int nowUnix)
	{
		return LF_Utils.MinInt(savedUnix, nowUnix) - LF_Utils.MaxInt(restoredWork, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Empties the station, taking the finished batch out.
	void Clear()
	{
		m_bLoaded = false;
		m_iWork = 0;
		m_iNeeded = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Persistence seam: puts a saved batch back. Work is clamped to 0..needed; an unloaded or
	//! unsized batch restores as an empty station.
	void Restore(bool loaded, int work, int needed)
	{
		if (!loaded || needed < 1)
		{
			Clear();
			return;
		}

		m_bLoaded = true;
		m_iNeeded = needed;
		m_iWork = LF_Utils.ClampInt(work, 0, needed);
	}

	//------------------------------------------------------------------------------------------------
	//! -1 empty, 0 to 99 being worked, 100 ready. This is the number that replicates; a client
	//! shows the state of the barrel in words from it.
	int Percent()
	{
		if (!m_bLoaded)
			return EMPTY;

		if (IsDone())
			return READY;

		return LF_Utils.ClampInt(m_iWork * 100 / m_iNeeded, 0, READY - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Rounds of work (one unit per worker per round) a batch of `needed` takes with `workers`
	//! hands on it. One worker takes `needed` rounds; N workers take about 1/N of that.
	static int Rounds(int needed, int workers)
	{
		if (needed < 1 || workers < 1)
			return 0;

		return (needed + workers - 1) / workers;
	}
}
