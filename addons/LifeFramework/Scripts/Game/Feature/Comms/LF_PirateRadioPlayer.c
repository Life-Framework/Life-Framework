//------------------------------------------------------------------------------------------------
//! What plays the station's line on this machine. The speaker is the real thing; a test gives the
//! player a recorder so the rules run without a sound device.
class LF_PirateRadioSink
{
	//------------------------------------------------------------------------------------------------
	//! Start the line of this key from its first word. \return True when it started.
	bool Play(string lineKey)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Cut the line off.
	void Stop()
	{
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the line that was started has run out, so the loop plays it again.
	bool Finished()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! The listener's own radio: the week's recorded line plays from the listener's body (a handheld
//! radio is at the ear, not in the world) and its caption shows as a toast. The recording is a
//! normal voiced dialogue the pack names (`LF_PirateRadioConfig.m_sDialogueId`): a line there
//! answers each hint row's key. The clip carries the lead-in and tail of static (the `radio`
//! effect of the dialogue pipeline), so a loop of one line never goes quiet between plays.
class LF_PirateRadioSpeaker : LF_PirateRadioSink
{
	static const string TOAST_SLOT = "pirate_radio";
	static const string TOAST_TITLE = "#LF-PirateRadio_ToastTitle";

	protected AudioHandle m_Handle = AudioHandle.Invalid;
	protected int m_iEndMs;
	protected bool m_bErrored;

	//------------------------------------------------------------------------------------------------
	override bool Play(string lineKey)
	{
		Stop();
		LF_DialogueConfig config = LF_Dialogue.ConfigById(LF_PirateRadio.DialogueId());
		LF_DialogueLine line;
		if (config)
			line = LF_DialogueFlow.FindLine(config, LF_DialogueFlow.SpokenFor(config, lineKey));

		string caption = lineKey;
		if (line)
			caption = line.m_sTextKey;

		float hold = LF_DialogueFlow.HoldSeconds(line, WidgetManager.Translate(caption).Length());
		m_iEndMs = System.GetTickCount() + Math.Floor(hold * 1000);
		ShowCaption(caption, hold);
		if (!line || line.IsTextOnly() || config.m_sSoundProject.IsEmpty())
		{
			if (!m_bErrored)
				LF_Debug.Error(LF_PirateRadio.FEATURE, string.Format("pirate radio line '%1' has no recording (dialogue '%2'); only the caption shows", lineKey, LF_PirateRadio.DialogueId()));

			m_bErrored = true;
			return false;
		}

		SCR_ChimeraCharacter listener = LF_Utils.GetLocalCharacter();
		if (!listener)
			return false;

		vector mat[4];
		listener.GetWorldTransform(mat);
		mat[3] = listener.GetOrigin() + "0 1.5 0";
		m_Handle = AudioSystem.PlayEvent(config.m_sSoundProject, line.m_sEvent, mat);
		if (m_Handle == AudioHandle.Invalid)
		{
			LF_Debug.Error(LF_PirateRadio.FEATURE, string.Format("pirate radio event %1 did not start in %2", line.m_sEvent, config.m_sSoundProject));
			return false;
		}

		LF_Debug.Info(LF_PirateRadio.FEATURE, string.Format("pirate radio voice up: event %1 in %2 (engine handle valid)", line.m_sEvent, FilePath.StripPath(config.m_sSoundProject)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Stop()
	{
		if (m_Handle != AudioHandle.Invalid)
			AudioSystem.TerminateSound(m_Handle);

		m_Handle = AudioHandle.Invalid;
		m_iEndMs = 0;
	}

	//------------------------------------------------------------------------------------------------
	override bool Finished()
	{
		return System.GetTickCount() >= m_iEndMs;
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowCaption(string captionKey, float seconds)
	{
		LF_NotificationManagerComponent notifications = LF_NotificationManagerComponent.GetInstance();
		if (!notifications)
		{
			LF_Debug.Warn(LF_PirateRadio.FEATURE, "no notification manager for the pirate radio caption");
			return;
		}

		notifications.ShowNotificationToast(TOAST_TITLE, captionKey, seconds, LF_ENotificationType.INFO, "", TOAST_SLOT);
	}
}

//------------------------------------------------------------------------------------------------
//! The listener's side of the pirate station (#5288, IN-14). Each tick says whether this machine's
//! player hears the station (a powered radio tuned to its frequency, inside the pack's range of
//! its outpost) and what the week's line is; `Update` then starts the line, keeps it looping,
//! changes it when the boat week turns and stops it when the player tunes away or walks out of
//! reach. Client only: a dedicated server has no listener. Nothing is replicated or saved; the
//! week comes from the clock and the frequency from the radio the player already holds.
class LF_PirateRadioPlayer
{
	protected static ref LF_PirateRadioSink s_Sink;
	protected static string s_sPlaying;
	protected static int s_iStarts;
	protected static int s_iStops;
	protected static int s_iLoops;

	//------------------------------------------------------------------------------------------------
	//! World end (LF_PirateRadioPlayer_StaticResetHook) and tests. Cuts a line still playing.
	static void ResetStatics()
	{
		if (s_Sink && !s_sPlaying.IsEmpty())
			s_Sink.Stop();

		s_Sink = null;
		s_sPlaying = "";
		s_iStarts = 0;
		s_iStops = 0;
		s_iLoops = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: play through this sink until ResetStatics.
	static void UseSink(LF_PirateRadioSink sink)
	{
		s_Sink = sink;
		s_sPlaying = "";
		s_iStarts = 0;
		s_iStops = 0;
		s_iLoops = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The line key playing now, empty when the station is silent here.
	static string Playing()
	{
		return s_sPlaying;
	}

	//------------------------------------------------------------------------------------------------
	static int Starts()
	{
		return s_iStarts;
	}

	//------------------------------------------------------------------------------------------------
	static int Stops()
	{
		return s_iStops;
	}

	//------------------------------------------------------------------------------------------------
	//! Times the same line was started again after it ran out.
	static int Loops()
	{
		return s_iLoops;
	}

	//------------------------------------------------------------------------------------------------
	//! The line key this listener should hear, empty for none; `why` says why not.
	static string Wanted(int tunedKHz, vector listener, int unixNow, out string why)
	{
		why = "";
		if (tunedKHz <= 0)
		{
			why = "no radio of theirs is tuned to the station";
			return "";
		}

		if (!LF_PirateRadio.Reaches(listener))
		{
			why = "out of reach of the outpost";
			return "";
		}

		string key = LF_PirateRadio.Hear(tunedKHz, unixNow);
		if (key.IsEmpty())
			why = "the radio is on another frequency";

		return key;
	}

	//------------------------------------------------------------------------------------------------
	//! Bring what plays in line with what this listener should hear.
	//! \param tunedKHz The frequency of a powered radio the player carries, 0 when none is on.
	//! \return 1 a line started or changed, -1 it stopped, 0 nothing changed (a loop restart is 0).
	static int Update(int tunedKHz, vector listener, int unixNow)
	{
		if (!s_Sink)
			s_Sink = new LF_PirateRadioSpeaker();

		string why;
		string want = Wanted(tunedKHz, listener, unixNow, why);
		if (want == s_sPlaying)
		{
			if (!want.IsEmpty() && s_Sink.Finished())
			{
				s_iLoops++;
				s_Sink.Play(want);
			}

			return 0;
		}

		int result = 0;
		if (!s_sPlaying.IsEmpty())
		{
			s_Sink.Stop();
			s_iStops++;
			if (want.IsEmpty())
				LF_Debug.Info(LF_PirateRadio.FEATURE, string.Format("pirate radio stops: %1", why));
			else
				LF_Debug.Info(LF_PirateRadio.FEATURE, "pirate radio stops: the boat week turned");

			s_sPlaying = "";
			result = -1;
		}

		if (!want.IsEmpty())
		{
			s_Sink.Play(want);
			s_sPlaying = want;
			s_iStarts++;
			LF_Debug.Info(LF_PirateRadio.FEATURE, string.Format("pirate radio plays %1 on %2 kHz: %3", want, tunedKHz, LF_PirateRadio.ReachNote(listener)));
			result = 1;
		}

		return result;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PirateRadioPlayer's statics (LF_StaticReset finds it by reflection).
class LF_PirateRadioPlayer_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PirateRadioPlayer";
	}

	override void Apply()
	{
		LF_PirateRadioPlayer.ResetStatics();
	}
}
