//------------------------------------------------------------------------------------------------
//! Marks an NPC as the prison break contact (#5311, BB-3): the man at the bar who says what a break
//! is missing and starts its prep. The two rows (LF_PrisonBreakContactActions.c) work only on an entity
//! that carries this component, so a prefab with the rows and no component offers nothing. The NPC
//! prefab, outfit and voice are the pack's (BB-12).
[ComponentEditorProps(category: "LifeFramework/Feature/Police", description: "Marks this NPC as the prison break contact: 'Ask about the cell' and 'Start the job'.")]
class LF_PrisonBreakContactComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_PrisonBreakContactComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	//! The contact component on `entity`, or null.
	static LF_PrisonBreakContactComponent Of(IEntity entity)
	{
		if (!entity)
			return null;

		return LF_PrisonBreakContactComponent.Cast(entity.FindComponent(LF_PrisonBreakContactComponent));
	}
}
