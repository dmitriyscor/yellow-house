#include "SlavicPuzzle.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicPlayerController.h"

namespace
{
    // These match SourceArt/Puzzle/make_puzzle.py, in cm.
    constexpr int32 GridSize = 6;
    constexpr double CellSize = 5.0;
    constexpr double TabReach = 1.35;
    constexpr float PieceThickness = 0.25f;
    constexpr double TrayInnerHalf = 15.1;
    constexpr double TrayOuterHalf = 15.8;
    constexpr float TrayFloor = 0.2f;
    constexpr float TrayRim = 0.45f;

    constexpr float HeldHeight = 2.5f;
    constexpr float MagnetHeight = 1.2f;
    constexpr double SlotHold = 0.4;
    constexpr float TabLayer = 0.003f;
    constexpr int32 CenterSlotId = 36;
    constexpr double CenterRejectDistance = 2.5;
    constexpr float FollowSpeed = 20.0f;
    constexpr float MagnetSpeed = 11.0f;
    constexpr float HoverLift = 0.2f;
    constexpr double DragThreshold = 0.5;
    constexpr float ShakeDuration = 0.45f;

    // How the centre piece ends up after it fails to fit. Lying straight, it would look placed from above.
    const FVector2D RejectedOffset(0.7, -0.5);
    constexpr float RejectedYaw = 6.0f;
    constexpr double RejectedTilt = 5.0;
    constexpr double RejectedLift = 0.6;

    bool BoxesOverlap(FVector2D CenterA, double YawA, FVector2D HalfA, FVector2D CenterB, double YawB, FVector2D HalfB)
    {
        const FVector2D AxesA[] = {FVector2D(1.0, 0.0).GetRotated(YawA), FVector2D(0.0, 1.0).GetRotated(YawA)};
        const FVector2D AxesB[] = {FVector2D(1.0, 0.0).GetRotated(YawB), FVector2D(0.0, 1.0).GetRotated(YawB)};
        for (const FVector2D& Axis : {AxesA[0], AxesA[1], AxesB[0], AxesB[1]})
        {
            const double Reach = HalfA.X * FMath::Abs(AxesA[0] | Axis) + HalfA.Y * FMath::Abs(AxesA[1] | Axis) +
                HalfB.X * FMath::Abs(AxesB[0] | Axis) + HalfB.Y * FMath::Abs(AxesB[1] | Axis);
            if (FMath::Abs((CenterB - CenterA) | Axis) >= Reach)
            {
                return false;
            }
        }
        return true;
    }
}

ASlavicPuzzle::ASlavicPuzzle()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
#if WITH_EDITORONLY_DATA
    // Streaming the actor out would lose the player's progress.
    bIsSpatiallyLoaded = false;
#endif

    PuzzleCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PuzzleCamera"));
    PuzzleCamera->SetupAttachment(ItemMesh);
    PuzzleCamera->SetRelativeLocationAndRotation(FVector(0.0, 11.0, 72.0), FRotator(-81.0, -90.0, 0.0));
    PuzzleCamera->SetFieldOfView(80.0f);

    for (int32 Index = 0; Index < PieceCount; ++Index)
    {
        UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("Piece_%02d"), Index));
        Mesh->SetupAttachment(ItemMesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Mesh->SetCanEverAffectNavigation(false);
        PieceMeshes.Add(Mesh);
    }

    CenterItem.ItemId = TEXT("ChildrenRoomPuzzlePiece");
    CenterItem.DisplayName = NSLOCTEXT("SlavicPuzzle", "CenterName", "Puzzle Piece");
    CenterItem.Description = NSLOCTEXT("SlavicPuzzle", "CenterDescription",
        "An artifact from the children's room. The picture is right, yet the piece does not fit.");
}

int32 ASlavicPuzzle::GetHomeSlot(int32 Index)
{
    // Skip the two centre slots in the third and fourth rows.
    for (const int32 CenterSlot : {14, 15, 20, 21})
    {
        Index += Index >= CenterSlot ? 1 : 0;
    }
    return Index;
}

FVector2D ASlavicPuzzle::GetSlotPosition(int32 Slot)
{
    return FVector2D(Slot % GridSize - 2.5, Slot / GridSize - 2.5) * CellSize;
}

void ASlavicPuzzle::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Scatter();
}

void ASlavicPuzzle::BeginPlay()
{
    Super::BeginPlay();
    Scatter();
}

