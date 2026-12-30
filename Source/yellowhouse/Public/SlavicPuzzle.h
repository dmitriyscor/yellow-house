#pragma once

#include "CoreMinimal.h"
#include "SlavicMasterItem.h"
#include "SlavicPuzzle.generated.h"

class ASlavicPlayerController;
class UCameraComponent;
class USoundBase;
class UStaticMesh;

/**
 * A 6x6 jigsaw whose four centre cells are one large piece that never fits.
 * Local axes: X is the picture's right, Y points down the picture toward the player.
 * Nothing tells the player whether a single piece is right: any piece can lie in any slot until the picture is complete.
 * Piece positions live in this actor, so leaving the puzzle keeps them. They are never inventory items.
 */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicPuzzle : public ASlavicMasterItem
{
    GENERATED_BODY()

public:
    static constexpr int32 OuterPieceCount = 32;
    static constexpr int32 CenterPiece = OuterPieceCount;
    static constexpr int32 PieceCount = OuterPieceCount + 1;

    ASlavicPuzzle();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Interact_Implementation(APawn* Interactor) override;

    /** Called by the controller when the player starts or stops looking at the puzzle. */
    void SetPuzzleOpen(bool bOpen);

    /** Move the pointer ray, in world space. Drags the held piece or updates the hovered one. */
    void SetPointer(const FVector& Origin, const FVector& Direction);

    /** Hold the hovered piece. */
    void Press();

    bool GrabPiece(int32 Index);
    /** Cursor picks the slot when the piece was not grabbed by its middle. */
    void DragTo(FVector2D Position, TOptional<FVector2D> Cursor = {});

    /** Drop the held piece. A press without a drag turns it left instead. */
    void Release();

    /** Turn the held, hovered, or last used piece to the next right angle. Negative is left, positive is right. */
    void Rotate(int32 Direction);

    /** Move the centre piece into the inventory. It stays on the table when the inventory is full. */
    bool TryTakeCenterPiece(ASlavicPlayerController& Controller);

    UFUNCTION(BlueprintPure, Category = "Puzzle")
    bool IsSolved() const { return bSolved; }

    UFUNCTION(BlueprintPure, Category = "Puzzle")
    bool IsCenterPieceTaken() const { return bCenterTaken; }

    FText GetStatusText() const;
    FVector2D GetPiecePosition(int32 Index) const { return Pieces[Index].Position; }
    float GetPieceYaw(int32 Index) const { return Pieces[Index].Yaw; }
    /** Slot the piece lies in, right or wrong. INDEX_NONE on the table. */
    int32 GetPieceSlot(int32 Index) const { return Pieces[Index].Slot; }
    int32 GetHeldSlot() const { return HeldSlot; }
    /** Slots count row by row from the picture's top left, the centre included. */
    static int32 GetHomeSlot(int32 Index);
    static FVector2D GetSlotPosition(int32 Slot);

protected:
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle")
    void OnPuzzleSolved();

    UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle")
    void OnCenterPieceRejected();

    UFUNCTION(BlueprintImplementableEvent, Category = "Puzzle")
    void OnCenterPieceTaken();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle")
    TObjectPtr<UCameraComponent> PuzzleCamera;

    UPROPERTY(VisibleAnywhere, Category = "Puzzle")
    TArray<TObjectPtr<UStaticMeshComponent>> PieceMeshes;

    /** Row by row from the picture's top left, skipping the centre. */
    UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
    TArray<TObjectPtr<UStaticMesh>> OuterMeshes;

    UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
    TObjectPtr<UStaticMesh> CenterMesh;

    /** Item granted for the centre piece. Its name, description, and icon are in the controller's Item Catalog. */
    UPROPERTY(EditAnywhere, Category = "Puzzle")
    FName CenterItemId = TEXT("5");

    /** Change it for another starting layout. */
    UPROPERTY(EditAnywhere, Category = "Puzzle")
    int32 ScatterSeed = 32;

    /** Pieces cannot be dragged outside this area. */
    UPROPERTY(EditAnywhere, Category = "Puzzle")
    FVector2D PlayAreaHalfSize = FVector2D(55.0, 32.0);

    UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
    TObjectPtr<USoundBase> PlaceSound;

    UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
    TObjectPtr<USoundBase> RejectSound;

private:
    struct FPiece
    {
        FVector2D Position = FVector2D::ZeroVector;
        float Yaw = 0.0f;
        float Height = 0.0f;
        int32 Slot = INDEX_NONE;
    };

    void Scatter();
    bool CanUse(int32 Index) const;
    /** Over the tray the held piece sits in the slot under the cursor. Elsewhere it follows the cursor freely. */
    void UpdateHeldPiece();
    void RejectCenterPiece();
    void CheckSolved();
    void SettleHeights();
    FTransform GetTargetTransform(int32 Index) const;
    static bool Overlap(const FPiece& A, bool bLargeA, const FPiece& B, bool bLargeB);

    TStaticArray<FPiece, PieceCount> Pieces;
    /** Bottom to top. The last touched piece lies on top. */
    TArray<int32> StackOrder;
    int32 HeldPiece = INDEX_NONE;
    int32 HoveredPiece = INDEX_NONE;
    int32 LastPiece = INDEX_NONE;
    /** Slot under the held piece, or INDEX_NONE outside the tray. */
    int32 HeldSlot = INDEX_NONE;
    /** Where the held piece came from. A piece it replaces goes there. */
    FPiece GrabbedFrom;
    /** Where the pointer wants the held piece, and the point under the cursor itself. */
    FVector2D DragPosition = FVector2D::ZeroVector;
    FVector2D DragCursor = FVector2D::ZeroVector;
    TOptional<FVector2D> GrabPoint;
    FVector2D GrabOffset = FVector2D::ZeroVector;
    float ShakeTime = 0.0f;
    bool bDragged = false;
    bool bOpen = false;
    bool bSolved = false;
    bool bCenterRejected = false;
    bool bCenterTilted = false;
    bool bInventoryFull = false;
    bool bCenterTaken = false;
};
