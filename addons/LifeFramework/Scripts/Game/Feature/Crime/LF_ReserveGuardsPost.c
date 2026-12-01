// LF_ReserveGuardsPost.c - a guard post at the reserve depot (RV-9, #5705). A placed marker: its
// slot number says which guard of the shift stands here. While the shift has at least that many
// guards the post holds a guard (a town NPC in a period uniform); when the shift has fewer, the
// guard leaves. The place decides where the posts are, never a script.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Crime", description: "Reserve depot guard post.")]
class LF_ReserveGuardPostComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_ReserveGuardPostComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.EditBox, desc: "Which guard of the shift stands here: 1 is the first to arrive and the last to leave.", params: "1 20")]
	protected int m_iSlot;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, desc: "The guard that stands the post.", params: "et")]
	protected ResourceName m_GuardPrefab;

	protected static ref array<LF_ReserveGuardPostComponent> s_aPosts;

	protected EntityID m_GuardId = EntityID.INVALID;

	//------------------------------------------------------------------------------------------------
	static array<LF_ReserveGuardPostComponent> All()
	{
		if (!s_aPosts)
			s_aPosts = new array<LF_ReserveGuardPostComponent>();

		return s_aPosts;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		if (!Replication.IsServer())
			return;

		if (All().Find(this) < 0)
			All().Insert(this);

		LF_ReserveGuards.EnsureTimer();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (s_aPosts)
		{
			int at = s_aPosts.Find(this);
			if (at >= 0)
				s_aPosts.Remove(at);
		}

		RemoveGuard();
	}

	//------------------------------------------------------------------------------------------------
	int GetSlot()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	//! The guard standing this post, or null.
	IEntity GetGuard()
	{
		if (m_GuardId == EntityID.INVALID || !GetGame() || !GetGame().GetWorld())
			return null;

		return GetGame().GetWorld().FindEntityByID(m_GuardId);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: stand or stand down for a shift of `guards`, then look at the guard.
	void Sync(int guards, int now)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		IEntity guard = GetGuard();
		if (guard && guard.IsDeleted())
			guard = null;

		if (m_iSlot > guards)
		{
			if (guard)
				RemoveGuard();

			return;
		}

		if (!guard)
		{
			if (m_GuardPrefab.IsEmpty())
				return;

			guard = LF_Utils.SpawnEntityPrefab(m_GuardPrefab, owner.GetOrigin(), owner.GetAngles());
			if (!guard)
			{
				LF_Debug.Error(LF_ReserveGuards.FEATURE, string.Format("guard post %1 could not spawn %2", m_iSlot, m_GuardPrefab));
				return;
			}

			m_GuardId = guard.GetID();
			LF_Debug.Info(LF_ReserveGuards.FEATURE, string.Format("guard %1 takes post %2 (%3 on shift)", m_GuardId, m_iSlot, guards));
		}

		LF_NpcBaseEntity npc = LF_NpcBaseEntity.Cast(guard);
		if (npc)
			LF_ReserveGuards.Observe(m_GuardId.ToString(), npc.LF_IsStunned(), now);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveGuard()
	{
		IEntity guard = GetGuard();
		if (guard)
		{
			LF_ReserveGuards.Observe(m_GuardId.ToString(), false, 0);
			LF_Debug.Info(LF_ReserveGuards.FEATURE, string.Format("guard %1 leaves post %2 (shift change)", m_GuardId, m_iSlot));
			SCR_EntityHelper.DeleteEntityAndChildren(guard);
		}

		m_GuardId = EntityID.INVALID;
	}
}
