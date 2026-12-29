# yellow-house

## Retro look

Game worlds render at a low resolution with ordered dithering, reduced color, film grain, and no Lumen. Tune it under **Project Settings > Game > Retro Look**. Enter `yh.RetroLook 0` in the console to compare with the look off. Editor viewports skip the low resolution and post process.

- [SlavicRetroSubsystem.cpp](Source/yellowhouse/Private/SlavicRetroSubsystem.cpp) sets the resolution and post process. It ignores the resolution scale in the settings menu.
- [M_PP_Retro](Content/Retro/M_PP_Retro.uasset) dithers and quantizes the image.
- **Full Charge Glow** and **Glow Radius** in [BP_Flashlight](Content/Flashlight/BP_Flashlight.uasset) set the soft light around the flashlight that replaces bounced light.
