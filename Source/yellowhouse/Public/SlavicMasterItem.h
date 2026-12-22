#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlavicMasterItem.generated.h"

class APawn;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicMasterItem : public AActor
{
    GENERATED_BODY()

public:
    ASlavicMasterItem();

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    void Interact(APawn* Interactor);

    virtual void Interact_Implementation(APawn* Interactor);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<UStaticMeshComponent> ItemMesh;
};
