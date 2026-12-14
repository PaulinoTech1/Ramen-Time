package com.ramentime.game.controllers;
/** Pure policy for hiding the on-screen text panel (Boss device finding 2026-11-16: after the boss, the
 * exploration guide covered half the screen during the first mission, and nothing could put it away).
 *
 * <p>Rule: there is always a way to clear the text. The Create button (KEYCODE_BUTTON_SELECT), or the
 * small Hide/Show text button for touch play, toggles the panel. Controller players can also reach
 * the button itself: while it is offered, D-pad up/down focuses it and Confirm activates it (Boss
 * device finding 2026-12-01: the button was not accessible by the controller; it was non-focusable,
 * every gamepad key is consumed by dispatch, and the Create binding alone left no reachable path
 * when Create was bound to an action or the pad had not joined). The toggle covers every passive surface:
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
 /** A touchpad request persists across gameplay cards. Pause and Map remain available for navigation. */
 static boolean touchpadHides(boolean hiddenByTouchpad,boolean paused,boolean mapOpen) {
  return hiddenByTouchpad && !paused && !mapOpen;
 }
 /** Remediation (51998551 partial Sheet 4): hidden text is fully hidden, so the same verdict removes the HUD subtree from the accessibility tree; every forced-visible surface restores it. */
 static boolean accessibilityHidden(boolean textHidden,boolean paused,boolean mapOpen,boolean menuOpen,String text) {
  return hidden(textHidden,paused,mapOpen,menuOpen,text);
 }
 /** The Create button toggles the text unless the player has mapped an action onto it. */
 static boolean createToggles(int keyCode,int createKeyCode,boolean createBoundToAction) {
  return keyCode==createKeyCode && !createBoundToAction;
 }
 /** True when the toggle button is offered this frame: no choice surface forces the text visible,
  * and there is text to hide or hidden text to show. The one home for the offer predicate: the HUD
  * composition shows the button on it and the input path gates controller focus on it, so the two
  * can never disagree about when the button exists. */
 static boolean offered(boolean textHidden,boolean paused,boolean mapOpen,boolean menuOpen,String text) {
  return !forcedVisible(paused,mapOpen,menuOpen,text) && (textHidden || (text!=null && text.length()>0));
 }
 /** True when a key press focuses the offered toggle button. D-pad up/down only: the offered
  * states exclude every surface where D-pad drives a menu or the map, so focus never steals a
  * menu key. Focus is only meaningful while offered; the caller clears it when the offer ends. */
 static boolean focusKey(int keyCode,int dpadUpKeyCode,int dpadDownKeyCode,boolean offered) {
  return offered && (keyCode==dpadUpKeyCode || keyCode==dpadDownKeyCode);
 }
 /** True when a Confirm press activates the toggle: the button is focused and still offered.
  * This is the controller path that survives Create being bound to an action. */
 static boolean confirmActivates(boolean focused,boolean offered,int keyCode,int confirmKeyCode) {
  return focused && offered && keyCode==confirmKeyCode;
 }
 /** The controller touchpad (Boss play-test 2026-12-13): a touchpad click toggles the text like Create,
  * and the click that hides the text reads it aloud first, so the words are heard instead of seen.
  * True when this click should speak: the panel was showing before the click. */
 static boolean touchpadReads(boolean textHiddenBefore) { return !textHiddenBefore; }
 /** Android can expose the DualSense touchpad alone or grouped with its gamepad. */
 static boolean padTouchpad(int vendorId,boolean touchpad,boolean mouse,boolean gamepad) {
  return vendorId==0x054C && (touchpad || (mouse && !gamepad));
 }
 /** Debounce for one physical click, which can arrive as both a button press and a pointer down. */
 static boolean touchpadClickCounts(long lastMs,long nowMs) { return lastMs<0 || nowMs-lastMs>=300; }
 /** Label of the small touch toggle. */
 static String toggleLabel(boolean textHidden) { return textHidden?"Show text":"Hide text"; }
 /** Label while controller focus sits on the toggle: a leading ">" marker carries the focus by
  * text and position, never by colour alone. */
 static String focusLabel(boolean textHidden,boolean focused) { return focused?"> "+toggleLabel(textHidden):toggleLabel(textHidden); }
}
