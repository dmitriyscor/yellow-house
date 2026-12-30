#pragma once

#include "CoreMinimal.h"
#include "SlavicMasterItem.h"
#include "SlavicDoor.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

/**
 * A hinged door. The knob turns first, then the leaf swings away from whoever opened it.
 * ItemMesh is the leaf. Its origin is the hinge, local Z is the hinge axis, and the leaf lies along local Y.
 * The door is closed at the rotation it is placed with.
 */
UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicDoor : public ASlavicMasterItem
{
    GENERATED_BODY()

public:
    ASlavicDoor();

    virtual void Tick(float DeltaSeconds) override;
    /** Opens a closed door, and reverses one that is ajar or moving. A sprinting character throws it open. */
    virtual void Interact_Implementation(APawn* Interactor) override;

    /** Signed degrees from the closed position. */
    UFUNCTION(BlueprintPure, Category = "Door")
    float GetDoorAngle() const { return Angle; }

    UFUNCTION(BlueprintPure, Category = "Door")
    bool IsClosed() const { return Angle == 0.0f && !bMoving; }

protected:
    virtual void BeginPlay() override;

    /** Both knobs. The origin is the axis they turn around, along local X. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<UStaticMeshComponent> KnobMesh;

    /** The frame of a single door is hit a little past 90 degrees. */
    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "5.0", ClampMax = "175.0", Units = "deg"))
    float OpenAngle = 88.0f;

    /** Fastest swing, in degrees per second. */
    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "10.0"))
    float MaxSpeed = 95.0f;

    /** How quickly the heavy leaf gains speed, in degrees per second squared. */
    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "10.0"))
    float Acceleration = 240.0f;

    /** Speed the leaf still has when it falls into the latch, in degrees per second. */
    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "1.0"))
    float LatchSpeed = 30.0f;

    UPROPERTY(EditAnywhere, Category = "Door", meta = (Units = "deg"))
    float KnobAngle = 55.0f;

    /** Time the knob takes to turn before the leaf moves. */
    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "0.01", Units = "s"))
    float KnobTime = 0.22f;

    /** Used instead of Max Speed when a sprinting character opens the door. */
    UPROPERTY(EditAnywhere, Category = "Door|Sprint", meta = (ClampMin = "10.0"))
    float SprintMaxSpeed = 500.0f;

    /** High enough for the leaf to clear the doorway before the runner reaches it. */
    UPROPERTY(EditAnywhere, Category = "Door|Sprint", meta = (ClampMin = "10.0"))
    float SprintAcceleration = 6000.0f;

    UPROPERTY(EditAnywhere, Category = "Door|Sprint", meta = (ClampMin = "0.01", Units = "s"))
    float SprintKnobTime = 0.05f;

    UPROPERTY(EditAnywhere, Category = "Door|Sound")
    TObjectPtr<USoundBase> UnlatchSound;

    UPROPERTY(EditAnywhere, Category = "Door|Sound")
    TObjectPtr<USoundBase> CreakSound;

    UPROPERTY(EditAnywhere, Category = "Door|Sound")
    TObjectPtr<USoundBase> CloseSound;

    UPROPERTY(EditAnywhere, Category = "Door|Sound")
    TObjectPtr<USoundAttenuation> SoundAttenuation;

private:
    void Swing(float DeltaSeconds);
    void StopSwing();
    void StartCreak();
    void PlayAtKnob(USoundBase* Sound) const;
    FQuat GetLeafRotation(float InAngle) const;
    /** True when a pawn stands where the leaf is about to go. Pawns behind the leaf do not count. */
    bool IsPawnInWay(float NewAngle) const;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Creak;

    FQuat ClosedRotation = FQuat::Identity;
    float Angle = 0.0f;
    float Velocity = 0.0f;
    float TargetAngle = 0.0f;
    float KnobAlpha = 0.0f;
    /** Side the door opens to: 1 toward local +X, -1 toward local -X. */
    float OpenSign = 1.0f;
    /** Thrown open by a sprinting character. */
    bool bRushed = false;
    bool bUnlatching = false;
    bool bMoving = false;
};
