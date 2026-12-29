#include "SlavicTabMenuWidget.h"

#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "SlavicCharacter.h"
#include "SlavicPlayerController.h"

ASlavicPlayerController::ASlavicPlayerController()
{
    FSlavicInventoryItem& Flashlight = InventoryItems.AddDefaulted_GetRef();
    Flashlight.ItemId = TEXT("Flashlight");
    Flashlight.DisplayName = NSLOCTEXT("SlavicInventory", "FlashlightName", "Flashlight");
    Flashlight.Description = NSLOCTEXT("SlavicInventory", "FlashlightDescription",
        "A mechanical flashlight. Wind the lever to charge it.");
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

    // Menu System Pro keeps the world running while its pause screen owns the cursor.
    if (!IsLocalController() || !GetLocalPlayer() || !GetPawn() || !TabMenuWidgetClass || bShowMouseCursor || IsPaused())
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

    FlushPressedKeys();
    bShowMouseCursor = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(Widget->TakeWidget());
    SetInputMode(InputMode);
    RefreshTabMenu();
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
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
    FlushPressedKeys();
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
    const int32 Count = InventoryItems.Num();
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
    const int32 Count = InventoryItems.Num();
    if (Count == 0)
    {
        Item = FSlavicInventoryItem();
        return false;
    }

    const int32 Index = static_cast<int32>(
        ((static_cast<int64>(SelectedInventoryIndex) + Offset) % Count + Count) % Count);
    Item = InventoryItems[Index];
    return true;
}

void ASlavicPlayerController::AddOrUpdateInventoryItem(const FSlavicInventoryItem& Item)
{
    if (Item.ItemId.IsNone())
    {
        return;
    }

    if (FSlavicInventoryItem* Existing = InventoryItems.FindByPredicate([&Item](const FSlavicInventoryItem& Entry)
        { return Entry.ItemId == Item.ItemId; }))
    {
        *Existing = Item;
    }
    else
    {
        InventoryItems.Add(Item);
    }
    RefreshTabMenu();
}

bool ASlavicPlayerController::GetFlashlightStatus(float& ChargeFraction) const
{
    ChargeFraction = 0.0f;
    const ASlavicCharacter* SlavicPawn = Cast<ASlavicCharacter>(GetPawn());
    return SlavicPawn && SlavicPawn->GetInventoryFlashlightCharge(ChargeFraction);
}

void ASlavicPlayerController::RefreshTabMenu()
{
    if (TabMenuWidget)
    {
        TabMenuWidget->OnTabMenuUpdated();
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
