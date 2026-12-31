#pragma once

#include "CoreMinimal.h"
#include "SlavicMasterItem.h"
#include "SlavicPaintingPuzzle.generated.h"

class ASlavicPaintingPuzzle;
class ASlavicPlayerController;
class UTextRenderComponent;
class USoundBase;

/**
 * A place on the wall for one painting. Local X points out of the wall.
 * Interacting hangs the painting when the player carries it, and turns a hung painting by 180 degrees.
 */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicPaintingSlot : public ASlavicMasterItem
{
    GENERATED_BODY()

public:
    ASlavicPaintingSlot();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Interact_Implementation(APawn* Interactor) override;

    /** Move the painting from the inventory to the wall. Returns false when the player does not carry it. */
    bool TryHangPainting(ASlavicPlayerController& Controller);

    /** Turn the hung painting by 180 degrees. */
    bool TurnPainting();

    UFUNCTION(BlueprintPure, Category = "Painting")
    bool HasPainting() const { return bHasPainting; }

    UFUNCTION(BlueprintPure, Category = "Painting")
    bool IsUpsideDown() const { return bUpsideDown; }

    /** True when the painting hangs still and the right way round for the puzzle. */
    bool IsRight() const { return bHasPainting && !IsActorTickEnabled() && bUpsideDown == bSolutionUpsideDown; }

    void SetPuzzle(ASlavicPaintingPuzzle& InPuzzle) { Puzzle = &InPuzzle; }

protected:
    /** Item ID of the only painting that fits here. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Painting")
    FName PaintingItemId;

    /** Whether the painting must hang upside down to solve the puzzle. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Painting")
    bool bSolutionUpsideDown = false;

    /** Text under the empty place. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Painting")
    FText Label;

    /** Degrees per second. */
    UPROPERTY(EditAnywhere, Category = "Painting", meta = (ClampMin = "1.0"))
    float TurnSpeed = 300.0f;

    /** Set its mesh to the painting that belongs here. It stays hidden until the player hangs it. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Painting")
    TObjectPtr<UStaticMeshComponent> PaintingMesh;

    /** Mark on the wall behind the painting. It also catches the interaction trace while the place is empty. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Painting")
    TObjectPtr<UStaticMeshComponent> BackPlate;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Painting")
    TObjectPtr<UTextRenderComponent> LabelText;

    UPROPERTY(EditDefaultsOnly, Category = "Painting")
    TObjectPtr<USoundBase> HangSound;

    UPROPERTY(EditDefaultsOnly, Category = "Painting")
    TObjectPtr<USoundBase> TurnSound;

private:
    void SetPaintingAngle(float Angle);

    TWeakObjectPtr<ASlavicPaintingPuzzle> Puzzle;
    float CurrentAngle = 0.0f;
    bool bHasPainting = false;
    bool bUpsideDown = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSlavicPaintingPuzzleSolved);

/** Watches a set of painting slots. Solved when every slot holds its painting the right way round. */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicPaintingPuzzle : public AActor
{
    GENERATED_BODY()

public:
    ASlavicPaintingPuzzle();

    void SetSlots(const TArray<ASlavicPaintingSlot*>& InSlots);

    /** Called by a slot after its painting is hung or stops turning. */
    void CheckSolved();

    UFUNCTION(BlueprintPure, Category = "Puzzle")
    bool IsSolved() const { return bSolved; }

    /** Fires once. Use it to hand out the artifact. */
    UPROPERTY(BlueprintAssignable, Category = "Puzzle")
    FSlavicPaintingPuzzleSolved OnSolved;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
    TArray<TObjectPtr<ASlavicPaintingSlot>> Slots;

    UPROPERTY(EditDefaultsOnly, Category = "Puzzle")
    TObjectPtr<USoundBase> SolvedSound;

private:
    bool bSolved = false;
};
