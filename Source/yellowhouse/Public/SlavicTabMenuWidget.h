#pragma once

#include "Blueprint/UserWidget.h"
#include "SlavicTabMenuWidget.generated.h"

UCLASS(Blueprintable)
class YELLOWHOUSE_API USlavicTabMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    explicit USlavicTabMenuWidget(const FObjectInitializer& ObjectInitializer);

    /** Read the current page and inventory items from the owning Slavic player controller. */
    UFUNCTION(BlueprintImplementableEvent, Category = "Tab Menu")
    void OnTabMenuUpdated();

protected:
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
};
