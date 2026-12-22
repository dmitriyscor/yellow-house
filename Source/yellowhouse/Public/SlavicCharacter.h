#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SlavicCharacterTypes.h"
#include "SlavicCharacter.generated.h"

class ASlavicFlashlight;
class UAnimNotify;
class UAnimSequence;
class UCameraComponent;
class USkeletalMeshComponent;
namespace EAnimationMode { enum Type : int; }

UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ASlavicCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;
    virtual void UnPossessed() override;
    virtual void Jump() override;

    UFUNCTION(BlueprintCallable, Category = "Slavic|Input")
    void ApplyMoveInput(FVector2D Value);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Input")
    void ApplyLookInput(FVector2D Value);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Interaction")
    void TryInteract();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Input")
    void RequestJump();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Input")
    void ReleaseJump();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Stance")
    void RequestSprint(bool bPressed = true);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Stance")
    void RequestCrouch(bool bPressed = true);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Stance")
    void RequestProne();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Stance")
    void RequestStand();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Flashlight")
    void ToggleFlashlight();

    UFUNCTION(BlueprintCallable, Category = "Slavic|Flashlight")
    void RequestFlashlightWinding(bool bHeld);

    UFUNCTION(BlueprintCallable, Category = "Slavic|Flashlight")
    void RequestFlashlightPump();

    void HandleFlashlightWindingInput(bool bPressed);
    void StopFlashlightWinding();

    UFUNCTION(BlueprintPure, Category = "Slavic|Flashlight")
    bool IsFlashlightEquipped() const { return bFlashlightEquipped; }

    bool GetInventoryFlashlightCharge(float& ChargeFraction) const;

    UFUNCTION(BlueprintPure, Category = "Slavic|Footsteps")
    static float GetFootstepVolumeMultiplier(const AActor* FootstepOwner);

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    bool CanOccupyStance(ECharacterStance Stance) const;

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    bool CanTransitionToStance(ECharacterStance Stance) const;

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    ECharacterStance GetCurrentStance() const { return CurrentStance; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    ECharacterStance GetTargetStance() const { return TargetStance; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    bool IsSprinting() const { return CurrentStance == ECharacterStance::Sprinting; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    bool IsCrouching() const { return CurrentStance == ECharacterStance::Crouching; }

    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    bool IsProning() const { return CurrentStance == ECharacterStance::Proning; }

    /** Physical capsule progress from the current transition's start to its target. */
    UFUNCTION(BlueprintPure, Category = "Slavic|Stance")
    float GetStanceAlpha() const { return StanceAlpha; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void PostInitializeComponents() override;
    virtual void OnMovementModeChanged(EMovementMode PreviousMode, uint8 PreviousCustomMode) override;
    virtual bool CanJumpInternal_Implementation() const override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Slavic|Stance")
    void OnStanceChangeBlocked(ECharacterStance AttemptedStance);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slavic|Camera")
    TObjectPtr<UCameraComponent> FirstPersonCameraComponent;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Interaction", meta = (ClampMin = "0.0", Units = "cm"))
    float InteractionDistance = 200.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Footsteps")
    TSubclassOf<UAnimNotify> FootstepNotifyClass;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Footsteps", meta = (ClampMin = "1.0", Units = "cm"))
    float FootstepDistance = 140.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    TSubclassOf<ASlavicFlashlight> FlashlightClass;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    TObjectPtr<UAnimSequence> FlashlightHoldPose;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    FName FlashlightArmsTag = TEXT("FlashlightArms");

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    FName FlashlightGripSocket = TEXT("hand_r");

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    FTransform FlashlightGrip = FTransform::Identity;

    UPROPERTY(EditDefaultsOnly, Category = "Slavic|Flashlight")
    FVector FlashlightArmsOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance")
    FStanceConfig StandingConfig;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance")
    FStanceConfig CrouchingConfig;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance")
    FStanceConfig ProningConfig;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance", meta = (ClampMin = "1.0", Units = "cm"))
    float CapsuleRadius = 30.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance", meta = (ClampMin = "0.0", Units = "cm"))
    float ClearanceSkinWidth = 0.5f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance", meta = (ClampMin = "0.01"))
    float StanceTransitionSpeed = 6.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Camera", meta = (ClampMin = "0.01"))
    float CameraTransitionSpeed = 5.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Stance")
    bool bToggleCrouch = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Sprint", meta = (ClampMin = "0.0"))
    float SprintMaxWalkSpeed = 700.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Slavic|Sprint", meta = (ClampMin = "0.0"))
    float SprintMaxAcceleration = 2400.0f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slavic|Stance")
    ECharacterStance CurrentStance = ECharacterStance::Standing;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Slavic|Stance")
    ECharacterStance TargetStance = ECharacterStance::Standing;

private:
    UFUNCTION()
    void UpdateFootsteps(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);

    const FStanceConfig& GetConfig(ECharacterStance Stance) const;
    float GetStanceHalfHeight(ECharacterStance Stance) const;
    bool CanFitCapsuleHeight(float TargetHalfHeight) const;
    bool IsFullyUpright() const;
    bool MeetsSprintConditions() const;
    bool TrySetTargetStance(ECharacterStance Stance);
    void ResolveBlockedGrowth(ECharacterStance AttemptedStance);
    void SetTargetStance(ECharacterStance Stance);
    void UpdateSprint();
    void UpdateCapsule(float DeltaSeconds);
    void UpdateCamera(float DeltaSeconds);
    void ApplyMovementTuning();

    FVector2D MoveInput = FVector2D::ZeroVector;
    double DistanceSinceFootstep = 0.0;
    float TransitionStartHalfHeight = 60.0f;
    float StanceAlpha = 1.0f;
    bool bSprintHeld = false;
    bool bCrouchHeld = false;

    UPROPERTY(Transient)
    TObjectPtr<ASlavicFlashlight> InventoryFlashlight;

    UPROPERTY(Transient)
    TObjectPtr<USkeletalMeshComponent> FlashlightArms;

    FVector SavedArmsLocation = FVector::ZeroVector;
    EAnimationMode::Type SavedArmsAnimationMode{};
    bool bFlashlightEquipped = false;
};
