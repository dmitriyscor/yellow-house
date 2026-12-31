# Interactable

First-person interactables in `/Game/Interactables/FirstPerson`. The status reflects that the latest Blueprint revisions are awaiting a Play mode check.

| Item num | Item name | Functionality | Status |
| --- | --- | --- | --- |
| 1 | [BP_MasterItem](Content/Interactables/FirstPerson/BP_MasterItem.uasset) | Provides the reusable `Interact` event that child Blueprints can override. | release ready |
| 2 | [BP_Lamp](Content/Interactables/FirstPerson/BP_Lamp.uasset) | Toggles a warm tabletop light and plays the matching switch sound. | release ready |
| 3 | [BP_Chest](Content/Interactables/FirstPerson/BP_Chest.uasset) | Opens item storage shared by every chest. Uses a placeholder cube. | awaiting Play mode check |
| 4 | [BP_Puzzle](Content/Interactables/FirstPerson/BP_Puzzle.uasset) | Opens a 32-piece jigsaw. Its last centre piece does not fit and becomes an inventory item. Uses a placeholder picture and sounds. | awaiting Play mode check |
| 5 | [BP_Door](Content/Interactables/FirstPerson/BP_Door.uasset) | Turns its knob and swings away from the player with a creak. A sprinting player throws it open. Interacting again reverses it, and it stops at anyone in its way. Uses placeholder sounds. | awaiting sound check |
| 6 | [BP_Painting](Content/Interactables/FirstPerson/BP_Painting.uasset) | A painting to pick up. It stays in place when the inventory is full, and returns there when the player discards it. Needs an **Item Id** from the Item Catalog (`13` to `16`). | awaiting Play mode check |
| 7 | [BP_PaintingSlot](Content/Interactables/FirstPerson/BP_PaintingSlot.uasset) | Takes the one painting set in **Painting Item Id**, then turns it by 180 degrees on each interaction. **Solution Upside Down** sets the right position. Uses placeholder sounds. | awaiting Play mode check |
| 8 | [BP_PaintingPuzzle](Content/Interactables/FirstPerson/BP_PaintingPuzzle.uasset) | Watches the paintings in **Slots**. When all hang the right way, it locks them, plays a sound, and fires **On Solved**. | awaiting Play mode check |
| 9 | [BP_SecretWall](Content/Interactables/FirstPerson/BP_SecretWall.uasset) | A piece of wall that swings open once when the puzzle set in **Puzzle** is solved. It waits for a player in its way. **Open Time** sets the speed. Keep **Open Angle** at 90, where the trim meets the wall without gaps. Uses a placeholder sound. | awaiting Play mode check |
| 10 | [BP_Metronome](Content/Interactables/FirstPerson/BP_Metronome.uasset) | The art room artifact, item `9`. It can be picked up like a painting and returns to its table when discarded. | awaiting Play mode check |
