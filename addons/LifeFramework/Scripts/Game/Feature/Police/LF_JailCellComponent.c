// Ported from LNGCLifeRP_Public (MIT), author LNGCGenetic.
// Copyright (c) 2026 LNGCGenetic
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//------------------------------------------------------------------------------------------------
//! Placed jail marker. The cell origin is this entity, not a hard-coded world
//! position. Registers the zone, the sentence config, and the breach door, then
//! ticks confinement and the release clock on the server.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Police", description: "Placed jail cell. Origin is the sentence teleport and the confinement center.")]
class LF_JailCellComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_JailCellComponent : ScriptComponent
{
	[Attribute("8", UIWidgets.EditBox, desc: "Radius in meters a sentenced player is confined to around this entity.")]
	protected float m_fZoneRadius;

	[Attribute("60", UIWidgets.EditBox, desc: "Sentence seconds added for each wanted level.")]
	protected int m_iSecondsPerWanted;

	[Attribute("900", UIWidgets.EditBox, desc: "Maximum sentence seconds. Above 900 (15 online minutes, #4207) it clamps to 900 with a log line.")]
	protected int m_iMaxSeconds;

	[Attribute("1", UIWidgets.EditBox, desc: "Wanted levels removed when the sentence ends.")]
	protected int m_iWantedReduction;

	[Attribute("", UIWidgets.EditBox, desc: "Breach target id of the jail door (its LF_BreachTargetComponent id). Confinement pauses while that door is open. Empty: no door gates the sentence.")]
	protected string m_sDoorTargetId;

	[Attribute("", UIWidgets.EditBox, desc: "Breach target id of the jail's outer door (LF_JailBreak layer 1). Set, the cell door can be charged only once this door is open, and blowing the cells frees the prisoners inside. Empty: the cell door alone.")]
	protected string m_sOuterDoorTargetId;

	[Attribute("0 0 -5", UIWidgets.EditBox, desc: "Where a released prisoner stands, in this entity's local frame (outside the cell door).")]
	protected vector m_vReleaseOffset;

	[Attribute("1000", UIWidgets.EditBox, desc: "Milliseconds between confine and release checks.")]
	protected int m_iTickIntervalMs;

	//! LF_Jail config and its tick are process-global, so exactly one cell owns them. A second
	//! placed cell would otherwise overwrite the config and add a second repeating Tick
	//! (two cells = sentences run at double speed).
	protected static LF_JailCellComponent s_TickOwner;
	protected bool m_bTicking;

	//! The first cell placed in the world. LF_Jail.SyncPlacedCell re-applies its door target and origin after a reset.
	protected static LF_JailCellComponent s_Placed;

	//! No sentence runs past 15 online minutes in the holding cell (#4207).
	static const int MAX_SENTENCE_SECONDS = 900; // lf-fixed: design rule N5, no sentence runs past 15 online minutes

	//------------------------------------------------------------------------------------------------
	//! A cell's configured cap, held at MAX_SENTENCE_SECONDS. A higher value logs and clamps.
	static int ClampMaxSeconds(int seconds)
	{
		if (seconds > MAX_SENTENCE_SECONDS)
		{
			LF_Debug.Warn("Jail", string.Format("cell max sentence %1 s clamped to %2 s (15 online minutes)", seconds, MAX_SENTENCE_SECONDS));
			return MAX_SENTENCE_SECONDS;
		}

		return seconds;
	}

	//------------------------------------------------------------------------------------------------
	//! The first placed cell, or null when the world has none. One per world.
	static LF_JailCellComponent GetPlaced()
	{
		return s_Placed;
	}

	//------------------------------------------------------------------------------------------------
	//! Re-applies the placed cell's door target and origin to LF_Jail.
	//! Returns false when no placed cell exists.
	static bool ReapplyPlaced()
	{
		if (!s_Placed || !s_Placed.GetOwner())
			return false;

		s_Placed.ApplyPlacement(s_Placed.GetOwner());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyPlacement(IEntity owner)
	{
		if (!m_sDoorTargetId.IsEmpty())
			LF_Jail.SetDoorTarget(m_sDoorTargetId);

		LF_Jail.SetOuterDoorTarget(m_sOuterDoorTargetId);

		LF_Jail.SetCellOrigin(owner.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when this cell owns the jail config and the repeating LF_Jail.Tick.
	bool IsTickOwner()
	{
		return s_TickOwner == this && m_bTicking;
	}

	//------------------------------------------------------------------------------------------------
	//! Game-mode start/end reset (LF_StaticReset). Placed cells re-register on the next world load.
	static void ResetStatics()
	{
		s_TickOwner = null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// Every machine: the client offer of the cell charge reads the outer door's replicated state.
		LF_JailBreak.NoteOfferDoors(m_sDoorTargetId, m_sOuterDoorTargetId);
		// Every machine: the booking actions are offered only at the cell (LF_JailBooking).
		if (owner)
			LF_JailBooking.NoteCell(owner.GetOrigin());

		if (!Replication.IsServer())
			return;

		if (!owner)
		{
			LF_Debug.Error("Jail", "cell component has no owner");
			return;
		}

		if (s_TickOwner && s_TickOwner != this)
		{
			LF_Debug.Error("Jail", string.Format("second jail cell ignored at %1: the first placed cell owns the config and tick", owner.GetOrigin()));
			return;
		}

		s_TickOwner = this;
		s_Placed = this;
		// The jail's boot check finds the cell by component (#1047).
		LF_Places.Register(LF_Jail.PLACE_KIND, LF_Jail.PLACE_ID, owner);
		int maxSeconds = ClampMaxSeconds(m_iMaxSeconds);
		LF_Jail.Configure(m_iSecondsPerWanted, maxSeconds, m_iWantedReduction, m_fZoneRadius);
		// The work stations credit in proportion to the cap.
		LF_JailWork.SetSentenceCap(maxSeconds);
		ApplyPlacement(owner);
		LF_Jail.SetReleaseOffset(owner.CoordToParent(m_vReleaseOffset) - owner.GetOrigin());

		if (m_iTickIntervalMs <= 0)
		{
			LF_Debug.Error("Jail", "cell tick skipped: interval is not positive");
			return;
		}

		if (!GetGame() || !GetGame().GetCallqueue())
		{
			LF_Debug.Error("Jail", "cell tick skipped: no callqueue");
			return;
		}

		GetGame().GetCallqueue().CallLater(OnTick, m_iTickIntervalMs, true);
		m_bTicking = true;
		LF_Debug.Log("Jail", string.Format("cell tick scheduled ms=%1", m_iTickIntervalMs));
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_bTicking)
		{
			m_bTicking = false;
			if (GetGame() && GetGame().GetCallqueue())
				GetGame().GetCallqueue().Remove(OnTick);

			LF_Debug.Log("Jail", "cell tick removed");
		}

		if (s_TickOwner == this)
			s_TickOwner = null;

		if (s_Placed == this)
			s_Placed = null;

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnTick()
	{
		if (!Replication.IsServer())
			return;

		float elapsed = m_iTickIntervalMs * 0.001;
		LF_Jail.Tick(elapsed);
		// The custody tier's transfer window (#5656) runs on the same clock.
		LF_Custody.Tick(elapsed);
		// The van run to the compound gate (#5657).
		LF_PrisonTransfer.Tick(elapsed);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_JailCellComponent's statics (LF_StaticReset finds it by reflection).
class LF_JailCellComponent_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_JailCellComponent";
	}

	override void Apply()
	{
		LF_JailCellComponent.ResetStatics();
	}
}
