#include "SlavicTabMenuWidget.h"

#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "SlavicCharacter.h"
#include "SlavicChestWidget.h"
#include "SlavicPlayerController.h"
#include "SlavicPuzzle.h"
#include "SlavicPuzzleWidget.h"

namespace
{
    const FName FlashlightItemId(TEXT("Flashlight"));
    const FName NumericFlashlightItemId(TEXT("1"));
    const FName HealItemId(TEXT("12"));

    int32 FindItem(const TArray<FSlavicInventoryItem>& Items, FName ItemId)
    {
        return Items.IndexOfByPredicate([ItemId](const FSlavicInventoryItem& Item) { return Item.ItemId == ItemId; });
    }
}

ASlavicPlayerController::ASlavicPlayerController()
{
    FSlavicInventoryItem& Flashlight = InventoryItems.AddDefaulted_GetRef();
    Flashlight.ItemId = FlashlightItemId;
    Flashlight.DisplayName = NSLOCTEXT("SlavicInventory", "FlashlightName", "Flashlight");
    Flashlight.Description = NSLOCTEXT("SlavicInventory", "FlashlightDescription",
        "A mechanical flashlight. Wind the lever to charge it.");
}

void ASlavicPlayerController::BeginPlay()
{
    if (!TryPickUpInventoryItem(FlashlightItemId) && !TryPickUpInventoryItem(NumericFlashlightItemId))
    {
        AddOrUpdateInventoryItem(GetDefault<ASlavicPlayerController>()->InventoryItems[0]);
    }
    Super::BeginPlay();
}

void ASlavicPlayerController::ToggleTabMenu()
{
    ToggleTabMenuPage(ESlavicTabMenuPage::Inventory);
}

void ASlavicPlayerController::ToggleNotebook()
{
    ToggleTabMenuPage(ESlavicTabMenuPage::Notebook);
}

void ASlavicPlayerController::ToggleTabMenuPage(ESlavicTabMenuPage Page)
{
    if (IsTabMenuOpen())
    {
        if (TabMenuPage == Page)
        {
            CloseTabMenu();
        }
        else
        {
            SetTabMenuPage(Page);
        }
        return;
    }

    if (!TabMenuWidgetClass || !CanOpenMenu())
    {
        return;
    }

    TabMenuPage = Page;
    USlavicTabMenuWidget* Widget = CreateWidget<USlavicTabMenuWidget>(this, TabMenuWidgetClass);
    TabMenuWidget = Widget;
    if (!Widget || !Widget->AddToPlayerScreen(20))
    {
        TabMenuWidget = nullptr;
        return;
    }
    if (TabMenuWidget != Widget)
    {
        return;
    }

    FocusMenu(*Widget);
    RefreshTabMenu();
}

bool ASlavicPlayerController::CanOpenMenu() const
{
    // Menu System Pro keeps the world running while its pause screen owns the cursor.
    return IsLocalController() && GetLocalPlayer() && GetPawn() && !bShowMouseCursor && !IsPaused();
}

void ASlavicPlayerController::FocusMenu(UUserWidget& Widget)
{
    FlushPressedKeys();
    bShowMouseCursor = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(Widget.TakeWidget());
    SetInputMode(InputMode);
}

void ASlavicPlayerController::ReturnToGame()
{
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
    FlushPressedKeys();
}

void ASlavicPlayerController::OpenChest(TSubclassOf<USlavicChestWidget> WidgetClass)
{
    if (!WidgetClass || !CanOpenMenu())
    {
        return;
    }

    ChestWidget = CreateWidget<USlavicChestWidget>(this, WidgetClass);
    if (!ChestWidget || !ChestWidget->AddToPlayerScreen(20))
    {
        ChestWidget = nullptr;
        return;
    }

    // The slots must exist before the widget passes focus to the first one.
    RefreshChest();
    FocusMenu(*ChestWidget);
}

void ASlavicPlayerController::CloseChest()
{
    if (ChestWidget)
    {
        USlavicChestWidget* Widget = ChestWidget;
        ChestWidget = nullptr;
        Widget->RemoveFromParent();
        ReturnToGame();
    }
}

