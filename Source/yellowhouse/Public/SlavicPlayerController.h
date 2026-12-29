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
class USlavicTabMenuWidget;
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

    /** Pick up a catalog item by ID. Returns false for unknown IDs, duplicates, or a full inventory. */
    UFUNCTION(BlueprintCallable, Category = "Slavic|Tab Menu|Inventory")
    bool TryPickUpInventoryItem(FName ItemId);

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
    void RefreshTabMenu();

    UPROPERTY(Transient)
    TObjectPtr<USlavicTabMenuWidget> TabMenuWidget;

    UPROPERTY(Transient)
    TArray<FSlavicInventoryItem> OwnedInventoryItems;

    static constexpr int32 InventoryCapacity = 3;
    ESlavicTabMenuPage TabMenuPage = ESlavicTabMenuPage::Inventory;
    int32 SelectedInventoryIndex = 0;

    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> MappingSubsystem;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InstalledMapping;
};
