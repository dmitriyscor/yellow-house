#include "SlavicRetroSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicRetroPixelSizeTest, "YellowHouse.Slavic.RetroPixelSize",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicRetroPixelSizeTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("720p"), USlavicRetroSubsystem::GetPixelSize(720, 432), 2);
    TestEqual(TEXT("1080p"), USlavicRetroSubsystem::GetPixelSize(1080, 432), 3);
    TestEqual(TEXT("1440p"), USlavicRetroSubsystem::GetPixelSize(1440, 432), 3);
    TestEqual(TEXT("4K"), USlavicRetroSubsystem::GetPixelSize(2160, 432), 5);
    TestEqual(TEXT("A tiny window stays at native resolution"), USlavicRetroSubsystem::GetPixelSize(100, 432), 1);
    return true;
}

#endif
