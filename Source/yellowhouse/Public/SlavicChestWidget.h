#pragma once

#include "Blueprint/UserWidget.h"
#include "SlavicTabMenuTypes.h"
#include "SlavicChestWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UPanelWidget;
class UTextBlock;
class USlavicChestWidget;

/** One inventory or storage cell. Hovering focuses it, so mouse, keyboard, and gamepad share one highlight. */
UCLASS(Abstract, Blueprintable)
class YELLOWHOUSE_API USlavicChestSlotWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Setup(USlavicChestWidget& InChest, bool bInStorage);
    void SetItem(const FSlavicInventoryItem& InItem);
    const FSlavicInventoryItem& GetItem() const { return Item; }
    bool IsStorageSlot() const { return bStorageSlot; }
    UButton* GetButton() const { return SlotButton; }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
    virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidget))
    TObjectPtr<UButton> SlotButton;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidget))
    TObjectPtr<UImage> ItemIcon;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> ItemName;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidgetOptional))
    TObjectPtr<UBorder> SlotFrame;

    UPROPERTY(EditDefaultsOnly, Category = "Chest")
    FLinearColor FrameColor = FLinearColor::Transparent;

    UPROPERTY(EditDefaultsOnly, Category = "Chest")
    FLinearColor FocusedFrameColor = FLinearColor(0.75f, 0.5f, 0.12f, 1.0f);

private:
    UFUNCTION()
    void HandleClicked();

    TWeakObjectPtr<USlavicChestWidget> Chest;

    UPROPERTY(Transient)
    FSlavicInventoryItem Item;

    bool bStorageSlot = false;
};

/** Moves items between the owning Slavic player controller's inventory and the shared chest storage. */
UCLASS(Abstract, Blueprintable)
class YELLOWHOUSE_API USlavicChestWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    explicit USlavicChestWidget(const FObjectInitializer& ObjectInitializer);

    void Refresh();
    void ShowItem(const FSlavicInventoryItem& Item);
    void MoveItem(const USlavicChestSlotWidget& ItemSlot);

protected:
    virtual FReply NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidget))
    TObjectPtr<UPanelWidget> InventorySlots;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidget))
    TObjectPtr<UPanelWidget> StorageSlots;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> InventoryCount;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> SelectedName;

    UPROPERTY(BlueprintReadOnly, Category = "Chest", meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> SelectedDescription;

    UPROPERTY(EditDefaultsOnly, Category = "Chest")
    TSubclassOf<USlavicChestSlotWidget> SlotWidgetClass;

    /** Storage has no limit. More cells appear when the items no longer fit. */
    UPROPERTY(EditDefaultsOnly, Category = "Chest", meta = (ClampMin = "1"))
    int32 MinimumStorageSlots = 12;

private:
    void FillSlots(UPanelWidget& Panel, const TArray<FSlavicInventoryItem>& Items, int32 MinimumSlots, bool bInStorage);
};
