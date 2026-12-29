# First-person character

## Character Movement

Walk with **WASD** or the **left stick**. Hold **Left Shift** or click and hold **L3** to sprint while moving forward on the ground. Toggle crouch with **C**, **Left Ctrl**, or **Circle**, and toggle crawl with **X** or **R3**. Crouching and crawling lower the camera and collision capsule and reduce movement speed. Returning to a taller stance requires enough overhead clearance.

- [SlavicCharacter.cpp](Source/yellowhouse/Private/SlavicCharacter.cpp), [SlavicCharacter.h](Source/yellowhouse/Public/SlavicCharacter.h), and [SlavicCharacterTypes.h](Source/yellowhouse/Public/SlavicCharacterTypes.h) handle movement, stance transitions, collision checks, and camera height.
- [SlavicPlayerController.cpp](Source/yellowhouse/Private/SlavicPlayerController.cpp), [BP_SlavicController](Content/FirstPerson/BP_SlavicController.uasset), and [IMC_CharacterOnFoot](Content/MenuSystemPro/Blueprints/Input/CharacterOnFoot/IMC_CharacterOnFoot.uasset) route and map gameplay inputs. [BP_FirstPersonCharacter](Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset) holds the character defaults.

## Flashlight

Press **F** or **Triangle** to draw or stow the flashlight. Hold **right mouse**, **R**, or **R2** to wind slowly and quietly, or tap it rapidly for faster, louder pumps. Five pumps charge it fully from empty. The beam dims as charge drains, and charge keeps draining while stowed.

- [SlavicCharacter.cpp](Source/yellowhouse/Private/SlavicCharacter.cpp) spawns one flashlight at startup and attaches it to the right hand. [BP_FirstPersonCharacter](Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset) sets the grip and [FP_FlashlightHold](Content/FirstPerson/Hands/FP_FlashlightHold.uasset) supplies the pose.
- [SlavicFlashlight.cpp](Source/yellowhouse/Private/SlavicFlashlight.cpp) and [SlavicFlashlight.h](Source/yellowhouse/Public/SlavicFlashlight.h) handle winding, charge, and brightness. [BP_Flashlight](Content/Flashlight/BP_Flashlight.uasset) supplies the model, light, and sound settings.

## Footsteps

Footsteps trigger after a set distance of grounded movement. The default spacing is **140 cm** for walking and crouching, and sprinting uses **1.5×** that distance. Crouched footsteps play at **50% volume**. Crawling produces no footsteps.

- [SlavicCharacter.cpp](Source/yellowhouse/Private/SlavicCharacter.cpp) tracks distance and sets the stance volume. Set **Footstep Distance** in [BP_FirstPersonCharacter](Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset) under **Class Defaults → Slavic → Footsteps**.
- [BP_Footstep](Content/Footsteps/BP_Footstep.uasset) traces the floor and selects a cue from its physical surface type. Untagged floors use the pavement cue. The assets live in [Footsteps](Content/Footsteps).

## Interaction

Aim at an interactable object and press **E** or **left-click** to use it. [Interactable item list](Interactable.md)

## Tab Menu

Press **Tab** for Inventory or **N** for Notebook. Press the active page’s key again to close it, or use **Esc** or **Exit** from either page. You can also switch pages using the top tabs. In Inventory, use the **left and right arrow keys** to cycle through the item wheel and read the selected item’s description. The bottom status bar shows the flashlight’s live charge. Map and Notes are planned for the Notebook.

[SlavicTabMenu.cpp](Source/yellowhouse/Private/SlavicTabMenu.cpp) handles menu input, page switching, and item selection. [WBP_TabMenu](Content/TabMenu/WBP_TabMenu.uasset) provides the layout. The [Widget Blueprint setup guide](Docs/TabMenuSetup.md) covers wiring buttons and refreshing the UI from the controller.

## Chest

Interact with a chest to move items between the inventory and storage. Click an item, or select it with the **arrow keys** and press **Enter**, to move it to the other side. Close the chest with **Esc**, **Tab**, or **Circle**. Every chest shows the same contents. Storage has no limit, and the inventory still holds three items. The flashlight cannot be drawn while it is stored. Like the inventory, storage resets when the level is reloaded.

- [SlavicTabMenu.cpp](Source/yellowhouse/Private/SlavicTabMenu.cpp) keeps the stored items on the player controller, next to the inventory, and moves items between them.
- [SlavicChest.cpp](Source/yellowhouse/Private/SlavicChest.cpp) opens the menu. To add a chest, place another [BP_Chest](Content/Interactables/FirstPerson/BP_Chest.uasset). Swap the placeholder cube in its **Item Mesh** component.
- [SlavicChestWidget.cpp](Source/yellowhouse/Private/SlavicChestWidget.cpp) fills the menu. Edit the layout in [WBP_Chest](Content/Chest/WBP_Chest.uasset) and [WBP_ChestSlot](Content/Chest/WBP_ChestSlot.uasset), and keep the names of widgets marked as variables.
