#include "SlavicPuzzle.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SlavicPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicPuzzleTest, "YellowHouse.Slavic.Puzzle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicPuzzleTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    // The game's controller, because its Item Catalog defines the centre piece.
    UClass* ControllerClass = LoadClass<ASlavicPlayerController>(nullptr,
        TEXT("/Game/FirstPerson/BP_SlavicController.BP_SlavicController_C"));
    ASlavicPlayerController* Controller = World->SpawnActor<ASlavicPlayerController>(ControllerClass);
    ASlavicPuzzle* Puzzle = World->SpawnActor<ASlavicPuzzle>();
    if (!TestNotNull(TEXT("Controller"), Controller) || !TestNotNull(TEXT("Puzzle"), Puzzle))
    {
        return false;
    }

    TSet<int32> Homes;
    for (int32 Index = 0; Index < ASlavicPuzzle::OuterPieceCount; ++Index)
    {
        Homes.Add(ASlavicPuzzle::GetHomeSlot(Index));
        TestTrue(TEXT("No outer slot is in the centre"),
            ASlavicPuzzle::GetSlotPosition(ASlavicPuzzle::GetHomeSlot(Index)).GetAbsMax() > 5.0);
        const float Tilt = FMath::Fmod(Puzzle->GetPieceYaw(Index), 90.0f);
        TestTrue(TEXT("Pieces start crooked"), Tilt >= 15.0f && Tilt <= 75.0f);
    }
    TestEqual(TEXT("Every home slot is unique"), Homes.Num(), ASlavicPuzzle::OuterPieceCount);

    TestFalse(TEXT("The centre piece is locked at first"), Puzzle->GrabPiece(ASlavicPuzzle::CenterPiece));
    TestFalse(TEXT("The centre piece cannot be taken at first"), Puzzle->TryTakeCenterPiece(*Controller));

    // A click turns left to the next right angle, and a right turn goes the other way.
    const float LowerAngle = 90.0f * FMath::FloorToInt(Puzzle->GetPieceYaw(0) / 90.0f);
    Puzzle->GrabPiece(0);
    Puzzle->Release();
    TestEqual(TEXT("A left turn finishes the partial angle"), Puzzle->GetPieceYaw(0), LowerAngle);
    Puzzle->Rotate(1);
    TestEqual(TEXT("A right turn is then 90 degrees"), Puzzle->GetPieceYaw(0), LowerAngle + 90.0f);

    // On the table a piece moves freely and keeps its angle.
    const float Crooked = Puzzle->GetPieceYaw(9);
    Puzzle->GrabPiece(9);
    Puzzle->DragTo(FVector2D(-20.3, 7.7));
    TestEqual(TEXT("A piece moves freely on the table"), Puzzle->GetPiecePosition(9), FVector2D(-20.3, 7.7));
    TestEqual(TEXT("It keeps its angle on the table"), Puzzle->GetPieceYaw(9), Crooked);

    // Entering the tray from the left puts even a wrong, crooked piece in the nearest slot.
    Puzzle->DragTo(FVector2D(-15.5, 3.1));
    TestEqual(TEXT("It enters the nearest edge slot"), Puzzle->GetHeldSlot(), 18);
    TestEqual(TEXT("It hovers exactly over the slot"), Puzzle->GetPiecePosition(9), ASlavicPuzzle::GetSlotPosition(18));
    TestEqual(TEXT("It turns to the nearest right angle"), Puzzle->GetPieceYaw(9), 90.0f * FMath::RoundToInt(Crooked / 90.0f));

    // Moving the cursor steps through the slots one at a time.
    TArray<int32> Visited;
    for (double X = -15.5; X <= 14.0; X += 0.25)
    {
        Puzzle->DragTo(FVector2D(X, 3.1));
        Visited.AddUnique(Puzzle->GetHeldSlot());
    }
    TestTrue(TEXT("Moving right visits each slot in turn"), Visited == TArray<int32>({18, 19, 20, 21, 22, 23}));
    Visited.Reset();
    for (double Y = 3.1; Y >= -14.0; Y -= 0.25)
    {
        Puzzle->DragTo(FVector2D(14.0, Y));
        Visited.AddUnique(Puzzle->GetHeldSlot());
    }
    TestTrue(TEXT("Moving up visits each slot in turn"), Visited == TArray<int32>({23, 17, 11, 5}));
    Puzzle->DragTo(FVector2D(10.2, -14.0));
    TestEqual(TEXT("A small move past the border keeps the slot"), Puzzle->GetHeldSlot(), 5);
    Puzzle->DragTo(FVector2D(9.0, -14.0));
    TestEqual(TEXT("A larger move changes it"), Puzzle->GetHeldSlot(), 4);
    Puzzle->DragTo(FVector2D(21.0, -14.0));
    TestEqual(TEXT("Leaving the tray frees the piece"), Puzzle->GetHeldSlot(), INDEX_NONE);
    TestEqual(TEXT("It follows the cursor again"), Puzzle->GetPiecePosition(9), FVector2D(21.0, -14.0));
    Puzzle->DragTo(ASlavicPuzzle::GetSlotPosition(20));
    Puzzle->Release();
    TestEqual(TEXT("A wrong piece may lie in any slot"), Puzzle->GetPieceSlot(9), 20);

    // Leaving drops the held piece in place without turning it.
    Puzzle->SetPuzzleOpen(true);
    Puzzle->GrabPiece(2);
    Puzzle->DragTo(FVector2D(30.0, 3.0));
    const float HeldYaw = Puzzle->GetPieceYaw(2);
    Puzzle->SetPuzzleOpen(false);
    TestEqual(TEXT("Leaving keeps the position"), Puzzle->GetPiecePosition(2), FVector2D(30.0, 3.0));
    TestEqual(TEXT("Leaving keeps the angle"), Puzzle->GetPieceYaw(2), HeldYaw);
    Puzzle->SetPuzzleOpen(true);
    const float SlotYaw = Puzzle->GetPieceYaw(9);
    Puzzle->GrabPiece(9);
    Puzzle->SetPuzzleOpen(false);
    TestEqual(TEXT("Leaving keeps the slot"), Puzzle->GetPieceSlot(9), 20);
    TestEqual(TEXT("Leaving keeps the angle in a slot"), Puzzle->GetPieceYaw(9), SlotYaw);
    Puzzle->SetPuzzleOpen(true);

    const auto PutHome = [Puzzle](int32 Index)
    {
        Puzzle->GrabPiece(Index);
        Puzzle->DragTo(ASlavicPuzzle::GetSlotPosition(ASlavicPuzzle::GetHomeSlot(Index)) + FVector2D(1.8, -1.8));
        for (int32 Turn = 0; Turn < 4 && !FMath::IsNearlyZero(FRotator::NormalizeAxis(Puzzle->GetPieceYaw(Index))); ++Turn)
        {
            Puzzle->Rotate(1);
        }
        Puzzle->Release();
    };

    // A right piece is not locked, and a click still turns it in its slot.
    PutHome(0);
    TestEqual(TEXT("The corner piece is home"), Puzzle->GetPieceSlot(0), 0);
    TestTrue(TEXT("A right piece can be picked up again"), Puzzle->GrabPiece(0));
    Puzzle->Release();
    TestEqual(TEXT("A click keeps it in the slot"), Puzzle->GetPieceSlot(0), 0);
    TestEqual(TEXT("A click turns it"), static_cast<float>(FRotator::NormalizeAxis(Puzzle->GetPieceYaw(0))), -90.0f);

    // Dropping on a taken slot trades places, from the table and between slots.
    const FVector2D From = Puzzle->GetPiecePosition(5);
    Puzzle->GrabPiece(5);
    Puzzle->DragTo(ASlavicPuzzle::GetSlotPosition(0));
    Puzzle->Release();
    TestEqual(TEXT("The new piece takes the slot"), Puzzle->GetPieceSlot(5), 0);
    TestEqual(TEXT("The old piece leaves the tray"), Puzzle->GetPieceSlot(0), INDEX_NONE);
    TestEqual(TEXT("The old piece goes where the new one was"), Puzzle->GetPiecePosition(0), From);
    Puzzle->GrabPiece(5);
    Puzzle->DragTo(ASlavicPuzzle::GetSlotPosition(20));
    Puzzle->Release();
    TestEqual(TEXT("Pieces in the tray trade slots"), Puzzle->GetPieceSlot(9), 0);
    TestEqual(TEXT("Both stay in the tray"), Puzzle->GetPieceSlot(5), 20);

    for (int32 Index = 0; Index < ASlavicPuzzle::OuterPieceCount; ++Index)
    {
        TestFalse(TEXT("Not solved early"), Puzzle->IsSolved());
        PutHome(Index);
    }
    TestTrue(TEXT("Solved with 32 pieces"), Puzzle->IsSolved());
    TestFalse(TEXT("The finished picture stays together"), Puzzle->GrabPiece(0));
    TestEqual(TEXT("Puzzle pieces never enter the inventory"), Controller->GetInventoryItemCount(), 0);

    TestTrue(TEXT("The centre piece unlocks"), Puzzle->GrabPiece(ASlavicPuzzle::CenterPiece));
    Puzzle->DragTo(FVector2D(3.0, 2.0));
    TestEqual(TEXT("It hovers over the hole"), Puzzle->GetPiecePosition(ASlavicPuzzle::CenterPiece), FVector2D::ZeroVector);
    Puzzle->Release();
    TestNotEqual(TEXT("The centre piece never fits"), Puzzle->GetPiecePosition(ASlavicPuzzle::CenterPiece), FVector2D::ZeroVector);
    Puzzle->GrabPiece(ASlavicPuzzle::CenterPiece);
    Puzzle->DragTo(FVector2D(0.0, 24.0));
    Puzzle->Release();
    TestEqual(TEXT("The centre piece can be moved away"), Puzzle->GetPiecePosition(ASlavicPuzzle::CenterPiece), FVector2D(0.0, 24.0));

    for (const TCHAR* Id : {TEXT("A"), TEXT("B"), TEXT("C")})
    {
        FSlavicInventoryItem Item;
        Item.ItemId = Id;
        Controller->AddOrUpdateInventoryItem(Item);
    }
    TestFalse(TEXT("A full inventory leaves the piece on the table"), Puzzle->TryTakeCenterPiece(*Controller));
    TestFalse(TEXT("The piece is still there"), Puzzle->IsCenterPieceTaken());
    Controller->StoreInventoryItem(TEXT("A"));
    TestTrue(TEXT("A free slot accepts the piece later"), Puzzle->TryTakeCenterPiece(*Controller));
    TestEqual(TEXT("The piece fills the slot"), Controller->GetInventoryItemCount(), 3);
    const FSlavicInventoryItem& Artifact = Controller->GetInventoryItems().Last();
    TestEqual(TEXT("The piece comes from the catalog"), Artifact.ItemId, FName(TEXT("5")));
    TestTrue(TEXT("The catalog entry is complete"),
        !Artifact.DisplayName.IsEmpty() && !Artifact.Description.IsEmpty() && Artifact.Icon);
    TestFalse(TEXT("The piece cannot be taken twice"), Puzzle->TryTakeCenterPiece(*Controller));
    return true;
}

#endif
