using UnrealBuildTool;

public class GolemOnline : ModuleRules
{
	public GolemOnline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GolemCore", "DeveloperSettings" });

		// The engine's platform-neutral session layer. No platform module (Steam and the like) belongs here:
		// a platform gets a module of its own that registers a session backend (Docs/DEV_MILESTONES.md).
		PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "OnlineSubsystemUtils" });
	}
}
