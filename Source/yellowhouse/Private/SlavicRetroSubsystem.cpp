#include "SlavicRetroSubsystem.h"

#include "Engine/Scene.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "LegacyScreenPercentageDriver.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SlavicRetroSettings.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    TAutoConsoleVariable<bool> CVarRetroLook(TEXT("yh.RetroLook"), true,
        TEXT("Toggles the low-resolution retro look at runtime for comparison."));

    class FSlavicRetroViewExtension final : public FWorldSceneViewExtension
    {
    public:
        FSlavicRetroViewExtension(const FAutoRegister& AutoRegister, UWorld* World, USlavicRetroSubsystem* InSubsystem)
            : FWorldSceneViewExtension(AutoRegister, World)
            , Subsystem(InSubsystem)
        {
        }

        virtual void SetupViewFamily(FSceneViewFamily& ViewFamily) override {}
        virtual void BeginRenderViewFamily(FSceneViewFamily& ViewFamily) override {}

        virtual void SetupView(FSceneViewFamily& ViewFamily, FSceneView& View) override
        {
            if (USlavicRetroSubsystem* Retro = Subsystem.Get())
            {
                Retro->ApplyToView(ViewFamily, View);
            }
        }

    private:
        TWeakObjectPtr<USlavicRetroSubsystem> Subsystem;
    };
}

USlavicRetroSubsystem::USlavicRetroSubsystem()
{
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Retro/M_PP_Retro.M_PP_Retro"));
    RetroMaterial = Material.Object;
}

bool USlavicRetroSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USlavicRetroSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (IsRunningDedicatedServer())
    {
        return;
    }
    if (RetroMaterial)
    {
        RetroMaterialInstance = UMaterialInstanceDynamic::Create(RetroMaterial, this);
    }
    ViewExtension = FSceneViewExtensions::NewExtension<FSlavicRetroViewExtension>(GetWorld(), this);
}

void USlavicRetroSubsystem::Deinitialize()
{
    ViewExtension.Reset();
    Super::Deinitialize();
}

int32 USlavicRetroSubsystem::GetPixelSize(int32 ViewHeight, int32 TargetHeight)
{
    return FMath::Max(1, FMath::RoundToInt32(static_cast<float>(ViewHeight) / FMath::Max(TargetHeight, 1)));
}

void USlavicRetroSubsystem::ApplyToView(FSceneViewFamily& ViewFamily, FSceneView& View)
{
    const USlavicRetroSettings& Settings = *GetDefault<USlavicRetroSettings>();
    if (!Settings.bEnabled || !CVarRetroLook.GetValueOnGameThread())
    {
        return;
    }

    // Setting the fraction here bypasses r.ScreenPercentage, which the settings menu controls.
    if (!ViewFamily.GetScreenPercentageInterface() && ViewFamily.EngineShowFlags.ScreenPercentage)
    {
        const int32 PixelSize = GetPixelSize(View.UnscaledViewRect.Height(), Settings.TargetHeight);
        // The renderer rounds up, so stay just below the exact fraction to avoid an extra row or column.
        const float Fraction = PixelSize > 1 ? 1.0f / PixelSize - 1.e-5f : 1.0f;
        ViewFamily.SecondaryViewFraction = 1.0f;
        ViewFamily.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(ViewFamily, Fraction));
    }

    FPostProcessSettings PostProcess;
    // Some levels select Lumen in their own post process volumes.
    PostProcess.bOverride_DynamicGlobalIlluminationMethod = true;
    PostProcess.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
    PostProcess.bOverride_ReflectionMethod = true;
    PostProcess.ReflectionMethod = EReflectionMethod::None;
    PostProcess.bOverride_FilmGrainIntensity = true;
    PostProcess.FilmGrainIntensity = Settings.FilmGrain;
    PostProcess.bOverride_VignetteIntensity = true;
    PostProcess.VignetteIntensity = Settings.Vignette;
    PostProcess.bOverride_BloomIntensity = true;
    PostProcess.BloomIntensity = Settings.Bloom;
    PostProcess.bOverride_MotionBlurAmount = true;
    PostProcess.MotionBlurAmount = 0.0f;
    PostProcess.bOverride_LensFlareIntensity = true;
    PostProcess.LensFlareIntensity = 0.0f;

    if (RetroMaterialInstance)
    {
        RetroMaterialInstance->SetScalarParameterValue(TEXT("Levels"), Settings.ColorLevels);
        RetroMaterialInstance->SetScalarParameterValue(TEXT("Saturation"), Settings.Saturation);
        PostProcess.AddBlendable(RetroMaterialInstance, 1.0f);
    }
    View.OverridePostProcessSettings(PostProcess, 1.0f);
}
