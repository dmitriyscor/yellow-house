#include "SlavicDoor.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicCharacter.h"

namespace
{
    /** Swing speed per remaining degree, so the leaf slows down before it stops. */
    constexpr float SlowdownRate = 2.5f;
    constexpr float RushedSlowdownRate = 12.0f;
    constexpr float MinOpeningSpeed = 3.0f;
    /** A long frame must not carry the leaf through a pawn. */
    constexpr float MaxStep = 0.05f;
}

ASlavicDoor::ASlavicDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    KnobMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KnobMesh"));
    KnobMesh->SetupAttachment(ItemMesh);
    KnobMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASlavicDoor::BeginPlay()
{
    Super::BeginPlay();
    ClosedRotation = GetActorQuat();
}

void ASlavicDoor::Interact_Implementation(APawn* Interactor)
{
    if (bUnlatching)
    {
        return;
    }

    const ASlavicCharacter* Character = Cast<ASlavicCharacter>(Interactor);
    const bool bSprinting = Character && Character->IsSprinting();
    if (IsClosed())
    {
        // A positive angle moves the leaf toward local +X, so a pawn on that side gets a negative one.
        const bool bPawnInFront = Interactor
            && GetActorTransform().InverseTransformPosition(Interactor->GetActorLocation()).X > 0.0;
        OpenSign = bPawnInFront ? -1.0f : 1.0f;
        TargetAngle = OpenSign * OpenAngle;
        bRushed = bSprinting;
        bUnlatching = true;
        PlayAtKnob(UnlatchSound);
    }
    else
    {
        TargetAngle = TargetAngle == 0.0f ? OpenSign * OpenAngle : 0.0f;
        bRushed = bSprinting && TargetAngle != 0.0f;
        StartCreak();
    }
    bMoving = true;
    SetActorTickEnabled(true);
}

void ASlavicDoor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    KnobAlpha = FMath::FInterpConstantTo(KnobAlpha, bUnlatching ? 1.0f : 0.0f, DeltaSeconds,
        1.0f / (bRushed ? SprintKnobTime : KnobTime));
    KnobMesh->SetRelativeRotation(FQuat(FVector::ForwardVector,
        FMath::DegreesToRadians(KnobAngle * FMath::SmoothStep(0.0f, 1.0f, KnobAlpha))));

    if (bUnlatching)
    {
        if (KnobAlpha < 1.0f)
        {
            return;
        }
        bUnlatching = false;
        StartCreak();
    }

    if (bMoving)
    {
        Swing(FMath::Min(DeltaSeconds, MaxStep));
    }
    else if (KnobAlpha == 0.0f)
    {
        SetActorTickEnabled(false);
    }
}

void ASlavicDoor::Swing(float DeltaSeconds)
{
    const float Remaining = TargetAngle - Angle;
    const float TopSpeed = bRushed ? SprintMaxSpeed : MaxSpeed;
    const float SlowestSpeed = FMath::Min(TargetAngle == 0.0f ? LatchSpeed : MinOpeningSpeed, TopSpeed);
    const float WantedSpeed = FMath::Clamp(FMath::Abs(Remaining) * (bRushed ? RushedSlowdownRate : SlowdownRate),
        SlowestSpeed, TopSpeed);
    Velocity = FMath::FInterpConstantTo(Velocity, FMath::Sign(Remaining) * WantedSpeed, DeltaSeconds,
        bRushed ? SprintAcceleration : Acceleration);

    // A reversed leaf keeps its speed for a moment, but never leaves the range between closed and open.
    float NewAngle = OpenSign * FMath::Clamp(OpenSign * (Angle + Velocity * DeltaSeconds), 0.0f, OpenAngle);
    const bool bArrived = (TargetAngle - NewAngle) * Remaining <= 0.0f;
    if (bArrived)
    {
        NewAngle = TargetAngle;
    }

    if (IsPawnInWay(NewAngle))
    {
        StopSwing();
        return;
    }

    Angle = NewAngle;
    SetActorRotation(GetLeafRotation(Angle));
    if (bArrived)
    {
        StopSwing();
        if (Angle == 0.0f)
        {
            PlayAtKnob(CloseSound);
        }
    }
}

void ASlavicDoor::StopSwing()
{
    Velocity = 0.0f;
    bMoving = false;
    if (Creak)
    {
        Creak->FadeOut(0.15f, 0.0f);
        Creak = nullptr;
    }
}

void ASlavicDoor::StartCreak()
{
    if (Creak)
    {
        Creak->FadeOut(0.1f, 0.0f);
    }
    Creak = UGameplayStatics::SpawnSoundAttached(CreakSound, ItemMesh, NAME_None, FVector(0.0, 0.0, 100.0),
        EAttachLocation::KeepRelativeOffset, true, 1.0f,
        FMath::FRandRange(0.92f, 1.08f) * (bRushed ? 1.4f : 1.0f), 0.0f, SoundAttenuation);
}

void ASlavicDoor::PlayAtKnob(USoundBase* Sound) const
{
    UGameplayStatics::PlaySoundAtLocation(this, Sound, KnobMesh->GetComponentLocation(), 1.0f,
        FMath::FRandRange(0.96f, 1.04f), 0.0f, SoundAttenuation);
}

FQuat ASlavicDoor::GetLeafRotation(float InAngle) const
{
    return ClosedRotation * FQuat(FVector::UpVector, FMath::DegreesToRadians(InAngle));
}

bool ASlavicDoor::IsPawnInWay(float NewAngle) const
{
    const float Direction = FMath::Sign(NewAngle - Angle);
    if (Direction == 0.0f)
    {
        return false;
    }

    TArray<FOverlapResult> Overlaps;
    FComponentQueryParams Params(SCENE_QUERY_STAT(SlavicDoor), this);
    GetWorld()->ComponentOverlapMulti(Overlaps, ItemMesh, GetActorLocation(), GetLeafRotation(NewAngle), Params,
        FCollisionObjectQueryParams(ECC_Pawn));
    for (const FOverlapResult& Overlap : Overlaps)
    {
        const AActor* Pawn = Overlap.GetActor();
        if (Pawn && Overlap.GetComponent() == Pawn->GetRootComponent()
            && GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation()).X * Direction > 0.0)
        {
            return true;
        }
    }
    return false;
}
