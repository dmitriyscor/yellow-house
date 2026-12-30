#include "SlavicDoor.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetCompilingManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SlavicCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicDoorTest, "YellowHouse.Slavic.Door",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicDoorTest::RunTest(const FString& Parameters)
{
    UClass* DoorClass = LoadClass<ASlavicDoor>(nullptr, TEXT("/Game/Interactables/FirstPerson/BP_Door.BP_Door_C"));
    if (!TestNotNull(TEXT("BP_Door"), DoorClass))
    {
        return false;
    }

    // The leaf has no collision while its mesh is still compiling.
    FAssetCompilingManager::Get().FinishAllCompilation();

    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        GEngine->DestroyWorldContext(World);
        World->DestroyWorld(false);
    };
    // Interact is a Blueprint event, and those only run once the world's actors are initialized.
    World->InitializeActorsForPlay(FURL());

    // Placed turned, like the doors on the map.
    const FTransform Placement(FRotator(0.0, 90.0, 0.0), FVector(100.0, 200.0, 0.0));
    ASlavicDoor* Door = World->SpawnActor<ASlavicDoor>(DoorClass, Placement);
    ACharacter* Player = World->SpawnActor<ACharacter>();
    if (!TestNotNull(TEXT("Door"), Door) || !TestNotNull(TEXT("Player"), Player))
    {
        return false;
    }
    Door->DispatchBeginPlay();

    const auto Place = [&](ACharacter* Pawn, double X, double Y)
    {
        Pawn->SetActorLocation(Placement.TransformPosition(FVector(X, Y, 100.0)), false, nullptr,
            ETeleportType::TeleportPhysics);
    };
    const auto Run = [World](float Seconds)
    {
        for (float Time = 0.0f; Time < Seconds; Time += 1.0f / 60.0f)
        {
            ++GFrameCounter;
            World->Tick(LEVELTICK_All, 1.0f / 60.0f);
        }
    };

    Place(Player, 120.0, -50.0);
    Door->Interact(Player);
    Run(0.1f);
    TestEqual(TEXT("The knob turns before the leaf moves"), Door->GetDoorAngle(), 0.0f);
    Run(0.5f);
    TestTrue(TEXT("The leaf swings away from a player in front"), Door->GetDoorAngle() < -5.0f && Door->GetDoorAngle() > -80.0f);
    Run(5.0f);
    TestEqual(TEXT("The door opens fully"), Door->GetDoorAngle(), -88.0f);
    TestTrue(TEXT("The leaf really turned"),
        FMath::IsNearlyEqual(FRotator::NormalizeAxis(Door->GetActorRotation().Yaw), 2.0, 0.01));
    Door->Interact(Player);
    Run(0.5f);
    TestTrue(TEXT("Closing takes time"), Door->GetDoorAngle() < -30.0f);
    Run(5.0f);
    TestTrue(TEXT("The door closes"), Door->IsClosed());

    Place(Player, -120.0, -50.0);
    Door->Interact(Player);
    Run(0.6f);
    const float Halfway = Door->GetDoorAngle();
    TestTrue(TEXT("The leaf swings away from a player behind"), Halfway > 5.0f);
    Door->Interact(Player);
    Run(5.0f);
    TestTrue(TEXT("Interacting halfway closes the door again"), Door->IsClosed());

    // Someone stands behind the door.
    ACharacter* Blocker = World->SpawnActor<ACharacter>();
    Place(Blocker, 70.0, -50.0);
    Door->Interact(Player);
    Run(5.0f);
    const float Blocked = Door->GetDoorAngle();
    TestTrue(TEXT("The leaf stops at a pawn"), Blocked > 5.0f && Blocked < 60.0f);
    Door->Interact(Player);
    Run(5.0f);
    TestTrue(TEXT("A blocked door can be closed"), Door->IsClosed());

    Blocker->Destroy();
    Door->Interact(Player);
    Run(5.0f);
    Place(Player, 0.0, -50.0);
    Door->Interact(Player);
    Run(5.0f);
    TestTrue(TEXT("The door does not close through a player in the doorway"), Door->GetDoorAngle() > 20.0f);

    // The blocked door opens again first, then closes.
    Place(Player, -120.0, -50.0);
    Door->Interact(Player);
    Run(5.0f);
    Door->Interact(Player);
    Run(5.0f);
    ASlavicCharacter* Runner = World->SpawnActor<ASlavicCharacter>();
    if (!TestTrue(TEXT("The door is closed again"), Door->IsClosed()) || !TestNotNull(TEXT("Runner"), Runner))
    {
        return false;
    }
    Place(Player, -400.0, -50.0);
    Place(Runner, -120.0, -50.0);
    Runner->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Runner->GetCharacterMovement()->Velocity = FVector(150.0, 0.0, 0.0);
    Runner->ApplyMoveInput(FVector2D(0.0, 1.0));
    Runner->RequestSprint();
    TestTrue(TEXT("The runner sprints"), Runner->IsSprinting());
    Door->Interact(Runner);
    Run(0.35f);
    TestTrue(TEXT("A sprinting character throws the door open"), Door->GetDoorAngle() > 75.0f);
    return true;
}

#endif
