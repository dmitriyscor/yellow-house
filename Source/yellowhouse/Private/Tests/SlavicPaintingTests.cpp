#include "SlavicPaintingPuzzle.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "SlavicPickup.h"
#include "SlavicPlayerController.h"

namespace
{
    /** These are set per instance in the level, so the test writes them the way the editor does. */
    template <typename PropertyType, typename ValueType>
    void SetValue(UObject& Object, const TCHAR* Name, const ValueType& Value)
    {
        FindFProperty<PropertyType>(Object.GetClass(), Name)->SetPropertyValue_InContainer(&Object, Value);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicPaintingPuzzleTest, "YellowHouse.Slavic.PaintingPuzzle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicPaintingPuzzleTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    // The game's controller, because its Item Catalog defines the paintings.
    UClass* ControllerClass = LoadClass<ASlavicPlayerController>(nullptr,
        TEXT("/Game/FirstPerson/BP_SlavicController.BP_SlavicController_C"));
    ASlavicPlayerController* Controller = World->SpawnActor<ASlavicPlayerController>(ControllerClass);
    ASlavicPaintingPuzzle* Puzzle = World->SpawnActor<ASlavicPaintingPuzzle>();
    if (!TestNotNull(TEXT("Controller"), Controller) || !TestNotNull(TEXT("Puzzle"), Puzzle))
    {
        return false;
    }

    const FName Ids[] = {TEXT("13"), TEXT("14"), TEXT("15"), TEXT("16")};
    TArray<ASlavicPickup*> Paintings;
    TArray<ASlavicPaintingSlot*> Slots;
    for (int32 Index = 0; Index < 4; ++Index)
    {
        Paintings.Add(World->SpawnActor<ASlavicPickup>());
        SetValue<FNameProperty>(*Paintings[Index], TEXT("ItemId"), Ids[Index]);
        Slots.Add(World->SpawnActor<ASlavicPaintingSlot>());
        SetValue<FNameProperty>(*Slots[Index], TEXT("PaintingItemId"), Ids[Index]);
        SetValue<FBoolProperty>(*Slots[Index], TEXT("bSolutionUpsideDown"), Index == 0 || Index == 3);
    }
    Puzzle->SetSlots(Slots);

    const auto FinishTurn = [](ASlavicPaintingSlot* Slot)
    {
        for (int32 Frame = 0; Frame < 200 && Slot->IsActorTickEnabled(); ++Frame)
        {
            Slot->Tick(0.02f);
        }
    };

    FSlavicInventoryItem Flashlight;
    Flashlight.ItemId = TEXT("Flashlight");
    Controller->AddOrUpdateInventoryItem(Flashlight);
    TestFalse(TEXT("A painting that is not carried cannot be hung"), Slots[0]->TryHangPainting(*Controller));
    TestFalse(TEXT("An empty slot cannot be turned"), Slots[0]->TurnPainting());

    TestTrue(TEXT("The first painting is picked up"), Paintings[0]->TryPickUp(*Controller));
    TestTrue(TEXT("It leaves the level"), Paintings[0]->IsHidden() && !Paintings[0]->GetActorEnableCollision());
    TestTrue(TEXT("The second painting is picked up"), Paintings[1]->TryPickUp(*Controller));
    TestFalse(TEXT("A full inventory rejects the third"), Paintings[2]->TryPickUp(*Controller));
    TestFalse(TEXT("The third stays in the level"), Paintings[2]->IsPickedUp() || Paintings[2]->IsHidden());
    const FSlavicInventoryItem& Item = Controller->GetInventoryItems().Last();
    TestTrue(TEXT("The catalog entry is complete"),
        !Item.DisplayName.IsEmpty() && !Item.Description.IsEmpty() && Item.Icon);

    // Throwing a painting away must not make the puzzle impossible.
    Controller->MoveInventorySelection(1);
    TestTrue(TEXT("A painting can be discarded"), Controller->DiscardSelectedInventoryItem());
    TestFalse(TEXT("It returns to where it was found"), Paintings[0]->IsPickedUp() || Paintings[0]->IsHidden());
    TestTrue(TEXT("The other painting is still carried"), Paintings[1]->IsPickedUp());
    TestTrue(TEXT("It can be picked up again"), Paintings[0]->TryPickUp(*Controller));

    TestFalse(TEXT("A slot rejects a different painting"), Slots[2]->TryHangPainting(*Controller));
    TestTrue(TEXT("The first painting is hung"), Slots[0]->TryHangPainting(*Controller));
    TestTrue(TEXT("The second painting is hung"), Slots[1]->TryHangPainting(*Controller));
    TestEqual(TEXT("Hanging frees the inventory"), Controller->GetInventoryItemCount(), 1);
    TestTrue(TEXT("A hung painting stays out of the level"), Paintings[0]->IsPickedUp() && Paintings[1]->IsPickedUp());
    TestFalse(TEXT("Paintings are hung upright"), Slots[0]->IsUpsideDown());

    TestTrue(TEXT("The first is turned"), Slots[0]->TurnPainting());
    TestFalse(TEXT("A turning painting cannot be turned again"), Slots[0]->TurnPainting());
    FinishTurn(Slots[0]);
    TestTrue(TEXT("One turn leaves it upside down"), Slots[0]->IsUpsideDown());

    Paintings[2]->TryPickUp(*Controller);
    Paintings[3]->TryPickUp(*Controller);
    TestTrue(TEXT("The third painting is hung"), Slots[2]->TryHangPainting(*Controller));
    Slots[3]->TurnPainting();
    TestFalse(TEXT("Three paintings do not solve it"), Puzzle->IsSolved());
    TestTrue(TEXT("The fourth painting is hung"), Slots[3]->TryHangPainting(*Controller));
    TestFalse(TEXT("The fourth is still upright"), Puzzle->IsSolved());

    // The second painting can be turned too, and then the pattern is wrong.
    Slots[1]->TurnPainting();
    FinishTurn(Slots[1]);
    Slots[3]->TurnPainting();
    FinishTurn(Slots[3]);
    TestFalse(TEXT("A wrong second painting blocks it"), Puzzle->IsSolved());
    Slots[1]->TurnPainting();
    TestFalse(TEXT("It is not solved during a turn"), Puzzle->IsSolved());
    FinishTurn(Slots[1]);
    TestFalse(TEXT("A second turn puts it upright"), Slots[1]->IsUpsideDown());
    TestTrue(TEXT("First and fourth upside down solve it"), Puzzle->IsSolved());
    TestFalse(TEXT("A solved puzzle is locked"), Slots[0]->TurnPainting());
    return true;
}

#endif
