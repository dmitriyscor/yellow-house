#include "SlavicSecretWall.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicPaintingPuzzle.h"

namespace
{
    /** A long frame must not carry the wall through a pawn. */
    constexpr float MaxStep = 0.05f;
}

ASlavicSecretWall::ASlavicSecretWall()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
#if WITH_EDITORONLY_DATA
    // Streaming the actor out would close the wall again.
    bIsSpatiallyLoaded = false;
#endif

    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Panel = CreateDefaultSubobject<USceneComponent>(TEXT("Panel"));
    Panel->SetupAttachment(RootComponent);
    FrontMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontMesh"));
    FrontMesh->SetupAttachment(Panel);
}

void ASlavicSecretWall::BeginPlay()
{
    Super::BeginPlay();
    if (Puzzle)
    {
        Puzzle->OnSolved.AddUniqueDynamic(this, &ASlavicSecretWall::Open);
    }
}

void ASlavicSecretWall::Open()
{
    if (IsActorTickEnabled() || IsFullyOpen())
    {
        return;
    }
    SetActorTickEnabled(true);
    UGameplayStatics::PlaySoundAtLocation(this, OpenSound, FrontMesh->Bounds.Origin);
}

void ASlavicSecretWall::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float NewProgress = FMath::Min(Progress + FMath::Min(DeltaSeconds, MaxStep) / OpenTime, 1.0f);
    if (IsPawnInWay(NewProgress))
    {
        return;
    }

    Progress = NewProgress;
    Panel->SetRelativeRotation(GetPanelRotation(Progress));
    if (IsFullyOpen())
    {
        SetActorTickEnabled(false);
    }
}

FQuat ASlavicSecretWall::GetPanelRotation(float InProgress) const
{
    return FQuat(FVector::UpVector, FMath::DegreesToRadians(OpenAngle * FMath::SmoothStep(0.0f, 1.0f, InProgress)));
}

bool ASlavicSecretWall::IsPawnInWay(float NewProgress) const
{
    if (!FrontMesh->GetStaticMesh())
    {
        return false;
    }

    const FTransform NewPanel = FTransform(GetPanelRotation(NewProgress), Panel->GetRelativeLocation()) * GetActorTransform();
    const FTransform NewFront = FrontMesh->GetRelativeTransform() * NewPanel;
    TArray<FOverlapResult> Overlaps;
    FComponentQueryParams Params(SCENE_QUERY_STAT(SlavicSecretWall), this);
    GetWorld()->ComponentOverlapMulti(Overlaps, FrontMesh, NewFront.GetLocation(), NewFront.GetRotation(), Params,
        FCollisionObjectQueryParams(ECC_Pawn));
    for (const FOverlapResult& Overlap : Overlaps)
    {
        // A pawn behind the wall is not in its way.
        const AActor* Pawn = Overlap.GetActor();
        if (Pawn && Overlap.GetComponent() == Pawn->GetRootComponent()
            && NewPanel.InverseTransformPosition(Pawn->GetActorLocation()).Y > 0.0)
        {
            return true;
        }
    }
    return false;
}
