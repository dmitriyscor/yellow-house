#pragma once

#include "Blueprint/UserWidget.h"
#include "SlavicPuzzle.h"
#include "SlavicPuzzleWidget.generated.h"

class UTextBlock;

/** Full-screen input layer for a puzzle. It passes the cursor, keys, and gamepad to the puzzle and shows the controls. */
UCLASS()
class YELLOWHOUSE_API USlavicPuzzleWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    explicit USlavicPuzzleWidget(const FObjectInitializer& ObjectInitializer);

    void SetPuzzle(ASlavicPuzzle& InPuzzle) { Puzzle = &InPuzzle; }
    ASlavicPuzzle* GetPuzzle() const { return Puzzle.Get(); }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
    virtual FReply NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
    virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent) override;

private:
    TWeakObjectPtr<ASlavicPuzzle> Puzzle;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> StatusText;

    FVector2D Stick = FVector2D::ZeroVector;
};
