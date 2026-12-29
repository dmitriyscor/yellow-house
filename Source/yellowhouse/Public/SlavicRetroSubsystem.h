#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SlavicRetroSubsystem.generated.h"

class FSceneView;
class FSceneViewFamily;
class ISceneViewExtension;
class UMaterialInstanceDynamic;
class UMaterialInterface;

/** Renders game worlds at a low resolution and adds the retro post process. Editor viewports are unaffected. */
UCLASS()
class YELLOWHOUSE_API USlavicRetroSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    USlavicRetroSubsystem();

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void ApplyToView(FSceneViewFamily& ViewFamily, FSceneView& View);

    /** Whole number of screen pixels covered by one rendered pixel. */
    static int32 GetPixelSize(int32 ViewHeight, int32 TargetHeight);

protected:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
    /** Referenced from the class defaults so that it is cooked. */
    UPROPERTY()
    TObjectPtr<UMaterialInterface> RetroMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> RetroMaterialInstance;

    TSharedPtr<ISceneViewExtension, ESPMode::ThreadSafe> ViewExtension;
};
