#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SlavicTabMenuTypes.h"
#include "SlavicPlayerController.generated.h"

class ASlavicCharacter;
class UActorComponent;
class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class ASlavicPuzzle;
class USlavicChestWidget;
class USlavicPuzzleWidget;
class USlavicTabMenuWidget;
class UUserWidget;
struct FInputActionValue;

UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ASlavicPlayerController();

    void BindCharacterInput(UEnhancedInputComponent& Input, ASlavicCharacter& SlavicPawn);
    void InstallGameplayMapping();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu")
    void ToggleTabMenu();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu")
    void ToggleNotebook();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu")
    void CloseTabMenu();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu")
    void SetTabMenuPage(ESlavicTabMenuPage Page);

    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu")
    ESlavicTabMenuPage GetTabMenuPage() const { return TabMenuPage; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu")
    bool IsTabMenuOpen() const { return TabMenuWidget != nullptr; }

    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    void MoveInventorySelection(int32 Steps);

    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Inventory")
    int32 GetInventoryItemCount() const { return OwnedInventoryItems.Num(); }

    /** Relative to the selected item. Use -1, 0, and 1 for the three wheel slots. */
    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Inventory")
    bool GetInventoryItemAtOffset(int32 Offset, FSlavicInventoryItem& Item) const;

    /** Add a new owned item or update an existing one. Returns false if the ID is empty or the inventory is full. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    bool AddOrUpdateInventoryItem(const FSlavicInventoryItem& Item);

    /** Pick up a catalog item into a free slot. Duplicate Heal Items are allowed. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    bool TryPickUpInventoryItem(FName ItemId);

    /** Remove the selected carried item. Returns false when there is no selection. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    bool DiscardSelectedInventoryItem();

    /** Fires with the item ID after the player throws an item away. Items used through RemoveInventoryItem do not fire it. */
    DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventoryItemDiscarded, FName);
    FOnInventoryItemDiscarded OnInventoryItemDiscarded;

    /** Use up a carried item, such as a painting put on a wall. Returns false when it is not carried. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    bool RemoveInventoryItem(FName ItemId);

    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Inventory")
    int32 GetInventoryCapacity() const { return InventoryCapacity; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Inventory")
    const TArray<FSlavicInventoryItem>& GetInventoryItems() const { return OwnedInventoryItems; }

    /** Items kept in the storage shared by every chest. */
    UFUNCTION(BlueprintPure, Category = "Slavic|Chest")
    const TArray<FSlavicInventoryItem>& GetStoredItems() const { return StoredItems; }

    /** Move a carried item into the chest storage. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Chest")
    bool StoreInventoryItem(FName ItemId);

    /** Move a stored item back into the inventory. Returns false when the inventory is full. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Chest")
    bool TakeStoredItem(FName ItemId);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Chest")
    void OpenChest(TSubclassOf<USlavicChestWidget> WidgetClass);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Chest")
    void CloseChest();

    UFUNCTION(BlueprintPure, Category = "Slavic|Chest")
    bool IsChestOpen() const { return ChestWidget != nullptr; }

    /** Look at a puzzle from above and pass the cursor to it. */
    void OpenPuzzle(ASlavicPuzzle& Puzzle);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Puzzle")
    void ClosePuzzle();

    UFUNCTION(BlueprintPure, Category = "Slavic|Puzzle")
    bool IsPuzzleOpen() const { return PuzzleWidget != nullptr; }

    /** True when the flashlight is in the carried inventory. */
    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Inventory")
    bool IsCarryingFlashlight() const;

    /** Returns true when the pawn has a chargeable flashlight. Fraction is in [0, 1]. */
    UFUNCTION(BlueprintPure, Category = "Slavic|Tab Menu|Status")
    bool GetFlashlightStatus(float& ChargeFraction) const;

    virtual void SetPawn(APawn* InPawn) override;
    virtual void FlushPressedKeys() override;

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void ReceivedPlayer() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputMappingContext> GameplayMappingContext;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    int32 GameplayMappingPriority = 0;

    /** Turn off when Blueprint handles gameplay action events. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    bool bBindNativeGameplayInput = true;

    /** Turn off when Blueprint owns the gameplay mapping context's lifetime. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    bool bInstallNativeGameplayMapping = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Move;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Look;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Look_Gamepad;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Jump;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Sprint;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Crouch;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Input")
    TObjectPtr<UInputAction> IA_Prone;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Interaction")
    TObjectPtr<UInputAction> IA_Interact;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Flashlight")
    TObjectPtr<UInputAction> IA_ToggleFlashlight;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Flashlight")
    TObjectPtr<UInputAction> IA_WindFlashlight;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Menu")
    TObjectPtr<UInputAction> IA_Pause;

    /** Blueprint component on this controller that implements OpenPauseMenu. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Menu")
    TSubclassOf<UActorComponent> MenuControllerComponentClass;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Tab Menu")
    TSubclassOf<USlavicTabMenuWidget> TabMenuWidgetClass;

    /** Item definitions available for pickup. The starting flashlight is granted separately. */
    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Tab Menu|Inventory", meta = (DisplayName = "Item Catalog"))
    TArray<FSlavicInventoryItem> InventoryItems;

private:
#if PLATFORM_WINDOWS
    void RouteSonyGamepadForSingleLocalPlayer();
#endif

    void RemoveGameplayMapping();
    void HandleMove(const FInputActionValue& Value);
    void HandleLook(const FInputActionValue& Value, bool bMouseLook);
    void HandlePause();
    void ToggleTabMenuPage(ESlavicTabMenuPage Page);
    bool AddCarriedItem(const FSlavicInventoryItem& Item);
    void RemoveOwnedInventoryItemAt(int32 Index);
    void RefreshTabMenu();
    void RefreshChest();
    bool CanOpenMenu() const;
    void FocusMenu(UUserWidget& Widget);
    void ReturnToGame();

    UPROPERTY(Transient)
    TObjectPtr<USlavicTabMenuWidget> TabMenuWidget;

    UPROPERTY(Transient)
    TArray<FSlavicInventoryItem> OwnedInventoryItems;

    UPROPERTY(Transient)
    TArray<FSlavicInventoryItem> StoredItems;

    UPROPERTY(Transient)
    TObjectPtr<USlavicChestWidget> ChestWidget;

    UPROPERTY(Transient)
    TObjectPtr<USlavicPuzzleWidget> PuzzleWidget;

    static constexpr int32 InventoryCapacity = 3;
    ESlavicTabMenuPage TabMenuPage = ESlavicTabMenuPage::Inventory;
    int32 SelectedInventoryIndex = 0;

    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> MappingSubsystem;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InstalledMapping;
};
