package com.ramentime.game;

/**
 * Raw resource ids of the pre-rendered cutscene videos (res/raw).
 *
 * GameActivity lives in the shared controllers source folder, which is also
 * compiled by :controller-diagnostics and tools/build-controller-diagnostics.ps1.
 * Those builds have no res/raw videos and no com.ramentime.game.R, so they
 * compile controller-diagnostics/src/main/java/com/ramentime/game/CutsceneVideos.java
 * instead: same API, always 0, and GameActivity falls back to the beat runner.
 * Keep the two files' public API identical.
 */
public final class CutsceneVideos {
 private CutsceneVideos() {}

 /** Video 1 = Depths of Darkness, 2 = The Void. Returns 0 when this build has no such video. */
 public static int resourceId(int videoId) {
  switch(videoId) {
   case 1: return R.raw.depths_of_darkness;
   case 2: return R.raw.golden_void;
   default: return 0;
  }
 }
}
