using UnrealBuildTool;
using System.Collections.Generic;

public class LastLightkeepersEditorTarget : TargetRules
{
    public LastLightkeepersEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        // V8, 2026-12-12. Packaging on 5.9 refused V7: the Game target shares a
        // build environment with the engine's prebuilt UnrealGame, and V7's
        // IncludeTestsFolder = true now differs from 5.9's default of false -
        // "This is not allowed, as LastLightkeepers has build products in common
        // with UnrealGame." V8 adopts the new default instead of forcing the old
        // one, which is the fix UBT itself recommends first.
        //
        // The exclusion is for folders named Tests at the root of a MODULE or
        // target. This project's automation tests live in Source/LLK/Private/Tests,
        // which is not a module root, so they should still compile - verified by
        // rebuilding and re-running the suite rather than by reading that rule.
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new string[] { "LLK", "LLKEditor" });
    }
}
