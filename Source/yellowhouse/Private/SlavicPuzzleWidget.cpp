#include "SlavicPuzzleWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "SlavicPlayerController.h"
#include "SlavicPuzzle.h"

USlavicPuzzleWidget::USlavicPuzzleWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
}

void USlavicPuzzleWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // The transparent border fills the screen, so every click reaches this widget.
    UBorder* Root = WidgetTree->ConstructWidget<UBorder>();
    Root->SetBrushColor(FLinearColor::Transparent);
    Root->SetHorizontalAlignment(HAlign_Center);
    Root->SetVerticalAlignment(VAlign_Top);
    Root->SetPadding(FMargin(0.0f, 32.0f, 0.0f, 0.0f));
    WidgetTree->RootWidget = Root;

    UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
    Lines->SetVisibility(ESlateVisibility::HitTestInvisible);
    Root->SetContent(Lines);

    const auto AddLine = [this, Lines](int32 Size)
    {
        UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = Size;
        Text->SetFont(Font);
        Text->SetShadowOffset(FVector2D(1.0, 1.0));
        Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
        Lines->AddChildToVerticalBox(Text)->SetHorizontalAlignment(HAlign_Center);
        return Text;
    };
    StatusText = AddLine(20);
    AddLine(13)->SetText(NSLOCTEXT("SlavicPuzzle", "Controls",
        "Hold LMB: move     LMB / Left: turn left     RMB / Right: turn right     Esc: leave"));
}

void USlavicPuzzleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    APlayerController* Controller = GetOwningPlayer();
    ASlavicPuzzle* Target = Puzzle.Get();
    if (!Controller || !Target)
    {
        return;
    }

    // The controller's mouse position freezes while this widget captures the mouse, so ask Slate directly.
    int32 Width = 0;
    int32 Height = 0;
    Controller->GetViewportSize(Width, Height);
    const FVector2D ViewportSize(Width, Height);
    FVector2D Pointer = FVector2D(MyGeometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos())) /
        FVector2D::Max(FVector2D(MyGeometry.GetLocalSize()), FVector2D(1.0, 1.0)) * ViewportSize;
    if (Stick.SizeSquared() > 0.04)
    {
        Pointer += FVector2D(Stick.X, -Stick.Y) * Height * 0.7 * InDeltaTime;
        Pointer = FVector2D::Max(FVector2D::ZeroVector, FVector2D::Min(Pointer, ViewportSize - FVector2D(1.0, 1.0)));
        Controller->SetMouseLocation(FMath::RoundToInt(Pointer.X), FMath::RoundToInt(Pointer.Y));
    }

    FVector Origin;
    FVector Direction;
    if (Controller->DeprojectScreenPositionToWorld(Pointer.X, Pointer.Y, Origin, Direction))
    {
        Target->SetPointer(Origin, Direction);
    }
    StatusText->SetText(Target->GetStatusText());
}

FReply USlavicPuzzleWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (ASlavicPuzzle* Target = Puzzle.Get())
    {
        if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            Target->Press();
            return FReply::Handled().CaptureMouse(TakeWidget());
        }
        if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
        {
            Target->Rotate(1);
        }
    }
    return FReply::Handled();
}

FReply USlavicPuzzleWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // Slate reports the second of two quick clicks here instead of as a button press.
    return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply USlavicPuzzleWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
    {
        return FReply::Handled();
    }
    if (ASlavicPuzzle* Target = Puzzle.Get())
    {
        Target->Release();
    }
    return FReply::Handled().ReleaseMouseCapture();
}

FReply USlavicPuzzleWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    ASlavicPlayerController* Controller = GetOwningPlayer<ASlavicPlayerController>();
    ASlavicPuzzle* Target = Puzzle.Get();
    if (!Controller || !Target || InKeyEvent.IsRepeat())
    {
        return FReply::Handled();
    }

    const FKey Key = InKeyEvent.GetKey();
    if (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Right)
    {
        Controller->ClosePuzzle();
    }
    else if (Key == EKeys::Left || Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_DPad_Left)
    {
        Target->Rotate(-1);
    }
    else if (Key == EKeys::Right || Key == EKeys::Gamepad_RightShoulder || Key == EKeys::Gamepad_DPad_Right)
    {
        Target->Rotate(1);
    }
    else if (Key == EKeys::Gamepad_FaceButton_Bottom)
    {
        Target->Press();
    }
    else if ((Key == EKeys::E || Key == EKeys::Gamepad_FaceButton_Left) && Target->TryTakeCenterPiece(*Controller))
    {
        Controller->ClosePuzzle();
    }
    else
    {
        return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
    }
    return FReply::Handled();
}

FReply USlavicPuzzleWidget::NativeOnKeyUp(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Bottom)
    {
        if (ASlavicPuzzle* Target = Puzzle.Get())
        {
            Target->Release();
        }
        return FReply::Handled();
    }
    return Super::NativeOnKeyUp(InGeometry, InKeyEvent);
}

FReply USlavicPuzzleWidget::NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent)
{
    if (InAnalogEvent.GetKey() == EKeys::Gamepad_LeftX)
    {
        Stick.X = InAnalogEvent.GetAnalogValue();
        return FReply::Handled();
    }
    if (InAnalogEvent.GetKey() == EKeys::Gamepad_LeftY)
    {
        Stick.Y = InAnalogEvent.GetAnalogValue();
        return FReply::Handled();
    }
    return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogEvent);
}