void ASlavicPlayerController::OpenPuzzle(ASlavicPuzzle& Puzzle)
{
    if (!CanOpenMenu())
    {
        return;
    }

    PuzzleWidget = CreateWidget<USlavicPuzzleWidget>(this);
    if (!PuzzleWidget || !PuzzleWidget->AddToPlayerScreen(20))
    {
        PuzzleWidget = nullptr;
        return;
    }

    PuzzleWidget->SetPuzzle(Puzzle);
    Puzzle.SetPuzzleOpen(true);
    SetViewTargetWithBlend(&Puzzle, 0.5f, VTBlend_Cubic);
    FocusMenu(*PuzzleWidget);
}

void ASlavicPlayerController::ClosePuzzle()
{
    if (!PuzzleWidget)
    {
        return;
    }

    USlavicPuzzleWidget* Widget = PuzzleWidget;
    PuzzleWidget = nullptr;
    if (ASlavicPuzzle* Puzzle = Widget->GetPuzzle())
    {
        Puzzle->SetPuzzleOpen(false);
    }
    Widget->RemoveFromParent();
    if (APawn* ViewedPawn = GetPawn())
    {
        SetViewTargetWithBlend(ViewedPawn, 0.4f, VTBlend_Cubic);
    }
    ReturnToGame();
}

void ASlavicPlayerController::CloseTabMenu()
{
    if (!TabMenuWidget)
    {
        return;
    }

    USlavicTabMenuWidget* Widget = TabMenuWidget;
    TabMenuWidget = nullptr;
    Widget->RemoveFromParent();
    ReturnToGame();
}

void ASlavicPlayerController::SetTabMenuPage(ESlavicTabMenuPage Page)
{
    if (TabMenuPage != Page)
    {
        TabMenuPage = Page;
        RefreshTabMenu();
    }
}

void ASlavicPlayerController::MoveInventorySelection(int32 Steps)
{
    const int32 Count = OwnedInventoryItems.Num();
    if (Count < 2 || TabMenuPage != ESlavicTabMenuPage::Inventory)
    {
        return;
    }

    const int32 NextIndex = static_cast<int32>(
        ((static_cast<int64>(SelectedInventoryIndex) + Steps) % Count + Count) % Count);
    if (SelectedInventoryIndex != NextIndex)
    {
        SelectedInventoryIndex = NextIndex;
        RefreshTabMenu();
    }
}

bool ASlavicPlayerController::GetInventoryItemAtOffset(int32 Offset, FSlavicInventoryItem& Item) const
{
    const int32 Count = OwnedInventoryItems.Num();
    // The right preview already represents the other item in a two-item wheel.
    if (Count == 0 || (Count == 1 && Offset != 0) || (Count == 2 && Offset == -1))
    {
        Item = FSlavicInventoryItem();
        return false;
    }

    const int32 Index = static_cast<int32>(
        ((static_cast<int64>(SelectedInventoryIndex) + Offset) % Count + Count) % Count);
    Item = OwnedInventoryItems[Index];
    return true;
}

bool ASlavicPlayerController::AddOrUpdateInventoryItem(const FSlavicInventoryItem& Item)
{
    if (Item.ItemId.IsNone())
    {
        return false;
    }

    if (const int32 OwnedIndex = FindItem(OwnedInventoryItems, Item.ItemId); OwnedIndex != INDEX_NONE)
    {
        OwnedInventoryItems[OwnedIndex] = Item;
    }
    else if (const int32 StoredIndex = FindItem(StoredItems, Item.ItemId); StoredIndex != INDEX_NONE)
    {
        StoredItems[StoredIndex] = Item;
    }
    else
    {
        return AddCarriedItem(Item);
    }
    RefreshTabMenu();
    RefreshChest();
    return true;
}

bool ASlavicPlayerController::TryPickUpInventoryItem(FName ItemId)
{
    if (ItemId.IsNone() || (ItemId != HealItemId &&
        (FindItem(OwnedInventoryItems, ItemId) != INDEX_NONE || FindItem(StoredItems, ItemId) != INDEX_NONE)))
    {
        return false;
    }

    const int32 Definition = FindItem(InventoryItems, ItemId);
    return Definition != INDEX_NONE && AddCarriedItem(InventoryItems[Definition]);
}

bool ASlavicPlayerController::AddCarriedItem(const FSlavicInventoryItem& Item)
{
    if (OwnedInventoryItems.Num() >= InventoryCapacity)
    {
        return false;
    }

    OwnedInventoryItems.Add(Item);
    RefreshTabMenu();
    RefreshChest();
    return true;
}

