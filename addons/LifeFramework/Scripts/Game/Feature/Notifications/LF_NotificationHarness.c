// Harness verb `toast <info|success|warning|error|police|ems|robbery|sms> [text|#Key] [arg] [seconds] [title|#Key]`
// (client side), for the session picture of a toast. It shows one slip of that kind on THIS client. With no title it
// is a refusal or a pickup toast (the fallback title: none for info, success, warning and error; plain words for an
// alert kind). Each word of the line is one token, so an underscore in the text or title stands for a space; a
// `#LF-` key goes through the same translation a real toast gets, with `arg` as its %1 (`~a|b|c` packs %1 to %4).
// `seconds` is how long the slip stays (default 20), so a proof can let one expire and send another.
// Local only, no state. Replies `ok toast=<kind>` or an error.

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "toast")
			return super.Handle(cmd);

		LF_ENotificationType kind = LF_ENotificationType.INFO;
		if (cmd.Arg1 == "success")
			kind = LF_ENotificationType.SUCCESS;
		else if (cmd.Arg1 == "warning")
			kind = LF_ENotificationType.WARNING;
		else if (cmd.Arg1 == "error")
			kind = LF_ENotificationType.ERROR;
		else if (cmd.Arg1 == "police")
			kind = LF_ENotificationType.POLICE_ALERT;
		else if (cmd.Arg1 == "ems")
			kind = LF_ENotificationType.EMS_ALERT;
		else if (cmd.Arg1 == "robbery")
			kind = LF_ENotificationType.ROBBERY_ALERT;
		else if (cmd.Arg1 == "sms")
			kind = LF_ENotificationType.SMS_RECEIVED;
		else if (!cmd.Arg1.IsEmpty() && cmd.Arg1 != "info")
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "unknown kind " + cmd.Arg1);
			return true;
		}

		LF_NotificationManagerComponent manager = LF_NotificationManagerComponent.GetInstance();
		if (!manager)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no notification manager");
			return true;
		}

		string text = cmd.Arg2;
		if (text.IsEmpty())
			text = "Iron Bar x5 The trader pays $20 for Iron Bar.";

		float seconds = 20;
		if (!cmd.Arg4.IsEmpty() && cmd.Arg4.ToFloat() > 0)
			seconds = cmd.Arg4.ToFloat();

		string arg = cmd.Arg3;
		if (arg == "-")
			arg = string.Empty;

		manager.ShowNotificationToast(Spaced(cmd.Arg5), Spaced(text), seconds, kind, arg);
		LF_AgentHarness.Answer(cmd.Id, "ok", "toast=" + cmd.Arg1);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A harness word with its underscores read as spaces; a `#Key` stays as it is; `-` is nothing.
	protected static string Spaced(string word)
	{
		if (word == "-")
			return string.Empty;

		if (word.StartsWith("#"))
			return word;

		string text = word;
		text.Replace("_", " ");
		return text;
	}
}
