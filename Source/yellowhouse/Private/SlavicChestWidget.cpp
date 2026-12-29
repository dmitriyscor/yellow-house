#include "SlavicChestWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "SlavicPlayerController.h"

void USlavicChestSlotWidget::Setup(USlavicChestWidget& InChest, bool bInStorage)
{
    Chest = &InChest;
    bStorageSlot = bInStorage;
}

void USlavicChestSlotWidget::SetItem(const FSlavicInventoryItem& InItem)
{
    Item = InItem;
    if (Item.Icon)
    {
        ItemIcon->SetBrushFromTexture(Item.Icon);
    }
    ItemIcon->SetVisibility(Item.Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    if (ItemName)
    {
        ItemName->SetText(Item.DisplayName);
    }
}

void USlavicChestSlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SlotButton->OnClicked.AddDynamic(this, &USlavicChestSlotWidget::HandleClicked);
    if (SlotFrame)
    {
        SlotFrame->SetBrushColor(FrameColor);
    }
}

void USlavicChestSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
    SlotButton->SetUserFocus(GetOwningPlayer());
}

void USlavicChestSlotWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
    Super::NativeOnAddedToFocusPath(InFocusEvent);
    if (SlotFrame)
    {
        SlotFrame->SetBrushColor(FocusedFrameColor);
    }
    if (USlavicChestWidget* Owner = Chest.Get())
    {
        Owner->ShowItem(Item);
    }
}

void USlavicChestSlotWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
    Super::NativeOnRemovedFromFocusPath(InFocusEvent);
    if (SlotFrame)
    {
        SlotFrame->SetBrushColor(FrameColor);
    }
}

void USlavicChestSlotWidget::HandleClicked()
{
    if (USlavicChestWidget* Owner = Chest.Get())
    {
        Owner->MoveItem(*this);
    }
}

USlavicChestWidget::USlavicChestWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
}

void USlavicChestWidget::Refresh()
{
    const ASlavicPlayerController* Controller = GetOwningPlayer<ASlavicPlayerController>();
    if (!Controller || !ensureMsgf(SlotWidgetClass, TEXT("%s needs a slot widget class."), *GetClass()->GetName()))
    {
        return;
    }

    const int32 Capacity = Controller->GetInventoryCapacity();
    FillSlots(*InventorySlots, Controller->GetInventoryItems(), Capacity, false);
    FillSlots(*StorageSlots, Controller->GetStoredItems(), MinimumStorageSlots, true);
    if (InventoryCount)
    {
        InventoryCount->SetText(FText::Format(NSLOCTEXT("SlavicChest", "InventoryCount", "{0} / {1}"),
            Controller->GetInventoryItemCount(), Capacity));
    }
}

void USlavicChestWidget::FillSlots(UPanelWidget& Panel, const TArray<FSlavicInventoryItem>& Items,
    int32 MinimumSlots, bool bInStorage)
{
    // Slots are reused so the focused one keeps focus after its item moves.
    const int32 SlotCount = FMath::Max(Items.Num(), MinimumSlots);
    while (Panel.GetChildrenCount() < SlotCount)
    {
        USlavicChestSlotWidget* NewSlot = CreateWidget<USlavicChestSlotWidget>(this, SlotWidgetClass);
        NewSlot->Setup(*this, bInStorage);
        Panel.AddChild(NewSlot);
    }

    for (int32 Index = 0; Index < Panel.GetChildrenCount(); ++Index)
    {
        USlavicChestSlotWidget* ItemSlot = CastChecked<USlavicChestSlotWidget>(Panel.GetChildAt(Index));
        ItemSlot->SetItem(Items.IsValidIndex(Index) ? Items[Index] : FSlavicInventoryItem());
    }
}

void USlavicChestWidget::ShowItem(const FSlavicInventoryItem& Item)
{
    if (SelectedName)
    {
        SelectedName->SetText(Item.DisplayName);
    }
    if (SelectedDescription)
    {
        SelectedDescription->SetText(Item.Description);
    }
}

void USlavicChestWidget::MoveItem(const USlavicChestSlotWidget& ItemSlot)
{
    ASlavicPlayerController* Controller = GetOwningPlayer<ASlavicPlayerController>();
    const FName ItemId = ItemSlot.GetItem().ItemId;
    if (!Controller || ItemId.IsNone())
    {
        return;
    }

    if (ItemSlot.IsStorageSlot() ? Controller->TakeStoredItem(ItemId) : Controller->StoreInventoryItem(ItemId))
    {
        ShowItem(ItemSlot.GetItem());
    }
    else if (SelectedDescription)
    {
        SelectedDescription->SetText(NSLOCTEXT("SlavicChest", "InventoryFull",
            "Your inventory is full. Store something first."));
    }
}

FReply USlavicChestWidget::NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent)
{
    const USlavicChestSlotWidget* FirstSlot = Cast<USlavicChestSlotWidget>(InventorySlots->GetChildAt(0));
    const TSharedPtr<SWidget> Button = FirstSlot ? FirstSlot->GetButton()->GetCachedWidget() : nullptr;
    return Button ? FReply::Handled().SetUserFocus(Button.ToSharedRef(), InFocusEvent.GetCause())
        : Super::NativeOnFocusReceived(InGeometry, InFocusEvent);
}

FReply USlavicChestWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    const FKey Key = InKeyEvent.GetKey();
    if (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Right)
    {
        ASlavicPlayerController* Controller = GetOwningPlayer<ASlavicPlayerController>();
        if (Controller && !InKeyEvent.IsRepeat())
        {
            Controller->CloseChest();
        }
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
