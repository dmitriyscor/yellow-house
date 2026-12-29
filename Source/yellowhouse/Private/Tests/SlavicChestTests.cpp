#include "SlavicPlayerController.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlavicChestStorageTest, "YellowHouse.Slavic.ChestStorage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSlavicChestStorageTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    ASlavicPlayerController* Controller = World->SpawnActor<ASlavicPlayerController>();
    if (!TestNotNull(TEXT("Controller"), Controller))
    {
        return false;
    }

    const auto AddItem = [Controller](const TCHAR* Id)
    {
        FSlavicInventoryItem Item;
        Item.ItemId = Id;
        return Controller->AddOrUpdateInventoryItem(Item);
    };
    AddItem(TEXT("Flashlight"));
    AddItem(TEXT("A"));
    AddItem(TEXT("B"));
    TestFalse(TEXT("A fourth item is rejected"), AddItem(TEXT("C")));

    TestFalse(TEXT("Unknown items cannot be stored"), Controller->StoreInventoryItem(TEXT("Missing")));
    TestTrue(TEXT("A carried item can be stored"), Controller->StoreInventoryItem(TEXT("A")));
    TestEqual(TEXT("Storing frees an inventory slot"), Controller->GetInventoryItemCount(), 2);
    TestEqual(TEXT("The item is in storage"), Controller->GetStoredItems().Num(), 1);

    TestTrue(TEXT("The freed slot accepts a new item"), AddItem(TEXT("C")));
    TestFalse(TEXT("A full inventory cannot take a stored item"), Controller->TakeStoredItem(TEXT("A")));
    TestEqual(TEXT("A failed take keeps the item stored"), Controller->GetStoredItems().Num(), 1);
    TestTrue(TEXT("Updating a stored item succeeds"), AddItem(TEXT("A")));
    TestEqual(TEXT("Updating a stored item does not duplicate it"), Controller->GetInventoryItemCount(), 3);

    TestTrue(TEXT("The flashlight can be stored"), Controller->StoreInventoryItem(TEXT("Flashlight")));
    TestFalse(TEXT("A stored flashlight is not carried"), Controller->IsCarryingFlashlight());
    TestFalse(TEXT("A stored flashlight cannot be picked up again"), Controller->TryPickUpInventoryItem(TEXT("Flashlight")));
    TestTrue(TEXT("The flashlight can be taken back"), Controller->TakeStoredItem(TEXT("Flashlight")));
    TestTrue(TEXT("The flashlight is carried again"), Controller->IsCarryingFlashlight());

    Controller->StoreInventoryItem(TEXT("Flashlight"));
    Controller->StoreInventoryItem(TEXT("B"));
    Controller->StoreInventoryItem(TEXT("C"));
    FSlavicInventoryItem Selected;
    TestFalse(TEXT("An empty inventory has no selection"), Controller->GetInventoryItemAtOffset(0, Selected));
    TestEqual(TEXT("Every item ends up in storage once"), Controller->GetStoredItems().Num(), 4);
    return true;
}

#endif
