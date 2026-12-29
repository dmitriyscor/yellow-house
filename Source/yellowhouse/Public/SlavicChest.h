#pragma once

#include "CoreMinimal.h"
#include "SlavicMasterItem.h"
#include "SlavicChest.generated.h"

class USlavicChestWidget;

/** Opens the item storage kept by the interacting player's controller, so every chest shows the same contents. */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicChest : public ASlavicMasterItem
{
    GENERATED_BODY()

public:
    ASlavicChest();

    virtual void Interact_Implementation(APawn* Interactor) override;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Chest")
    TSubclassOf<USlavicChestWidget> ChestWidgetClass;
};