bool ASlavicPlayerController::DiscardSelectedInventoryItem()
{
    if (!OwnedInventoryItems.IsValidIndex(SelectedInventoryIndex))
    {
        return false;
    }

    const FName ItemId = OwnedInventoryItems[SelectedInventoryIndex].ItemId;
    RemoveOwnedInventoryItemAt(SelectedInventoryIndex);
    OnInventoryItemDiscarded.Broadcast(ItemId);
    return true;
}

bool ASlavicPlayerController::RemoveInventoryItem(FName ItemId)
{
    const int32 Index = FindItem(OwnedInventoryItems, ItemId);
    if (Index == INDEX_NONE)
    {
        return false;
    }

    RemoveOwnedInventoryItemAt(Index);
    return true;
}

bool ASlavicPlayerController::StoreInventoryItem(FName ItemId)
{
    const int32 Index = FindItem(OwnedInventoryItems, ItemId);
    if (Index == INDEX_NONE)
    {
        return false;
    }

    StoredItems.Add(OwnedInventoryItems[Index]);
    RemoveOwnedInventoryItemAt(Index);
    return true;
}

void ASlavicPlayerController::RemoveOwnedInventoryItemAt(int32 Index)
{
    OwnedInventoryItems.RemoveAt(Index);
    if (SelectedInventoryIndex > Index || SelectedInventoryIndex == OwnedInventoryItems.Num())
    {
        SelectedInventoryIndex = FMath::Max(SelectedInventoryIndex - 1, 0);
    }

    ASlavicCharacter* SlavicPawn = Cast<ASlavicCharacter>(GetPawn());
    if (SlavicPawn && SlavicPawn->IsFlashlightEquipped() && !IsCarryingFlashlight())
    {
        SlavicPawn->ToggleFlashlight();
    }
    RefreshTabMenu();
    RefreshChest();
}

bool ASlavicPlayerController::TakeStoredItem(FName ItemId)
{
    const int32 Index = FindItem(StoredItems, ItemId);
    if (Index == INDEX_NONE || OwnedInventoryItems.Num() >= InventoryCapacity)
    {
        return false;
    }

    OwnedInventoryItems.Add(StoredItems[Index]);
    StoredItems.RemoveAt(Index);
    RefreshTabMenu();
    RefreshChest();
    return true;
}

bool ASlavicPlayerController::IsCarryingFlashlight() const
{
    return FindItem(OwnedInventoryItems, FlashlightItemId) != INDEX_NONE ||
        FindItem(OwnedInventoryItems, NumericFlashlightItemId) != INDEX_NONE;
}

bool ASlavicPlayerController::GetFlashlightStatus(float& ChargeFraction) const
{
    ChargeFraction = 0.0f;
    const ASlavicCharacter* SlavicPawn = Cast<ASlavicCharacter>(GetPawn());
    return IsCarryingFlashlight() && SlavicPawn && SlavicPawn->GetInventoryFlashlightCharge(ChargeFraction);
}

void ASlavicPlayerController::RefreshTabMenu()
{
    if (TabMenuWidget)
    {
        TabMenuWidget->OnTabMenuUpdated();
    }
}

void ASlavicPlayerController::RefreshChest()
{
    if (ChestWidget)
    {
        ChestWidget->Refresh();
    }
}

USlavicTabMenuWidget::USlavicTabMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
}

FReply USlavicTabMenuWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    ASlavicPlayerController* Controller = GetOwningPlayer<ASlavicPlayerController>();
    if (Controller && Controller->IsTabMenuOpen())
    {
        const FKey Key = InKeyEvent.GetKey();
        if (Key == EKeys::Tab || Key == EKeys::N || Key == EKeys::Escape)
        {
            if (InKeyEvent.IsRepeat())
            {
                return FReply::Handled();
            }
            if (Key == EKeys::Tab)
            {
                Controller->ToggleTabMenu();
            }
            else if (Key == EKeys::N)
            {
                Controller->ToggleNotebook();
            }
            else
            {
                Controller->CloseTabMenu();
            }
            return FReply::Handled();
        }

        if (Controller->GetTabMenuPage() == ESlavicTabMenuPage::Inventory &&
            (Key == EKeys::Left || Key == EKeys::Right))
        {
            Controller->MoveInventorySelection(Key == EKeys::Left ? -1 : 1);
            return FReply::Handled();
        }
    }

    return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
