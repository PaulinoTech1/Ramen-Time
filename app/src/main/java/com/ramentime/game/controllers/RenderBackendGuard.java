package com.ramentime.game.controllers;

/**
 * OpenGL ES is the default renderer; Vulkan is opt-in research
 * (debug.ramen.vulkan_backend=1; owner decision 2026-12-09, see
 * docs/research/vulkan-backend-status.md). When Vulkan is on, the native side
 * already falls back to GLES when Vulkan reports an error (init failure,
 * device lost, a frame exception). This guard covers
 * the case it cannot see: a driver crash that kills the process. Without it,
 * every relaunch would pick Vulkan and crash again.
 *
 * The game records "Vulkan session open for app version V" before it creates
 * the Vulkan surface, and clears it on a clean pause or once Vulkan has
 * presented CLEAN_FRAMES frames. If the record is still there at the next
 * launch, the last Vulkan session died early, so Vulkan is blocked for that app
 * version and the game uses GLES. A new app version tries Vulkan again.
 *
 * Pure logic, no Android types, so tests/java can check it.
 */
final class RenderBackendGuard {
 /** About 30 s at 60 fps: most driver failures happen while pipelines and the swapchain come up. */
 static final int CLEAN_FRAMES=1800;
 static final String PREFS="renderer";
 static final String KEY_PENDING="vulkanPendingVersion";
 static final String KEY_BLOCKED="vulkanBlockedVersion";
 private RenderBackendGuard() { }

 /** The blocked version after startup: a session left open blocks its own version; otherwise the stored block stands. 0 = none. */
 static int blockedAfterStartup(int pendingVersion,int blockedVersion) { return pendingVersion!=0?pendingVersion:blockedVersion; }

 /** Use Vulkan when the build and switch want it and this app version is not blocked. */
 static boolean useVulkan(boolean vulkanWanted,int blockedVersion,int versionCode) { return vulkanWanted && (blockedVersion==0 || blockedVersion!=versionCode); }

 /** True on the one frame where the open-session record should be cleared. */
 static boolean cleanAfter(int vulkanFrames) { return vulkanFrames==CLEAN_FRAMES; }
}
