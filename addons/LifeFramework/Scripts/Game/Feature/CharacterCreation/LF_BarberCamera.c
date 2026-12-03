//------------------------------------------------------------------------------------------------
//! The barber's camera, on the sitter's machine only (#6303 follow-up). While the barber sheet is open the
//! player's own camera sits behind the seated head, so a new haircut or beard cannot be seen. A scripted
//! camera is spawned locally (never replicated), made the current camera, eased to a head-and-shoulders shot
//! from the front, and eased back before the player's own camera is restored when the sheet closes.
//! Same camera prefab and SetCamera hand-over as the conversation camera (Dialogue/LF_DialogueCamera.c).
class LF_BarberCamera
{
	static const float EASE_SECONDS = 0.6; // lf-fixed: camera feel
	//! The shot: this far in front of the face and this far above the head bone, on a lens that holds the
	//! head, its hair and the shoulders.
	static const float DISTANCE = 1.0; // lf-fixed: camera feel, one framing for every sitter
	static const float EYE_UP = 0.04; // lf-fixed: camera feel
	static const float FOV = 36; // lf-fixed: camera feel
	//! The aim point sits this far (metres) off the head, so the face lands right of the screen centre:
	//! the sheet fills the left of the screen.
	static const float FACE_SHIFT = 0.15; // lf-fixed: camera feel
	//! The shot never comes closer than this to the head, however much stands in front of it.
	static const float MIN_DISTANCE = 0.55; // lf-fixed: camera feel
	static const float COLLISION_MARGIN = 0.85;
	//! The camera never passes closer than this to the head while it eases round.
	static const float HEAD_KEEP_OUT = 0.6; // lf-fixed: camera feel

