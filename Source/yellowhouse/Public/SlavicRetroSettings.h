#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SlavicRetroSettings.generated.h"

/** Low-resolution horror look, applied to every game world. Edit under Project Settings > Game > Retro Look. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Retro Look"))
class YELLOWHOUSE_API USlavicRetroSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    virtual FName GetCategoryName() const override { return TEXT("Game"); }

    UPROPERTY(Config, EditAnywhere, Category = "Retro Look")
    bool bEnabled = true;

    /** Desired number of image rows. The screen is divided by a whole number, so the real count is the nearest fit. */
    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "120", ClampMax = "2160"))
    int32 TargetHeight = 432;

    /** Brightness steps per color channel. Lower values make the dithering more visible. */
    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "2", ClampMax = "256"))
    int32 ColorLevels = 32;

    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "0.0", ClampMax = "2.0"))
    float Saturation = 0.75f;

    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FilmGrain = 0.35f;

    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Vignette = 0.55f;

    UPROPERTY(Config, EditAnywhere, Category = "Retro Look", meta = (ClampMin = "0.0", ClampMax = "8.0"))
    float Bloom = 0.3f;
};
