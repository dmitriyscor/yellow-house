#include "SlavicFlashlight.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicCharacter.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
    const FName CrankTag(TEXT("FlashlightCrank"));
    constexpr float ChargePerClick = 1.0f / 5.0f;
    constexpr float DelayBetweenPumps = 0.25f;
    constexpr int32 MaxBufferedPumps = 4;
}

ASlavicFlashlight::ASlavicFlashlight()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
}

bool ASlavicFlashlight::UsesInventoryCharge() const
{
    return GetOwner() && GetOwner()->IsA<ASlavicCharacter>();
}

void ASlavicFlashlight::BeginPlay()
{
    Super::BeginPlay();
    if (!UsesInventoryCharge())
    {
        return;
    }

    Beam = FindComponentByClass<USpotLightComponent>();
    if (Beam && FullChargeGlow > 0.0f)
    {
        Glow = NewObject<UPointLightComponent>(this, TEXT("FlashlightGlow"));
        Glow->SetupAttachment(Beam);
        Glow->SetMobility(EComponentMobility::Movable);
        // Unphysical falloff keeps the glow even instead of burning out the hands.
        Glow->bUseInverseSquaredFalloff = false;
        Glow->LightFalloffExponent = 2.0f;
        Glow->SetAttenuationRadius(GlowRadius);
        Glow->SetCastShadows(false);
        Glow->SetSpecularScale(0.0f);
        Glow->SetLightColor(Beam->GetLightColor());
        Glow->bUseTemperature = Beam->bUseTemperature;
        Glow->Temperature = Beam->Temperature;
        Glow->RegisterComponent();
    }
    TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
    for (UStaticMeshComponent* Mesh : Meshes)
    {
        if (Mesh->ComponentHasTag(CrankTag))
        {
            Crank = Mesh;
            RestCrankRotation = Crank->GetRelativeRotation().Quaternion();
            break;
        }
    }

    SetActorEnableCollision(false);
    SetEquipped(false);
}

void ASlavicFlashlight::SetEquipped(bool bInHand)
{
    bEquipped = bInHand;
    SetActorHiddenInGame(!bEquipped);
    if (!bEquipped)
    {
        StopWinding();
    }
    RefreshBeam();
}

void ASlavicFlashlight::SetWindingInput(bool bPressed)
{
    if (!bEquipped || bWindingInputDown == bPressed)
    {
        return;
    }

    bWindingInputDown = bPressed;
    FTimerManager& Timers = GetWorldTimerManager();
    if (bPressed)
    {
        // Wait to distinguish a quiet hold from a quick tap before moving the lever.
        Timers.SetTimer(WindingHoldTimer, FTimerDelegate::CreateUObject(this, &ASlavicFlashlight::SetWinding, true),
            FMath::Max(WindingHoldThreshold, 0.05f), false);
    }
    else if (Timers.IsTimerActive(WindingHoldTimer))
    {
        Timers.ClearTimer(WindingHoldTimer);
        Pump();
    }
    else
    {
        SetWinding(false);
    }
}

void ASlavicFlashlight::SetWinding(bool bHeld)
{
    bSlowWindingHeld = bEquipped && bHeld;
    if (bSlowWindingHeld && CurrentStroke == ECrankStroke::Idle)
    {
        BeginStroke(ECrankStroke::Slow);
    }
    else if (!bSlowWindingHeld && CurrentStroke == ECrankStroke::Slow)
    {
        BeginStroke(ECrankStroke::Idle);
    }
}

void ASlavicFlashlight::Pump()
{
    if (!bEquipped)
    {
        return;
    }

    if (CurrentStroke == ECrankStroke::Fast)
    {
        PendingFastPumps = FMath::Min(PendingFastPumps + 1, MaxBufferedPumps);
    }
    else
    {
        BeginStroke(ECrankStroke::Fast);
    }
}

void ASlavicFlashlight::StopWinding()
{
    GetWorldTimerManager().ClearTimer(WindingHoldTimer);
    bWindingInputDown = false;
    bSlowWindingHeld = false;
    PendingFastPumps = 0;
    DischargeDelay = 0.0f;
    BeginStroke(ECrankStroke::Idle);
}

void ASlavicFlashlight::BeginStroke(ECrankStroke Stroke)
{
    CurrentStroke = Stroke;
    StrokeElapsed = 0.0f;
    UpdateCrank(0.0f);
    SetActorTickEnabled(Stroke != ECrankStroke::Idle || Charge > 0.0f);
}

void ASlavicFlashlight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (CurrentStroke != ECrankStroke::Idle)
    {
        UpdateStroke(DeltaSeconds);
    }
    else
    {
        // Consecutive manual pumps count as one winding session.
        const float DrainSeconds = FMath::Max(0.0f, DeltaSeconds - DischargeDelay);
        DischargeDelay = FMath::Max(0.0f, DischargeDelay - DeltaSeconds);
        Charge = FMath::Max(0.0f, Charge - DrainSeconds / FMath::Max(DischargeTime, 0.1f));
        if (Charge == 0.0f)
        {
            SetActorTickEnabled(false);
        }
    }
    RefreshBeam();
}

void ASlavicFlashlight::UpdateStroke(float DeltaSeconds)
{
    const bool bFast = CurrentStroke == ECrankStroke::Fast;
    const float Duration = FMath::Max(bFast ? SecondsPerFastClick : SecondsPerClick, 0.05f);
    const float HalfDuration = Duration * 0.5f;
    const float PreviousElapsed = StrokeElapsed;
    StrokeElapsed = FMath::Min(StrokeElapsed + DeltaSeconds, Duration);

    if (PreviousElapsed < HalfDuration && StrokeElapsed >= HalfDuration)
    {
        ChargeClick(bFast);
    }
    if (StrokeElapsed < Duration)
    {
        const float Phase = StrokeElapsed / Duration;
        UpdateCrank(FMath::SmoothStep(0.0f, 1.0f, 1.0f - FMath::Abs(2.0f * Phase - 1.0f)));
        return;
    }

    if (bFast)
    {
        DischargeDelay = DelayBetweenPumps;
    }
    if (PendingFastPumps > 0)
    {
        --PendingFastPumps;
        BeginStroke(ECrankStroke::Fast);
    }
    else
    {
        BeginStroke(bSlowWindingHeld ? ECrankStroke::Slow : ECrankStroke::Idle);
    }
}

void ASlavicFlashlight::ChargeClick(bool bFast)
{
    Charge = FMath::Min(1.0f, Charge + ChargePerClick);

    const FVector SoundLocation = GetActorLocation();
    if (CrankSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, CrankSound, SoundLocation,
            bFast ? FastClickVolume : SlowClickVolume, bFast ? 1.10f : 0.85f);
    }
    MakeNoise(bFast ? 1.0f : 0.25f, GetInstigator(), SoundLocation, 0.0f, CrankTag);
}

void ASlavicFlashlight::RefreshBeam()
{
    if (Beam)
    {
        Beam->SetIntensity(FullChargeIntensity * Charge);
        Beam->SetVisibility(bEquipped && Charge > 0.0f);
    }
    if (Glow)
    {
        Glow->SetIntensity(FullChargeGlow * Charge);
        Glow->SetVisibility(bEquipped && Charge > 0.0f);
    }
}

void ASlavicFlashlight::UpdateCrank(float SqueezeAlpha)
{
    if (Crank)
    {
        Crank->SetRelativeRotation(FQuat::Slerp(FQuat::Identity, CrankSqueeze.Quaternion(), SqueezeAlpha)
            * RestCrankRotation);
    }
}
