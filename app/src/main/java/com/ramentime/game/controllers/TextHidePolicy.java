package com.ramentime.game.controllers;
/** Pure policy for hiding the on-screen text panel (Boss device finding 2026-11-16: after the boss, the
 * exploration guide covered half the screen during the first mission, and nothing could put it away).
 *
 * <p>Rule: there is always a way to clear the text. The Create button (KEYCODE_BUTTON_SELECT), or the
 * small Hide/Show text button for touch play, toggles the panel. The toggle covers every passive surface:
 * the exploration guide, the opening and the moves tutorial, and the fight HUD. Surfaces that need the
 * text to make a choice always show, whatever the toggle: the pause menu, the map, the counter, soy and
 * bowl menus, challenge, cooking, fortune, and world conversations. The toggle persists until pressed
 * again; it is not saved.</p> */
final class TextHidePolicy {
 private TextHidePolicy() {}
 /** True when the panel must show even though the player hid the text: a choice is on screen. */
 static boolean forcedVisible(boolean paused,boolean mapOpen,boolean menuOpen,String text) {
  return paused || mapOpen || menuOpen || (text!=null && text.startsWith("CONVERSATION"));
 }
 /** True when the Boss Suite select/results card is the menu surface (Session A O1, 2026-11-26): suite mode with no live fight. The card needs the text to make a choice (retry/select), so it is a menu surface for forcedVisible; before this, hiding the HUD text during a suite fight left Results invisible and its retry prompt unreadable. */
 static boolean suiteMenuOpen(boolean bossSuite,boolean fightActive) { return bossSuite && !fightActive; }
 /** True when the panel is hidden this frame. */
 static boolean hidden(boolean textHidden,boolean paused,boolean mapOpen,boolean menuOpen,String text) {
  return textHidden && !forcedVisible(paused,mapOpen,menuOpen,text);
 }
 /** The Create button toggles the text unless the player has mapped an action onto it. */
 static boolean createToggles(int keyCode,int createKeyCode,boolean createBoundToAction) {
  return keyCode==createKeyCode && !createBoundToAction;
 }
 /** Label of the small touch toggle. */
 static String toggleLabel(boolean textHidden) { return textHidden?"Show text":"Hide text"; }
}
