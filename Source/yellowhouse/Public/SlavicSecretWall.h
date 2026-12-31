#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlavicSecretWall.generated.h"

class ASlavicPaintingPuzzle;
class USoundBase;
class UStaticMeshComponent;

/**
 * A piece of wall that swings open like a door, once, when a puzzle is solved.
 * Local X runs along the wall from the hinge, and local Y points into the room it opens toward.
 */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicSecretWall : public AActor
{
    GENERATED_BODY()

public:
    ASlavicSecretWall();

    virtual void Tick(float DeltaSeconds) override;

    /** Starts the swing. Runs by itself when Puzzle is solved. */
    UFUNCTION(BlueprintCallable, Category = "Secret Wall")
    void Open();

    UFUNCTION(BlueprintPure, Category = "Secret Wall")
    bool IsFullyOpen() const { return Progress >= 1.0f; }

    float GetAngle() const { return GetPanelRotation(Progress).Rotator().Yaw; }

protected:
    virtual void BeginPlay() override;

    /** Turns around the hinge. Attach everything that moves with the wall to it. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret Wall")
    TObjectPtr<USceneComponent> Panel;

    /** The side facing the room. The wall waits while a pawn stands in the way of this mesh. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Secret Wall")
    TObjectPtr<UStaticMeshComponent> FrontMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Secret Wall")
    TObjectPtr<ASlavicPaintingPuzzle> Puzzle;

    /** At 90 the trim of BP_SecretWall meets the wall without gaps. */
    UPROPERTY(EditAnywhere, Category = "Secret Wall", meta = (ClampMin = "1.0", ClampMax = "175.0", Units = "deg"))
    float OpenAngle = 90.0f;

    UPROPERTY(EditAnywhere, Category = "Secret Wall", meta = (ClampMin = "0.1", Units = "s"))
    float OpenTime = 4.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Secret Wall")
    TObjectPtr<USoundBase> OpenSound;

private:
    FQuat GetPanelRotation(float InProgress) const;
    bool IsPawnInWay(float NewProgress) const;

    float Progress = 0.0f;
};