void ASlavicPuzzle::Scatter()
{
    FRandomStream Random(ScatterSeed);
    TArray<int32> Places;
    for (int32 Index = 0; Index < OuterPieceCount; ++Index)
    {
        Places.Add(Index);
    }
    for (int32 Index = Places.Num() - 1; Index > 0; --Index)
    {
        Places.Swap(Index, Random.RandRange(0, Index));
    }

    bSolved = false;
    StackOrder.Reset();
    for (int32 Index = 0; Index < PieceCount; ++Index)
    {
        FPiece& Piece = Pieces[Index];
        Piece = FPiece();
        if (Index == CenterPiece)
        {
            Piece.Position = FVector2D(0.0, 24.0);
            Piece.Yaw = 12.0f;
        }
        else
        {
            // Four columns on each side of the tray, never aligned to a right angle.
            const int32 Column = Places[Index] % 8;
            const double Side = Column < 4 ? -1.0 : 1.0;
            Piece.Position.X = Side * (21.5 + 9.5 * (Column % 4)) + Random.FRandRange(-0.8f, 0.8f);
            Piece.Position.Y = -24.0 + 16.0 * (Places[Index] / 8) + Random.FRandRange(-3.0f, 3.0f);
            Piece.Yaw = 90.0f * Random.RandRange(0, 3) + Random.FRandRange(15.0f, 75.0f);
        }
        StackOrder.Add(Index);

        UStaticMesh* Mesh = Index == CenterPiece ? CenterMesh.Get()
            : OuterMeshes.IsValidIndex(Index) ? OuterMeshes[Index].Get() : nullptr;
        PieceMeshes[Index]->SetStaticMesh(Mesh);
    }

    SettleHeights();
    for (int32 Index = 0; Index < PieceCount; ++Index)
    {
        PieceMeshes[Index]->SetRelativeTransform(GetTargetTransform(Index));
    }
}

void ASlavicPuzzle::Interact_Implementation(APawn* Interactor)
{
    ASlavicPlayerController* Controller = Interactor ? Interactor->GetController<ASlavicPlayerController>() : nullptr;
    if (!Controller || bCenterTaken)
    {
        return;
    }

    if (IsSolved())
    {
        FVector Start;
        FRotator View;
        Controller->GetPlayerViewPoint(Start, View);
        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(SlavicPuzzlePickup), true);
        if (PieceMeshes[CenterPiece]->LineTraceComponent(Hit, Start, Start + View.Vector() * 1000.0, Params) &&
            TryTakeCenterPiece(*Controller))
        {
            return;
        }
    }
    // A failed pickup also opens the puzzle, where the status line explains the full inventory.
    Controller->OpenPuzzle(*this);
}

void ASlavicPuzzle::SetPuzzleOpen(bool bInOpen)
{
    if (!bInOpen)
    {
        // Leaving must drop the piece where it is, not turn it.
        bDragged = true;
        Release();
        HoveredPiece = INDEX_NONE;
        bInventoryFull = false;
    }
    bOpen = bInOpen;
    SetActorTickEnabled(true);
}

bool ASlavicPuzzle::CanUse(int32 Index) const
{
    if (Index < 0 || Index >= PieceCount)
    {
        return false;
    }
    return Index == CenterPiece ? IsSolved() && !bCenterTaken : !bSolved;
}

void ASlavicPuzzle::SetPointer(const FVector& Origin, const FVector& Direction)
{
    const FTransform& ToWorld = GetActorTransform();
    const FVector LocalOrigin = ToWorld.InverseTransformPosition(Origin);
    const FVector LocalDirection = ToWorld.InverseTransformVector(Direction);
    if (LocalDirection.Z > -UE_KINDA_SMALL_NUMBER)
    {
        return;
    }

    if (HeldPiece != INDEX_NONE)
    {
        const FVector Point = LocalOrigin + LocalDirection * ((HeldHeight - LocalOrigin.Z) / LocalDirection.Z);
        const FVector2D Pointer(Point);
        const FVector2D Cursor(LocalOrigin + LocalDirection * ((TrayRim - LocalOrigin.Z) / LocalDirection.Z));
        if (!GrabPoint)
        {
            GrabPoint = Pointer;
            GrabOffset = Pieces[HeldPiece].Position - Pointer;
        }
        if (bDragged || FVector2D::Distance(Pointer, *GrabPoint) > DragThreshold)
        {
            DragTo(Pointer + GrabOffset, Cursor);
        }
        return;
    }

    HoveredPiece = INDEX_NONE;
    float Nearest = TNumericLimits<float>::Max();
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(SlavicPuzzlePointer), true);
    for (int32 Index = 0; Index < PieceCount; ++Index)
    {
        FHitResult Hit;
        if (CanUse(Index) && PieceMeshes[Index]->LineTraceComponent(Hit, Origin, Origin + Direction * 1000.0, Params) &&
            Hit.Distance < Nearest)
        {
            Nearest = Hit.Distance;
            HoveredPiece = Index;
        }
    }
}

