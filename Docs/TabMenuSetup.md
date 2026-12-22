# First-person Tab menu

The C++ controller owns the open menu, active page, and item selection. The Widget Blueprint handles layout and styling. The menu starts on Inventory and remembers the selected item between openings. The status bar uses the flashlight’s live charge. Gameplay keeps running in the background, and the menu takes keyboard and mouse focus while it is open.

## Create and assign the widget

1. Build `yellowhouseEditor` and reopen the Unreal Editor so it loads the new C++ classes.
2. Create a Widget Blueprint named `WBP_TabMenu` with **SlavicTabMenuWidget** as its parent. In **Class Defaults**, enable **Is Focusable**. The parent handles Tab, Esc, and the left and right arrow keys even when a child button has focus.
3. In `BP_SlavicController`, assign `WBP_TabMenu` to **Class Defaults → Slavic → Tab Menu → Tab Menu Widget Class**. Tab now opens this widget. Keep the existing Menu System Pro **IA Pause** assignment so Esc opens the pause menu during gameplay.
4. In the widget’s **On Tab Menu Updated** event, get **Owning Player**, cast to **SlavicPlayerController**, and use the functions below. The event runs on opening, page changes, selection changes, and inventory updates.

## Connect the tabs and wheel

| Widget control | Blueprint wiring |
| --- | --- |
| Inventory button | Call **Set Tab Menu Page** with **Inventory**. |
| Notebook button | Call **Set Tab Menu Page** with **Notebook**. |
| Exit button | Call **Close Tab Menu**. |
| Previous and Next buttons | Call **Move Inventory Selection** with `-1` and `1`. |

Use a **Widget Switcher** with the Inventory layout at index `0` and a blank Notebook layout at index `1`. On **On Tab Menu Updated**, read **Get Tab Menu Page**, switch to the corresponding layout, and update the selected tab style. Map and Notes can go on the Notebook layout later.

For the three wheel slots, call **Get Inventory Item At Offset** with `-1`, `0`, and `1`. Break **Slavic Inventory Item** to access its icon, display name, and description. The center slot supplies the description. Hide a slot if its lookup returns false. To avoid duplicate previews with small inventories, show the left preview only with at least three items and the right preview with at least two. Use **Get Inventory Item Count** for those checks. The wheel wraps in both directions.

The controller starts with a `Flashlight` item. Set its icon and description in **Class Defaults → Slavic → Tab Menu → Inventory → Inventory Items**. To add an item during gameplay, call **Add Or Update Inventory Item** with a unique **Item Id**. An existing ID updates that entry in place.

## Connect the status bar

Bind the bottom **Progress Bar → Percent** to a widget function that calls **Get Flashlight Status** on the owning `SlavicPlayerController` and returns **Charge Fraction** directly. It already uses the `0–1` range required by UMG. Label the bar **Flashlight charge** and use the Boolean return value if you want to hide the bar when the pawn has no flashlight. A Percent binding keeps the bar current as the flashlight drains while the menu is open.

In Play mode, put three items in the controller defaults and check that the wheel wraps, the center description follows the selection, and the Notebook tab can switch back to Inventory. Check Tab, Esc, and Exit separately, then press Esc during gameplay to verify that Menu System Pro still opens.
