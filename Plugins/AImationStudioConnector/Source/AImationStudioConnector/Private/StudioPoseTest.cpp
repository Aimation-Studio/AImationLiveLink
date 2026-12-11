#include "StudioPose.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimationStudioPoseTest, "AImation.LiveLink.StudioPose",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAimationStudioPoseTest::RunTest(const FString& Parameters)
{
    const Aimation::FStudioSkeleton Rig;
    const auto& Names = Rig.GetNames();
    const auto& Parents = Rig.GetParents();
    TestEqual(TEXT("Studio mannequin bone count"), Names.Num(), 65);
    TestEqual(TEXT("One parent per bone"), Parents.Num(), Names.Num());
    if (Names.Num() != 65 || Parents.Num() != 65)
    {
        return false;
    }

    // Reverse the wire order and include two namespace components on every joint.
    TArray<FString> Bones;
    for (int32 I = Names.Num() - 1; I >= 0; --I)
    {
        TestTrue(TEXT("Parent precedes child"), I == 0 ? Parents[I] == INDEX_NONE : Parents[I] >= 0 && Parents[I] < I);
        const TCHAR* Position = I == 0 ? TEXT("1,2,3") : TEXT("1,2.1,3");
        const TCHAR* Rotation = I == 1 ? TEXT("0.5,0.5,0.5,0.5") : TEXT("1,0,0,0");
        Bones.Add(FString::Printf(
            TEXT("{\"name\":\"take:rig:%s\",\"local_rotation_wxyz\":[%s],\"world_position_m\":[%s]}"),
            *Names[I].ToString(), Rotation, Position));
    }

    const FString Pose = FString::Printf(TEXT("{\"ok\":true,\"frame\":30,\"bones\":[%s]}"), *FString::Join(Bones, TEXT(",")));
    TArray<FTransform> Local;
    int32 Frame = INDEX_NONE;
    if (!TestTrue(TEXT("Complete pose"), Rig.Decode(Pose, Frame, Local)))
    {
        return false;
    }

    TestEqual(TEXT("Frame metadata"), Frame, 30);
    TestTrue(TEXT("Axis and meter conversion"), Local[0].GetTranslation().Equals(FVector(100, 300, 200)));
    TestTrue(TEXT("Parent-local offset"), Local[1].GetTranslation().Equals(FVector(0, -10, 0), 0.0001));
    TestTrue(TEXT("Child rotation"), Local[1].GetRotation().Equals(FQuat(-0.5, 0.5, -0.5, 0.5)));
    TestTrue(TEXT("Scrub backwards"), Rig.Decode(Pose.Replace(TEXT(":30,"), TEXT(":0,")), Frame, Local));
    TestEqual(TEXT("Frame zero"), Frame, 0);

    TestFalse(TEXT("Unknown rig"), Rig.Decode(Pose.Replace(TEXT("rig:Hips"), TEXT("rig:Pelvis")), Frame, Local));
    TestFalse(TEXT("Duplicate bone"), Rig.Decode(Pose.Replace(TEXT("rig:Hips"), TEXT("rig:Head")), Frame, Local));
    TestFalse(TEXT("Zero quaternion"), Rig.Decode(Pose.Replace(TEXT("1,0,0,0"), TEXT("0,0,0,0")), Frame, Local));
    TestFalse(TEXT("Short vector"), Rig.Decode(Pose.Replace(TEXT("1,2,3"), TEXT("1,2")), Frame, Local));
    TestFalse(TEXT("Missing bones"), Rig.Decode(TEXT("{\"ok\":true,\"frame\":5,\"bones\":[]}"), Frame, Local));
    TestFalse(TEXT("Studio error"), Rig.Decode(TEXT("{\"ok\":false}"), Frame, Local));
    TestEqual(TEXT("Failed decode leaves output untouched"), Frame, 0);
    TestEqual(TEXT("No partial pose"), Local.Num(), 65);
    return true;
}

#endif