void ASlavicPuzzle::Press()
{
    GrabPiece(HoveredPiece);
}

bool ASlavicPuzzle::GrabPiece(int32 Index)
{
    if (HeldPiece != INDEX_NONE || !CanUse(Index))
    {
        return false;
    }

    HeldPiece = LastPiece = Index;
    bCenterTilted &= Index != CenterPiece;
    GrabbedFrom = Pieces[Index];
    HeldSlot = GrabbedFrom.Slot;
    Pieces[Index].Slot = INDEX_NONE;
    DragPosition = DragCursor = GrabbedFrom.Position;
    GrabPoint.Reset();
    bDragged = false;
    StackOrder.Remove(Index);
    StackOrder.Add(Index);
    return true;
}

void ASlavicPuzzle::DragTo(FVector2D Position, TOptional<FVector2D> Cursor)
{
    if (HeldPiece != INDEX_NONE)
    {
        bDragged = true;
        DragPosition = FVector2D(
            FMath::Clamp(Position.X, -PlayAreaHalfSize.X, PlayAreaHalfSize.X),
            FMath::Clamp(Position.Y, -PlayAreaHalfSize.Y, PlayAreaHalfSize.Y));
        DragCursor = Cursor.Get(Position);
        UpdateHeldPiece();
    }
}

void ASlavicPuzzle::UpdateHeldPiece()
{
    // Leaving a slot takes slightly more than entering it, so the piece does not flicker between two.
    const double Hold = HeldSlot != INDEX_NONE ? SlotHold : 0.0;
    FPiece& Piece = Pieces[HeldPiece];
    FVector2D Target = FVector2D::ZeroVector;
    if (HeldPiece == CenterPiece)
    {
        // The large piece has a single place to try.
        HeldSlot = DragCursor.GetAbsMax() <= CellSize * 1.5 + Hold ? CenterSlotId : INDEX_NONE;
    }
    else if (DragCursor.GetAbsMax() > TrayOuterHalf + Hold)
    {
        HeldSlot = INDEX_NONE;
    }
    else
    {
        if (HeldSlot == INDEX_NONE || (DragCursor - GetSlotPosition(HeldSlot)).GetAbsMax() > CellSize * 0.5 + SlotHold)
        {
            const int32 Column = FMath::Clamp(FMath::RoundToInt32(DragCursor.X / CellSize + 2.5), 0, GridSize - 1);
            const int32 Row = FMath::Clamp(FMath::RoundToInt32(DragCursor.Y / CellSize + 2.5), 0, GridSize - 1);
            HeldSlot = Row * GridSize + Column;
        }
        Target = GetSlotPosition(HeldSlot);
    }

    if (HeldSlot == INDEX_NONE)
    {
        Piece.Position = DragPosition;
        return;
    }
    Piece.Position = Target;
    Piece.Yaw = 90.0f * FMath::RoundToInt(Piece.Yaw / 90.0f);
}

void ASlavicPuzzle::Release()
{
    if (HeldPiece == INDEX_NONE)
    {
        return;
    }

    const int32 Index = HeldPiece;
    const int32 Slot = HeldSlot;
    HeldPiece = HeldSlot = INDEX_NONE;
    if (Index == CenterPiece)
    {
        if (bDragged && (Slot != INDEX_NONE || Pieces[Index].Position.Size() < CenterRejectDistance))
        {
            RejectCenterPiece();
        }
    }
    else if (Slot != INDEX_NONE)
    {
        for (int32 Other = 0; Other < OuterPieceCount; ++Other)
        {
            if (Other != Index && Pieces[Other].Slot == Slot)
            {
                // Trade places with the piece already lying here.
                Pieces[Other].Slot = GrabbedFrom.Slot;
                Pieces[Other].Position = GrabbedFrom.Position;
            }
        }
        Pieces[Index].Slot = Slot;
        if (bDragged)
        {
            UGameplayStatics::PlaySoundAtLocation(this, PlaceSound, PieceMeshes[Index]->GetComponentLocation());
        }
    }

    if (!bDragged)
    {
        LastPiece = HoveredPiece = Index;
        Rotate(-1);
        return;
    }
    CheckSolved();
    SettleHeights();
}

