#include "SlavicChest.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "SlavicPlayerController.h"
#include "UObject/ConstructorHelpers.h"

ASlavicChest::ASlavicChest()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    ItemMesh->SetStaticMesh(Cube.Object);
}

void ASlavicChest::Interact_Implementation(APawn* Interactor)
{
    if (ASlavicPlayerController* Controller = Interactor ? Interactor->GetController<ASlavicPlayerController>() : nullptr)
    {
        Controller->OpenChest(ChestWidgetClass);
    }
}
