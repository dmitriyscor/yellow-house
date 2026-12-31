#include "SlavicPaintingPuzzle.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicPlayerController.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogSlavicPaintings, Log, All);

namespace
{
    constexpr double PlateThickness = 1.0;
    /** Smaller than the painting, so a hung painting covers it. */
    constexpr double PlateScale = 0.92;
    constexpr double LabelGap = 6.0;
    /** The engine cube is 100 cm wide. */
    constexpr double CubeSize = 100.0;
}

ASlavicPaintingSlot::ASlavicPaintingSlot()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
#if WITH_EDITORONLY_DATA
    // Streaming the actor out would lose the player's progress.
    bIsSpatiallyLoaded = false;
#endif

    BackPlate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackPlate"));
    BackPlate->SetupAttachment(ItemMesh);
    BackPlate->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    BackPlate->SetStaticMesh(Cube.Object);

    PaintingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PaintingMesh"));
    PaintingMesh->SetupAttachment(ItemMesh);
    PaintingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PaintingMesh->SetVisibility(false);

    LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
    LabelText->SetupAttachment(ItemMesh);
    LabelText->SetHorizontalAlignment(EHTA_Center);
    LabelText->SetVerticalAlignment(EVRTA_TextTop);
    LabelText->SetWorldSize(12.0f);
}

void ASlavicPaintingSlot::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    LabelText->SetText(Label);
    if (const UStaticMesh* Mesh = PaintingMesh->GetStaticMesh())
    {
        const FBox Box = Mesh->GetBoundingBox();
        const FVector Size = Box.GetSize();
        const FVector Center = Box.GetCenter();
        BackPlate->SetRelativeLocation(FVector(PlateThickness * 0.5, Center.Y, Center.Z));
        BackPlate->SetRelativeScale3D(FVector(PlateThickness, Size.Y * PlateScale, Size.Z * PlateScale) / CubeSize);
        LabelText->SetRelativeLocation(FVector(PlateThickness, Center.Y, Box.Min.Z - LabelGap));
    }
}

void ASlavicPaintingSlot::Interact_Implementation(APawn* Interactor)
{
    if (bHasPainting)
    {
        TurnPainting();
    }
    else if (ASlavicPlayerController* Controller = Interactor ? Interactor->GetController<ASlavicPlayerController>() : nullptr)
    {
        TryHangPainting(*Controller);
    }
}

bool ASlavicPaintingSlot::TryHangPainting(ASlavicPlayerController& Controller)
{
    if (bHasPainting || !Controller.RemoveInventoryItem(PaintingItemId))
    {
        return false;
    }

    bHasPainting = true;
    PaintingMesh->SetVisibility(true);
    UGameplayStatics::PlaySoundAtLocation(this, HangSound, GetActorLocation());
    if (Puzzle.IsValid())
    {
        Puzzle->CheckSolved();
    }
    return true;
}

bool ASlavicPaintingSlot::TurnPainting()
{
    // A solved puzzle keeps its paintings, and a turning one finishes first.
    if (!bHasPainting || IsActorTickEnabled() || (Puzzle.IsValid() && Puzzle->IsSolved()))
    {
        return false;
    }

    bUpsideDown = !bUpsideDown;
    SetActorTickEnabled(true);
    UGameplayStatics::PlaySoundAtLocation(this, TurnSound, GetActorLocation());
    return true;
}

void ASlavicPaintingSlot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Always clockwise: 0 to 180, then 180 to 360.
    const float TargetAngle = bUpsideDown ? 180.0f : 360.0f;
    CurrentAngle = FMath::Min(CurrentAngle + TurnSpeed * DeltaSeconds, TargetAngle);
    if (CurrentAngle < TargetAngle)
    {
        SetPaintingAngle(CurrentAngle);
        return;
    }

    CurrentAngle = bUpsideDown ? 180.0f : 0.0f;
    SetPaintingAngle(CurrentAngle);
    SetActorTickEnabled(false);
    if (Puzzle.IsValid())
    {
        Puzzle->CheckSolved();
    }
}

void ASlavicPaintingSlot::SetPaintingAngle(float Angle)
{
    // Turn about the middle of the picture, wherever the mesh has its pivot.
    const FQuat Rotation = FRotator(0.0, 0.0, Angle).Quaternion();
    const FVector Center = PaintingMesh->GetStaticMesh() ? PaintingMesh->GetStaticMesh()->GetBoundingBox().GetCenter() : FVector::ZeroVector;
    PaintingMesh->SetRelativeLocationAndRotation(Center - Rotation.RotateVector(Center), Rotation);
}

ASlavicPaintingPuzzle::ASlavicPaintingPuzzle()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
#if WITH_EDITORONLY_DATA
    bIsSpatiallyLoaded = false;
#endif
}

void ASlavicPaintingPuzzle::BeginPlay()
{
    Super::BeginPlay();
    SetSlots(TArray<ASlavicPaintingSlot*>(Slots));
}

void ASlavicPaintingPuzzle::SetSlots(const TArray<ASlavicPaintingSlot*>& InSlots)
{
    Slots = InSlots;
    for (ASlavicPaintingSlot* Slot : Slots)
    {
        if (Slot)
        {
            Slot->SetPuzzle(*this);
        }
    }
}

void ASlavicPaintingPuzzle::CheckSolved()
{
    if (bSolved || Slots.IsEmpty())
    {
        return;
    }
    for (const ASlavicPaintingSlot* Slot : Slots)
    {
        if (!Slot || !Slot->IsRight())
        {
            return;
        }
    }

    bSolved = true;
    UE_LOG(LogSlavicPaintings, Display, TEXT("%s is solved."), *GetName());
    UGameplayStatics::PlaySoundAtLocation(this, SolvedSound, GetActorLocation());
    OnSolved.Broadcast();
}