void ASlavicPuzzle::Rotate(int32 Direction)
{
    const int32 Index = HeldPiece != INDEX_NONE ? HeldPiece : HoveredPiece != INDEX_NONE ? HoveredPiece : LastPiece;
    if (Direction == 0 || !CanUse(Index))
    {
        return;
    }

    // A piece lying at 70 degrees turns right by 20 to 90, or left by 70 to 0.
    float& Yaw = Pieces[Index].Yaw;
    const float Quarter = Yaw / 90.0f;
    Yaw = 90.0f * (Direction > 0 ? FMath::FloorToInt(Quarter + 0.001f) + 1 : FMath::CeilToInt(Quarter - 0.001f) - 1);

    if (HeldPiece != INDEX_NONE)
    {
        // Turning a held piece is not a click, so letting go must not turn it again.
        bDragged = true;
        return;
    }
    if (Index == CenterPiece && Pieces[Index].Position.Size() < CenterRejectDistance)
    {
        RejectCenterPiece();
    }
    CheckSolved();
    SettleHeights();
}

void ASlavicPuzzle::RejectCenterPiece()
{
    FPiece& Piece = Pieces[CenterPiece];
    ShakeTime = ShakeDuration;
    bCenterRejected = bCenterTilted = true;
    Piece.Position = RejectedOffset;
    Piece.Yaw = 90.0f * FMath::RoundToInt(Piece.Yaw / 90.0f) + RejectedYaw;
    UGameplayStatics::PlaySoundAtLocation(this, RejectSound, PieceMeshes[CenterPiece]->GetComponentLocation());
    OnCenterPieceRejected();
}

void ASlavicPuzzle::CheckSolved()
{
    if (bSolved)
    {
        return;
    }
    for (int32 Index = 0; Index < OuterPieceCount; ++Index)
    {
        if (Pieces[Index].Slot != GetHomeSlot(Index) || FMath::Abs(FRotator::NormalizeAxis(Pieces[Index].Yaw)) > 1.0f)
        {
            return;
        }
    }
    bSolved = true;
    HoveredPiece = LastPiece = INDEX_NONE;
    OnPuzzleSolved();
}

bool ASlavicPuzzle::TryTakeCenterPiece(ASlavicPlayerController& Controller)
{
    if (!CanUse(CenterPiece))
    {
        return false;
    }

    bInventoryFull = !Controller.AddOrUpdateInventoryItem(CenterItem);
    if (bInventoryFull)
    {
        return false;
    }

    HeldPiece = HeldSlot = HoveredPiece = LastPiece = INDEX_NONE;
    bCenterTaken = true;
    PieceMeshes[CenterPiece]->SetVisibility(false);
    PieceMeshes[CenterPiece]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OnCenterPieceTaken();
    return true;
}

FText ASlavicPuzzle::GetStatusText() const
{
    if (bInventoryFull)
    {
        return NSLOCTEXT("SlavicPuzzle", "InventoryFull", "Your inventory is full. Come back when you have a free slot.");
    }
    if (IsSolved())
    {
        return bCenterRejected
            ? NSLOCTEXT("SlavicPuzzle", "Rejected", "The picture is right, but it does not fit.  [E] Take the piece")
            : NSLOCTEXT("SlavicPuzzle", "LastPiece", "One piece is left.  [E] Take the piece");
    }
    // No progress count: it would tell the player which pieces are right.
    return NSLOCTEXT("SlavicPuzzle", "Assemble", "Put the picture together");
}

