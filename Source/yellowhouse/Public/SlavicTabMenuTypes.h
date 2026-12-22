#pragma once

#include "CoreMinimal.h"
#include "SlavicTabMenuTypes.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class ESlavicTabMenuPage : uint8
{
    Inventory,
    Notebook
};

USTRUCT(BlueprintType)
struct FSlavicInventoryItem
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    FName ItemId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (MultiLine = true))
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    TObjectPtr<UTexture2D> Icon = nullptr;
};
