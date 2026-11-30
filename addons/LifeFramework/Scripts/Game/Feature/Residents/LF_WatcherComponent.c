// LF_WatcherComponent.c - marks a placed character as a watchdog farmer (#5289). See LF_Watcher.
//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/Residents", description: "A farmer who watches a hidden crop clearing: he phones the police when he sees an illegal crop tended within 30 m.")]
class LF_WatcherComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_WatcherComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		LF_Watcher.Register(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		LF_Watcher.Unregister(owner);
		super.OnDelete(owner);
	}
}
