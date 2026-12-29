#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlavicFlashlight.generated.h"

class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class USoundBase;

UCLASS(Blueprintable)
class YELLOWHOUSE_API ASlavicFlashlight : public AActor
{
    GENERATED_BODY()

public:
    ASlavicFlashlight();

    virtual void Tick(float DeltaSeconds) override;

    void SetEquipped(bool bInHand);
    void SetWindingInput(bool bPressed);
    void SetWinding(bool bHeld);
    void Pump();
    void StopWinding();

    UFUNCTION(BlueprintPure, Category = "Flashlight")
    bool UsesInventoryCharge() const;

    UFUNCTION(BlueprintPure, Category = "Flashlight")
    float GetCharge() const { return Charge; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.05", Units = "s"))
    float SecondsPerClick = 0.64f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.05", Units = "s"))
    float SecondsPerFastClick = 0.16f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.05", Units = "s"))
    float WindingHoldThreshold = 0.22f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.1", Units = "s"))
    float DischargeTime = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.0"))
    float FullChargeIntensity = 12.0f;

    /** Unitless brightness of the shadowless glow that stands in for light bounced off nearby walls. Zero disables it. */
    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "0.0"))
    float FullChargeGlow = 0.15f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight", meta = (ClampMin = "1.0", Units = "cm"))
    float GlowRadius = 300.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight")
    FRotator CrankSqueeze = FRotator(0.0, 0.0, 12.0);

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight|Sound")
    TObjectPtr<USoundBase> CrankSound;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight|Sound", meta = (ClampMin = "0.0"))
    float SlowClickVolume = 0.35f;

    UPROPERTY(EditDefaultsOnly, Category = "Flashlight|Sound", meta = (ClampMin = "0.0"))
    float FastClickVolume = 1.0f;

private:
    enum class ECrankStroke : uint8 { Idle, Slow, Fast };

    void BeginStroke(ECrankStroke Stroke);
    void UpdateStroke(float DeltaSeconds);
    void ChargeClick(bool bFast);
    void RefreshBeam();
    void UpdateCrank(float SqueezeAlpha);

    UPROPERTY(Transient)
    TObjectPtr<USpotLightComponent> Beam;

    UPROPERTY(Transient)
    TObjectPtr<UPointLightComponent> Glow;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Crank;

    FQuat RestCrankRotation = FQuat::Identity;
    float Charge = 0.0f;
    float StrokeElapsed = 0.0f;
    float DischargeDelay = 0.0f;
    FTimerHandle WindingHoldTimer;
    ECrankStroke CurrentStroke = ECrankStroke::Idle;
    bool bEquipped = false;
    bool bWindingInputDown = false;
    bool bSlowWindingHeld = false;
    int32 PendingFastPumps = 0;
};
