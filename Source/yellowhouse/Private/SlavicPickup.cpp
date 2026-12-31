#include "SlavicPickup.h"

#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "SlavicPlayerController.h"

ASlavicPickup::ASlavicPickup()
{
#if WITH_EDITORONLY_DATA
    // Streaming the actor back in would bring back an item the player already took.
    bIsSpatiallyLoaded = false;
#endif
}

void ASlavicPickup::Interact_Implementation(APawn* Interactor)
{
    if (ASlavicPlayerController* Controller = Interactor ? Interactor->GetController<ASlavicPlayerController>() : nullptr)
    {
        TryPickUp(*Controller);
    }
}

bool ASlavicPickup::TryPickUp(ASlavicPlayerController& Controller)
{
    if (bPickedUp || !Controller.TryPickUpInventoryItem(ItemId))
    {
        return false;
    }

    Controller.OnInventoryItemDiscarded.RemoveAll(this);
    Controller.OnInventoryItemDiscarded.AddUObject(this, &ASlavicPickup::HandleItemDiscarded);
    SetPickedUp(true);
    UGameplayStatics::PlaySoundAtLocation(this, PickUpSound, GetActorLocation());
    return true;
}

void ASlavicPickup::HandleItemDiscarded(FName DiscardedItemId)
{
    if (DiscardedItemId == ItemId)
    {
        SetPickedUp(false);
    }
}

void ASlavicPickup::SetPickedUp(bool bInPickedUp)
{
    bPickedUp = bInPickedUp;
    SetActorHiddenInGame(bPickedUp);
    SetActorEnableCollision(!bPickedUp);
}
