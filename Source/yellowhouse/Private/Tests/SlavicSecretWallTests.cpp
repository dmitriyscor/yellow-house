#include "SlavicSecretWall.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicSecretWallTest, "YellowHouse.Slavic.SecretWall",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicSecretWallTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    UClass* WallClass = LoadClass<ASlavicSecretWall>(nullptr,
        TEXT("/Game/Interactables/FirstPerson/BP_SecretWall.BP_SecretWall_C"));
    ASlavicSecretWall* Wall = World->SpawnActor<ASlavicSecretWall>(WallClass);
    if (!TestNotNull(TEXT("Wall"), Wall))
    {
        return false;
    }
    const auto Run = [Wall](float Seconds)
    {
        for (float Time = 0.0f; Time < Seconds && Wall->IsActorTickEnabled(); Time += 0.02f)
        {
            Wall->Tick(0.02f);
        }
    };

    Run(1.0f);
    TestEqual(TEXT("The wall starts closed"), Wall->GetAngle(), 0.0f);

    ACharacter* Pawn = World->SpawnActor<ACharacter>(FVector(60.0, 70.0, 100.0), FRotator::ZeroRotator);
    Wall->Open();
    Run(10.0f);
    TestTrue(TEXT("It starts to open"), Wall->GetAngle() > 1.0f);
    TestFalse(TEXT("It waits for a pawn in its way"), Wall->IsFullyOpen());
    Pawn->SetActorLocation(FVector(400.0, 400.0, 100.0));
    Run(10.0f);
    TestTrue(TEXT("It opens once the pawn leaves"), Wall->IsFullyOpen());
    TestFalse(TEXT("It stops at the end"), Wall->IsActorTickEnabled());
    return true;
}

#endif
