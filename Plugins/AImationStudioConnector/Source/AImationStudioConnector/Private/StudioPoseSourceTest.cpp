#include "AimationStudioLiveLinkLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ILiveLinkSource.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAimationStudioSourceTest, "AImation.LiveLink.Preset",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAimationStudioSourceTest::RunTest(const FString& Parameters)
{
    const auto* Factory = GetDefault<UAimationStudioPoseSourceFactory>();
    for (const TCHAR* Invalid : { TEXT(""), TEXT("0"), TEXT("1023"), TEXT("65536"), TEXT("47615/path"),
                                 TEXT("192.0.2.1:47615"), TEXT("-1"), TEXT("4295014911") })
    {
        TestFalse(TEXT("Reject invalid preset"), Factory->CreateSource(Invalid).IsValid());
    }

    for (const TCHAR* Port : { TEXT("1024"), TEXT("47615"), TEXT("65535") })
    {
        const auto Source = Factory->CreateSource(Port);
        if (!TestTrue(TEXT("Restore source from preset"), Source.IsValid()))
        {
            return false;
        }
        TestEqual(TEXT("Loopback only"), Source->GetSourceMachineName().ToString(), FString(TEXT("127.0.0.1:")) + Port);
        TestFalse(TEXT("No connection before first pose"), Source->IsSourceStillValid());
        TestTrue(TEXT("Shutdown"), Source->RequestSourceShutdown());
        TestTrue(TEXT("Repeated shutdown"), Source->RequestSourceShutdown());
    }
    return true;
}

#endif
