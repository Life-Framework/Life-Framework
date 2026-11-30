// red-proof: 2026-11-30 (#5257), `tools\cli test --no-build --red LF_Test_EveronOutpostSouthAmbience`: RED PROOF OK. RedProof() skips the project load, so each `project resolves` assertion fails (south surf, radio, fire). Green with `--only` once the three south projects and their metas were in.
//! #5257 (SO-5): the south camp has its own ambience: surf and gulls from the cove, a radio under the tarp, the camp fire.
//! Each `Atmosphere_OutpostSouth*.acp` must load and name at least one sample. The test lists each project with the sample
//! it names, loads the project, and loads that sample. The sample ids mirror the projects' `Filename` lines; a project that
//! changes its sample moves this list with it.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronOutpostSouthAmbience : LF_Test
{
	static const ResourceName SURF_PROJECT = "{5836D8683B0B83FA}Sounds/Ambience/Outposts/Atmosphere_OutpostSouthSurf.acp";
	static const ResourceName SURF_SAMPLE = "{A30F92F12676DB02}Sounds/Ambience/Samples/Atmosphere_HarborDay_LP.wav";
	static const ResourceName RADIO_PROJECT = "{9D7D379717E8BBC0}Sounds/Ambience/Outposts/Atmosphere_OutpostSouthRadio.acp";
	static const ResourceName RADIO_SAMPLE = "{0813E5D42B7F2CFF}Sounds/Ambience/Outposts/Samples/Atmosphere_OutpostRadio_LP.wav";
	static const ResourceName FIRE_PROJECT = "{28AA77659A6E9065}Sounds/Ambience/Outposts/Atmosphere_OutpostSouthFire.acp";
	static const ResourceName FIRE_SAMPLE = "{A4E2E5E4ED1A0024}Sounds/Ambience/Outposts/Samples/Atmosphere_OutpostFire_LP.wav";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/outpost-south-ambience";
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckProject(LF_TestContext ctx, ResourceName project, ResourceName sample, string label)
	{
		Resource resource = null;
		if (!RedProof())
			resource = Resource.Load(project);

		ctx.True(resource && resource.IsValid(), label + " project resolves");

		Resource wav = Resource.Load(sample);
		ctx.True(wav && wav.IsValid(), label + " names a sample that loads");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		CheckProject(ctx, SURF_PROJECT, SURF_SAMPLE, "south surf");
		CheckProject(ctx, RADIO_PROJECT, RADIO_SAMPLE, "south radio");
		CheckProject(ctx, FIRE_PROJECT, FIRE_SAMPLE, "south fire");
	}
}
