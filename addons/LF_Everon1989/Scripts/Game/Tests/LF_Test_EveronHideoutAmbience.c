// red-proof: 2026-11-30 (#5324), `tools\cli test --no-build --red LF_Test_EveronHideoutAmbience`: see the RED-OK line in the PR. RedProof() skips the project load, so each `project resolves` assertion fails (bunker generator, barn kettle, barn radio, farm dog).
//! #5324 (HO-19): each hideout has a quiet sound bed: a generator hum in the bunker, a kettle and a radio murmur in the still
//! barn, a dog at the farm compound. Each `Atmosphere_Hideout*.acp` must load and name a sample that loads. The sample ids
//! mirror the projects' `Filename` lines; a project that changes its sample moves this list with it.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronHideoutAmbience : LF_Test
{
	static const ResourceName GENERATOR_PROJECT = "{63E9B1930C3C606A}Sounds/Ambience/Hideouts/Atmosphere_HideoutBunkerGenerator.acp";
	static const ResourceName GENERATOR_SAMPLE = "{073022BD2C3D2945}Sounds/Ambience/Outposts/Samples/Atmosphere_OutpostGenerator_LP.wav";
	static const ResourceName KETTLE_PROJECT = "{E689DE34BB40B25D}Sounds/Ambience/Hideouts/Atmosphere_HideoutKettle.acp";
	static const ResourceName KETTLE_SAMPLE = "{BAF07709993B71F3}Sounds/Ambience/Hideouts/Samples/Atmosphere_HideoutKettle_LP.wav";
	static const ResourceName RADIO_PROJECT = "{D34AE1E6B360C56E}Sounds/Ambience/Hideouts/Atmosphere_HideoutStillRadio.acp";
	static const ResourceName RADIO_SAMPLE = "{0813E5D42B7F2CFF}Sounds/Ambience/Outposts/Samples/Atmosphere_OutpostRadio_LP.wav";
	static const ResourceName DOG_PROJECT = "{4F065EB2DEE30ADD}Sounds/Ambience/Hideouts/Atmosphere_HideoutDog.acp";
	static const ResourceName DOG_SAMPLE = "{DC184EEFB16E9E33}Sounds/Ambience/Hideouts/Samples/Atmosphere_HideoutDog_LP.wav";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/hideout-ambience";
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
		CheckProject(ctx, GENERATOR_PROJECT, GENERATOR_SAMPLE, "bunker generator");
		CheckProject(ctx, KETTLE_PROJECT, KETTLE_SAMPLE, "barn kettle");
		CheckProject(ctx, RADIO_PROJECT, RADIO_SAMPLE, "barn radio");
		CheckProject(ctx, DOG_PROJECT, DOG_SAMPLE, "farm dog");
	}
}
