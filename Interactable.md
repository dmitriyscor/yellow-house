# Interactable

First-person interactables in `/Game/Interactables/FirstPerson`. The status reflects that the latest Blueprint revisions are awaiting a Play mode check.

| Item num | Item name | Functionality | Status |
| --- | --- | --- | --- |
| 1 | [BP_MasterItem](Content/Interactables/FirstPerson/BP_MasterItem.uasset) | Provides the reusable `Interact` event that child Blueprints can override. | release ready |
| 2 | [BP_Lamp](Content/Interactables/FirstPerson/BP_Lamp.uasset) | Toggles a warm tabletop light and plays the matching switch sound. | release ready |
| 3 | [BP_Chest](Content/Interactables/FirstPerson/BP_Chest.uasset) | Opens item storage shared by every chest. Uses a placeholder cube. | awaiting Play mode check |
| 4 | [BP_Puzzle](Content/Interactables/FirstPerson/BP_Puzzle.uasset) | Opens a 32-piece jigsaw. Its last centre piece does not fit and becomes an inventory item. Uses a placeholder picture and sounds. | awaiting Play mode check |
| 5 | [BP_Door](Content/Interactables/FirstPerson/BP_Door.uasset) | Turns its knob and swings away from the player with a creak. A sprinting player throws it open. Interacting again reverses it, and it stops at anyone in its way. Uses placeholder sounds. | awaiting sound check |
