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

For the three wheel slots, call **Get Inventory Item At Offset** with `-1`, `0`, and `1`. Break **Slavic Inventory Item** to access its icon, display name, and description. The center slot supplies the description. Hide a slot if its lookup returns false. To avoid duplicate previews with small inventories, show the left preview only with at least three items and the right preview with at least two. Use **Get Inventory Item Count** for those checks. The wheel wraps in both directions.

The controller starts with a `Flashlight` item. Set its icon and description in **Class Defaults → Slavic → Tab Menu → Inventory → Inventory Items**. To add an item during gameplay, call **Add Or Update Inventory Item** with a unique **Item Id**. An existing ID updates that entry in place.

## Connect the status bar

Bind the bottom **Progress Bar → Percent** to a widget function that calls **Get Flashlight Status** on the owning `SlavicPlayerController` and returns **Charge Fraction** directly. It already uses the `0–1` range required by UMG. Label the bar **Flashlight charge** and use the Boolean return value if you want to hide the bar when the pawn has no flashlight. A Percent binding keeps the bar current as the flashlight drains while the menu is open.

In Play mode, check Tab and N from gameplay and while the other page is open. Check that pressing the same key again closes the menu. Test Esc and Exit on both pages, then press Esc during gameplay to verify that Menu System Pro still opens. With three items, check that the wheel wraps and the center description follows selection.
