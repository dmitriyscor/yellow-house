#pragma once

#include "CoreMinimal.h"
#include "SlavicMasterItem.h"
#include "SlavicPickup.generated.h"

class ASlavicPlayerController;
class USoundBase;

/** An item lying in the level that the player cannot do without. Interacting moves it into the inventory when there is a free slot. */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicPickup : public ASlavicMasterItem
{
    GENERATED_BODY()

public:
    ASlavicPickup();

    virtual void Interact_Implementation(APawn* Interactor) override;

    /** Returns false and stays in the level when the inventory is full. */
    bool TryPickUp(ASlavicPlayerController& Controller);

    UFUNCTION(BlueprintPure, Category = "Pickup")
    bool IsPickedUp() const { return bPickedUp; }

protected:
    /** Matches an entry in the controller's Item Catalog. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
    FName ItemId;

    UPROPERTY(EditDefaultsOnly, Category = "Pickup")
    TObjectPtr<USoundBase> PickUpSound;

private:
    /** A discarded item returns to where it was found, so the game stays solvable. */
    void HandleItemDiscarded(FName DiscardedItemId);
    void SetPickedUp(bool bInPickedUp);

    bool bPickedUp = false;
};
