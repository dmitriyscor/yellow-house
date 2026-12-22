#include "SlavicMasterItem.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogSlavicInteraction, Log, All);

ASlavicMasterItem::ASlavicMasterItem()
{
    ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
    SetRootComponent(ItemMesh);
    ItemMesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
}

void ASlavicMasterItem::Interact_Implementation(APawn* Interactor)
{
    UE_LOG(LogSlavicInteraction, Display, TEXT("%s interacted with %s."), *GetNameSafe(Interactor), *GetName());
}