bool ASlavicPuzzle::Overlap(const FPiece& A, bool bLargeA, const FPiece& B, bool bLargeB)
{
    // A piece is close to a plus sign: its body, stretched along each axis by the tabs.
    const double BodyA = bLargeA ? CellSize : CellSize * 0.5;
    const double BodyB = bLargeB ? CellSize : CellSize * 0.5;
    for (const FVector2D HalfA : {FVector2D(BodyA + TabReach, BodyA), FVector2D(BodyA, BodyA + TabReach)})
    {
        for (const FVector2D HalfB : {FVector2D(BodyB + TabReach, BodyB), FVector2D(BodyB, BodyB + TabReach)})
        {
            if (BoxesOverlap(A.Position, A.Yaw, HalfA, B.Position, B.Yaw, HalfB))
            {
                return true;
            }
        }
    }
    return false;
}

void ASlavicPuzzle::SettleHeights()
{
    for (int32 Order = 0; Order < StackOrder.Num(); ++Order)
    {
        FPiece& Piece = Pieces[StackOrder[Order]];
        if (Piece.Slot != INDEX_NONE)
        {
            // Tabs of pieces that do not match cross each other. A hair of height keeps them from flickering.
            Piece.Height = TrayFloor + (bSolved ? 0.0f : Order * TabLayer);
        }
    }

    for (int32 Order = 0; Order < StackOrder.Num(); ++Order)
    {
        const int32 Index = StackOrder[Order];
        FPiece& Piece = Pieces[Index];
        if (Piece.Slot != INDEX_NONE)
        {
            continue;
        }

        const bool bLarge = Index == CenterPiece;
        const double Reach = (bLarge ? CellSize : CellSize * 0.5) + TabReach;
        Piece.Height = 0.0f;
        if (Piece.Position.GetAbsMax() + Reach < TrayInnerHalf)
        {
            Piece.Height = TrayFloor;
        }
        else if (BoxesOverlap(Piece.Position, Piece.Yaw, FVector2D(Reach), FVector2D::ZeroVector, 0.0, FVector2D(TrayOuterHalf)))
        {
            Piece.Height = TrayRim;
        }

        for (int32 Other = 0; Other < PieceCount; ++Other)
        {
            const bool bBelow = Pieces[Other].Slot != INDEX_NONE || StackOrder.Find(Other) < Order;
            if (Other != Index && bBelow && !(Other == CenterPiece && bCenterTaken) &&
                Overlap(Piece, bLarge, Pieces[Other], Other == CenterPiece))
            {
                Piece.Height = FMath::Max(Piece.Height, Pieces[Other].Height + PieceThickness);
            }
        }
    }
}

FTransform ASlavicPuzzle::GetTargetTransform(int32 Index) const
{
    const FPiece& Piece = Pieces[Index];
    const float HeldAt = HeldSlot != INDEX_NONE ? MagnetHeight : HeldHeight;
    const float Height = Index == HeldPiece ? HeldAt : Piece.Height + (Index == HoveredPiece ? HoverLift : 0.0f);
    if (Index == CenterPiece && bCenterTilted)
    {
        return FTransform(FRotator(RejectedTilt, Piece.Yaw, 0.0), FVector(Piece.Position, Height + RejectedLift));
    }
    return FTransform(FRotator(0.0, Piece.Yaw, 0.0), FVector(Piece.Position, Height));
}

void ASlavicPuzzle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    bool bMoving = ShakeTime > 0.0f;
    ShakeTime = FMath::Max(0.0f, ShakeTime - DeltaSeconds);
    for (int32 Index = 0; Index < PieceCount; ++Index)
    {
        FTransform Target = GetTargetTransform(Index);
        if (Index == CenterPiece && ShakeTime > 0.0f)
        {
            const double Swing = 3.0 * FMath::Sin(ShakeTime * 55.0f) * ShakeTime / ShakeDuration;
            Target.ConcatenateRotation(FRotator(0.0, Swing, 0.0).Quaternion());
        }

        UStaticMeshComponent* Mesh = PieceMeshes[Index];
        const FTransform Current = Mesh->GetRelativeTransform();
        if (!Current.Equals(Target, 0.001))
        {
            bMoving = true;
            FTransform Next;
            const float Speed = Index == HeldPiece && HeldSlot != INDEX_NONE ? MagnetSpeed : FollowSpeed;
            Next.Blend(Current, Target, 1.0f - FMath::Exp(-Speed * DeltaSeconds));
            Mesh->SetRelativeTransform(Next.Equals(Target, 0.002) ? Target : Next);
        }
    }

    if (!bOpen && !bMoving)
    {
        SetActorTickEnabled(false);
    }
}
