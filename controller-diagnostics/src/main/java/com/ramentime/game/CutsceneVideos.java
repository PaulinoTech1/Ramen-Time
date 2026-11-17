package com.ramentime.game;

/**
 * Diagnostics stand-in for app/src/main/java/com/ramentime/game/CutsceneVideos.java.
 *
 * The diagnostics package ships no res/raw cutscene videos, so every id is 0
 * and GameActivity plays the beat-runner fallback. Used by :controller-diagnostics
 * and by tools/build-controller-diagnostics.ps1. Keep the public API identical
 * to the app's file.
 */
public final class CutsceneVideos {
 private CutsceneVideos() {}

 /** Always 0: this build has no cutscene videos. */
 public static int resourceId(int videoId) { return 0; }
}
