package com.ramentime.game.controllers;
/** Pure policy for external audio routes (Boss device finding 2026-12-01: desktop-mode
 * external output made the music blocky with stochastic delay, while speaker and Bluetooth
 * were clean). The Android players own device enumeration and callbacks; every sizing and
 * rebuild decision lives here so it can be pinned without android.jar.
 *
 * <p>Two facts drive the policy. First, an AudioTrack buffer chosen on one route is not
 * evidence for another: external routes run at 48000 Hz with larger mixer periods, so the
 * cue stream needs a cushion measured in time, aligned to its block size, and never below
 * the route's minimum buffer. Second, a prepared player or stream built before a route
 * switch carries the old route's negotiation; when the sink set changes, the player is
 * rebuilt so the framework renegotiates sample rate and buffer for the new route.</p> */
final class AudioRoutePolicy {
 private AudioRoutePolicy() {}
 /** Target cue cushion: about nine 256-frame blocks at 22050 Hz (104 ms), enough to ride
  * out several external mixer periods plus a render-spike scheduling gap. */
 static final int CUE_CUSHION_MS=100;
 static final int MAX_UNDERRUN_STEPS=2;
 /** Bytes for the cue stream: at least the cushion, at least the route minimum aligned up
  * to whole blocks, doubled per observed underrun step (capped). A non-positive minimum
  * (getMinBufferSize failure) falls back to the cushion. */
 static int cueBufferBytes(int minBufferBytes,int sampleRate,int blockFrames,int bytesPerFrame,int underrunSteps) {
  int blockBytes=Math.max(1,blockFrames*bytesPerFrame);
  int cushionFrames=Math.max(blockFrames*8,(sampleRate*CUE_CUSHION_MS+999)/1000);
  int cushionBytes=alignUp(cushionFrames*bytesPerFrame,blockBytes);
  int base=cushionBytes;
  if(minBufferBytes>0) base=Math.max(base,alignUp(minBufferBytes,blockBytes));
  int steps=Math.max(0,Math.min(MAX_UNDERRUN_STEPS,underrunSteps));
  return base<<steps;
 }
 private static int alignUp(int value,int alignment) {
  return ((value+alignment-1)/alignment)*alignment;
 }
 /** One more underrun step when the track reports new underruns; never decreases within a
  * CuePlayer lifetime, so a route that starves the pump keeps its larger cushion. */
 static int nextUnderrunSteps(int currentSteps,int underrunDelta) {
  if(underrunDelta<=0) return Math.max(0,Math.min(MAX_UNDERRUN_STEPS,currentSteps));
  return Math.min(MAX_UNDERRUN_STEPS,Math.max(0,currentSteps)+1);
 }
 /** Route identity is the set of sink device ids: order and duplicates do not matter, and
  * a null snapshot reads as no sinks. */
 static boolean sameRoute(int[] a,int[] b) {
  return containsAll(a,b) && containsAll(b,a);
 }
 private static boolean containsAll(int[] a,int[] b) {
  if(b==null) return true;
  for(int id:b) {
   boolean found=false;
   if(a!=null) for(int other:a) if(other==id) { found=true; break; }
   if(!found) return false;
  }
  return true;
 }
 /** Rebuild a live cue stream when the sink set changes; with no track there is nothing
  * stale to rebuild, the next build negotiates the current route. */
 static boolean shouldRebuildCueTrack(boolean hasTrack,int[] oldRoute,int[] newRoute) {
  return hasTrack && !sameRoute(oldRoute,newRoute);
 }
 /** Rebuild the music player only when it has negotiated a route (prepared); a player
  * still preparing will negotiate the new route when its sink opens. */
 static boolean shouldRebuildMusic(boolean hasPlayer,boolean prepared,int[] oldRoute,int[] newRoute) {
  return hasPlayer && prepared && !sameRoute(oldRoute,newRoute);
 }
 /** A failed music player has no player to rebuild, so the rebuild rule
  * above never revives it: one asset/route failure silenced music until
  * the track changed. A sink-set change is new evidence about the
  * route, so a failed selection retries once per route change while
  * the game is active and unmuted. */
 static boolean shouldRetryMusicAfterRoute(boolean failed,boolean hasSelection,boolean active,boolean muted,int[] oldRoute,int[] newRoute) {
  return failed && hasSelection && active && !muted && !sameRoute(oldRoute,newRoute);
 }
 /** Unmuting or reactivating is also new evidence (audio-depth-4):
  * a failed player previously stayed silent through an unmute or a
  * return to the foreground until the track or route changed, so
  * the player's own "turn it back on" action did nothing. Retry
  * once per such resume while a selection exists. */
 static boolean shouldRetryMusicOnResume(boolean failed,boolean hasSelection,boolean active,boolean muted) {
  return failed && hasSelection && active && !muted;
 }
 /** Loop position to resume after a route rebuild: the same offset inside the loop, or 0
  * when the duration is unknown. */
 static int resumePositionMs(int positionMs,int durationMs) {
  if(durationMs<=0 || positionMs<=0) return 0;
  return positionMs%durationMs;
 }
}
