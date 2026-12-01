// red-proof: 2026-12-01 (#5667), `tools\cli test --no-build --red LF_Test_EveronPrisonAmbience`: see the RED-OK line in the PR. RedProof() skips the project load, so each `project resolves` assertion fails (PA, gate buzzer, laundry).
//! #5667 (DT-14): the Correctional Center has its own sound bed: a distant PA in the yard, a gate buzzer and the laundry
//! machines. Each `Atmosphere_Prison*.acp` must load and name a sample that loads. The sample ids mirror the projects'
//! `Filename` lines; a project that changes its sample moves this list with it.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronPrisonAmbience : LF_Test
{
	static const ResourceName PA_PROJECT = "{16D9ACE2DF153A82}Sounds/Ambience/Prison/Atmosphere_PrisonPa.acp";
	static const ResourceName PA_SAMPLE = "{208ECC43ECE0E553}Sounds/Ambience/Prison/Samples/Atmosphere_PrisonPa_LP.wav";
	static const ResourceName BUZZER_PROJECT = "{3418FDD0AA3A1729}Sounds/Ambience/Prison/Atmosphere_PrisonBuzzer.acp";
	static const ResourceName BUZZER_SAMPLE = "{1F9C425C4718214C}Sounds/Ambience/Prison/Samples/Atmosphere_PrisonBuzzer_LP.wav";
	static const ResourceName LAUNDRY_PROJECT = "{5763DECA375F1922}Sounds/Ambience/Prison/Atmosphere_PrisonLaundry.acp";
	static const ResourceName LAUNDRY_SAMPLE = "{ED778FB7F8AF09CC}Sounds/Ambience/Prison/Samples/Atmosphere_PrisonLaundry_LP.wav";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/prison-ambience";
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
		CheckProject(ctx, PA_PROJECT, PA_SAMPLE, "yard PA");
		CheckProject(ctx, BUZZER_PROJECT, BUZZER_SAMPLE, "gate buzzer");
		CheckProject(ctx, LAUNDRY_PROJECT, LAUNDRY_SAMPLE, "laundry");
	}
}