	protected static EntityID s_CameraId = EntityID.INVALID;
	protected static EntityID s_PreviousId = EntityID.INVALID;
	protected static EntityID s_CharacterId = EntityID.INVALID;
	protected static bool s_bClosing;
	protected static int s_iBlendStartMs;
	protected static float s_fKeepFrom;
	protected static vector s_vFromPosition;
	protected static vector s_vFromLook;
	protected static float s_fFromFov;
	protected static vector s_vPosition;
	protected static vector s_vLook;
	protected static float s_fFov;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_CameraId = EntityID.INVALID;
		s_PreviousId = EntityID.INVALID;
		s_CharacterId = EntityID.INVALID;
		s_bClosing = false;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsActive()
	{
		return s_CameraId != EntityID.INVALID;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the sitter's own right, for a flat `forward`.
	static vector RightOf(vector forward)
	{
		forward[1] = 0;
		if (forward.LengthSq() < 0.0001)
			forward = "0 0 1";

		forward.Normalize();
		return Vector(forward[2], 0, -forward[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: where the camera stands and looks, from the sitter's head and the way the body faces: in front
	//! of the face, a hand above it, looking back at the head with the face a little right of the screen
	//! centre (the sheet is on the left).
	static void Frame(vector head, vector forward, out vector position, out vector lookAt, out float fov)
	{
		forward[1] = 0;
		if (forward.LengthSq() < 0.0001)
			forward = "0 0 1";

		forward.Normalize();
		vector right = RightOf(forward);
		position = head + forward * DISTANCE + Vector(0, EYE_UP, 0);
		// The camera faces the sitter, so its left is the sitter's right: looking at a point on the sitter's
		// right puts the head right of the screen centre.
		lookAt = head + right * FACE_SHIFT;
		fov = FOV;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: how far in front of the face the camera stands, given the fraction (0..1) of the clear
	//! distance a trace from the face found before it hit something.
	static float DistanceFor(float clearFraction)
	{
		if (clearFraction >= 1)
			return DISTANCE;

		return Math.Clamp(DISTANCE * clearFraction * COLLISION_MARGIN, MIN_DISTANCE, DISTANCE);
	}

	//------------------------------------------------------------------------------------------------
	//! The shot for the sitter now, with collision.
	protected static bool Target(out vector position, out vector lookAt, out float fov)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return false;

		IEntity character = world.FindEntityByID(s_CharacterId);
		if (!character)
			return false;

		vector mat[4];
		character.GetWorldTransform(mat);
		vector head = LF_DialogueVoice.HeadOf(character);
		Frame(head, mat[2], position, lookAt, fov);

		TraceParam trace = new TraceParam();
		trace.Start = head;
		trace.End = position;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.Exclude = character;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;
		float fraction = world.TraceMove(trace, null);
		if (fraction < 1)
			position = head + (position - head) * (DistanceFor(fraction) / DISTANCE);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Take the camera for the barber's chair. \return False when there is no camera to take (headless) or
	//! the camera prefab is broken; the sheet then runs on the player's own view.
	static bool Start(IEntity character)
	{
		if (IsActive())
			Finish();

		ArmaReforgerScripted game = GetGame();
		CameraManager cameraManager = game.GetCameraManager();
		if (!cameraManager || !character)
			return false;

		CameraBase previous = cameraManager.CurrentCamera();
		if (!previous)
		{
			LF_Debug.Warn(LF_Barber.FEATURE, "barber camera not taken: the player has no current camera");
			return false;
		}

		vector mat[4];
		previous.GetWorldCameraTransform(mat);
		IEntity spawned = LF_Utils.SpawnEntityPrefab(LF_DialogueCamera.CAMERA_PREFAB, mat[3], "0 0 0", false);
		CameraBase camera = CameraBase.Cast(spawned);
		if (!camera)
		{
			if (spawned)
				SCR_EntityHelper.DeleteEntityAndChildren(spawned);

			LF_Debug.Error(LF_Barber.FEATURE, "barber camera not taken: the camera prefab did not spawn a CameraBase");
			return false;
		}

		SCR_ManualCamera manual = SCR_ManualCamera.Cast(camera);
		if (manual)
			manual.SetInputEnabled(false);

		s_CharacterId = character.GetID();
		s_PreviousId = previous.GetID();
		s_CameraId = camera.GetID();
		s_bClosing = false;
		s_vPosition = mat[3];
		s_vLook = mat[3] + mat[2];
		s_fFov = previous.GetVerticalFOV();
		BeginBlend();
		Apply(camera);
		cameraManager.SetCamera(camera);
		game.GetCallqueue().CallLater(Tick, 0, true);
		LF_Debug.Info(LF_Barber.FEATURE, string.Format("barber camera taken: easing to the face over %1 s", EASE_SECONDS));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Ease back to the player's own view, then hand the camera back.
	static void Stop()
	{
		if (!IsActive() || s_bClosing)
			return;

		s_bClosing = true;
		BeginBlend();
	}

	//------------------------------------------------------------------------------------------------
	protected static void BeginBlend()
	{
		s_vFromPosition = s_vPosition;
		s_vFromLook = s_vLook;
		s_fFromFov = s_fFov;
		s_fKeepFrom = 0;
		BaseWorld world = GetGame().GetWorld();
		IEntity character;
		if (world)
			character = world.FindEntityByID(s_CharacterId);

		if (character)
			s_fKeepFrom = Math.Min(vector.Distance(s_vFromPosition, LF_DialogueVoice.HeadOf(character)), HEAD_KEEP_OUT);

		s_iBlendStartMs = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Apply(CameraBase camera)
	{
		vector dir = s_vLook - s_vPosition;
		if (dir.LengthSq() < 0.0001)
			dir = "0 0 1";

		vector mat[4];
		Math3D.DirectionAndUpMatrix(dir.Normalized(), vector.Up, mat);
		mat[3] = s_vPosition;
		camera.SetTransform(mat);
		camera.SetVerticalFOV(s_fFov);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		BaseWorld world = GetGame().GetWorld();
		CameraBase camera;
		if (world)
			camera = CameraBase.Cast(world.FindEntityByID(s_CameraId));

		if (!camera)
		{
			Finish();
			return;
		}

		vector position;
		vector lookAt;
		float fov;
		bool hasTarget;
		if (s_bClosing)
		{
			CameraBase previous = CameraBase.Cast(world.FindEntityByID(s_PreviousId));
			if (previous)
			{
				vector mat[4];
				previous.GetWorldCameraTransform(mat);
				position = mat[3];
				lookAt = mat[3] + mat[2];
				fov = previous.GetVerticalFOV();
				hasTarget = true;
			}
		}
		else
		{
			hasTarget = Target(position, lookAt, fov);
		}

		if (!hasTarget)
		{
			Finish();
			return;
		}

		float t = (System.GetTickCount() - s_iBlendStartMs) / (EASE_SECONDS * 1000);
		float k = LF_DialogueCamera.Ease(t);
		s_vPosition = vector.Lerp(s_vFromPosition, position, k);
		IEntity character = world.FindEntityByID(s_CharacterId);
		if (character)
		{
			// The ease is a straight line from behind the head to its front; keep it from cutting through the head.
			vector mat2[4];
			character.GetWorldTransform(mat2);
			vector head = LF_DialogueVoice.HeadOf(character);
			float keepTo = Math.Min(vector.Distance(position, head), HEAD_KEEP_OUT);
			s_vPosition = LF_DialogueCamera.KeepOutOfHead(s_vPosition, head, RightOf(mat2[2]), Math.Lerp(s_fKeepFrom, keepTo, k));
		}

		s_vLook = vector.Lerp(s_vFromLook, lookAt, k);
		s_fFov = Math.Lerp(s_fFromFov, fov, k);
		Apply(camera);
		if (s_bClosing && t >= 1)
			Finish();
	}

	//------------------------------------------------------------------------------------------------
	//! Hand the camera back at once and remove ours. Safe to call twice.
	static void Finish()
	{
		ArmaReforgerScripted game = GetGame();
		game.GetCallqueue().Remove(Tick);
		BaseWorld world = game.GetWorld();
		CameraManager cameraManager = game.GetCameraManager();
		if (world && cameraManager && s_PreviousId != EntityID.INVALID)
		{
			CameraBase previous = CameraBase.Cast(world.FindEntityByID(s_PreviousId));
			if (previous)
				cameraManager.SetCamera(previous);
		}

		bool had = s_CameraId != EntityID.INVALID;
		if (world && had)
		{
			IEntity camera = world.FindEntityByID(s_CameraId);
			if (camera)
				SCR_EntityHelper.DeleteEntityAndChildren(camera);
		}

		if (had)
			LF_Debug.Info(LF_Barber.FEATURE, "barber camera given back to the player");

		ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_BarberCamera's statics (LF_StaticReset finds it by reflection).
class LF_BarberCamera_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_BarberCamera";
	}

	override void Apply()
	{
		LF_BarberCamera.ResetStatics();
	}
}
