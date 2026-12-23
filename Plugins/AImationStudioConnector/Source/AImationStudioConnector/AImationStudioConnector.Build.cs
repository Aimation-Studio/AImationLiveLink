// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class AImationStudioConnector : ModuleRules
{
    public AImationStudioConnector(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "LiveLinkInterface", "Slate", "SlateCore",
            "JsonUtilities", "Json", "nlohmann_json", "WebSockets"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "UnrealEd", "InputCore", "HTTP", "Networking"
        });
    }
}
