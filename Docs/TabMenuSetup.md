# First-person Tab menu

The C++ controller owns the open menu, active page, and item selection. The Widget Blueprint handles layout and styling. **Tab** opens Inventory and **N** opens Notebook. Press the key for the active page again to close the menu, or press the other page’s key to switch directly. **Esc** and **Exit** close either page. The menu remembers the selected item between openings. The status bar uses the flashlight’s live charge. Gameplay keeps running in the background, and the menu takes keyboard and mouse focus while it is open.

## Create and assign the widget

1. Build `yellowhouseEditor` and reopen the Unreal Editor so it loads the new C++ classes.
2. Use **SlavicTabMenuWidget** as the parent of `WBP_TabMenu`. In **Class Defaults**, enable **Is Focusable**. The parent handles Tab, N, Esc, and the left and right arrow keys even when a child button has focus.
3. In `BP_SlavicController`, assign `WBP_TabMenu` to **Class Defaults → Slavic → Tab Menu → Tab Menu Widget Class**. Keep the existing Menu System Pro **IA Pause** assignment so Esc opens the pause menu during gameplay.
4. In the widget’s **On Tab Menu Updated** event, get **Owning Player**, cast to **SlavicPlayerController**, and use the functions below. The event runs on opening, page changes, selection changes, and inventory updates.

## Connect the tabs and wheel

| Widget control | Blueprint wiring |
| --- | --- |
| Inventory button | Call **Set Tab Menu Page** with **Inventory**. |
| Notebook button | Call **Set Tab Menu Page** with **Notebook**. |
| Exit button | Call **Close Tab Menu**. |
| Previous and Next buttons | Call **Move Inventory Selection** with `-1` and `1`. |

In **Designer → Palette**, add a **Widget Switcher** named `PageSwitcher` under **Main Vertical Box**, directly below **Top Bar**. Set the switcher’s Vertical Box slot to **Fill** so both pages share the available space. Move **Inventory Screen** into the switcher as its first child. Add a **Vertical Box** named `NotebookScreen` as its second child. Keep **Top Bar** outside the switcher so the three buttons stay visible on both pages.

Mark `PageSwitcher` as **Is Variable**. In **On Tab Menu Updated**, replace the existing **Set Tab Menu Page (Inventory)** call with **Get Tab Menu Page** and **Switch on ESlavicTabMenuPage**. The existing setter resets the page to Inventory every time the widget refreshes, including when N opens Notebook. Call **Set Active Widget Index** on `PageSwitcher` with `0` for Inventory or `1` for Notebook. Use **Set Tab Menu Page** on the two tab buttons. You can preview either page in the Designer by changing the switcher’s **Active Widget Index**. Map and Notes can go on the Notebook page later.

For the three wheel slots, call **Get Inventory Item At Offset** with `-1`, `0`, and `1`. Break **Slavic Inventory Item** to access its icon, display name, and description. The center slot supplies the description. Use the empty brush when a lookup returns false. With one owned item, both previews are empty. With two, only the right preview is filled. The wheel wraps in both directions through owned items.

**Class Defaults → Slavic → Tab Menu → Inventory → Item Catalog** stores the definitions used by pickups. The player starts with the flashlight and can carry three items total. The starting flashlight uses the catalog entry with **Item Id** `Flashlight` or the existing numeric ID `1`. Keep the keys and their artwork in the catalog with unique IDs.

In a pickup Blueprint’s **Event Interact**, get the controller from **Interactor**, cast to **SlavicPlayerController**, and call **Try Pick Up Inventory Item** with the pickup’s **Item Id**. Remove or hide the pickup only when the call returns true. Each Heal Item (`12`) occupies one slot, and you can pick up another copy when you have space, even if you already carry or store one. Other item IDs allow one copy across the inventory and chest.

## Connect the status bar

Bind the bottom **Progress Bar → Percent** to a widget function that calls **Get Flashlight Status** on the owning `SlavicPlayerController` and returns **Charge Fraction** directly. It already uses the `0–1` range required by UMG. Label the bar **Flashlight charge** and use the Boolean return value if you want to hide the bar when the pawn has no flashlight. A Percent binding keeps the bar current as the flashlight drains while the menu is open.

In Play mode, check Tab and N from gameplay and while the other page is open. Check that pressing the same key again closes the menu. Test Esc and Exit on both pages, then press Esc during gameplay to verify that Menu System Pro still opens. Confirm that the wheel starts with the flashlight, wraps through owned items after pickups, and rejects a fourth item.
