package com.ramentime.game.controllers;

/** Checks for the Vulkan-primary crash guard (RenderBackendGuard). */
public final class RenderBackendGuardChecks {
 private static int checks;
 private static void check(boolean ok,String what) { ++checks; if(!ok) throw new AssertionError(what); }
 public static void main(String[] args) {
  // Startup: an open session record turns into a block for its version.
  check(RenderBackendGuard.blockedAfterStartup(0,0)==0,"clean history: nothing blocked");
  check(RenderBackendGuard.blockedAfterStartup(80,0)==80,"Vulkan session left open on v80 blocks v80");
  check(RenderBackendGuard.blockedAfterStartup(0,79)==79,"an existing block stands");
  check(RenderBackendGuard.blockedAfterStartup(81,79)==81,"a newer open session replaces an old block");

  // Backend choice.
  check(RenderBackendGuard.useVulkan(true,0,80),"Vulkan is primary when nothing is blocked");
  check(!RenderBackendGuard.useVulkan(false,0,80),"switch off (debug.ramen.vulkan_backend=0) or no Vulkan build: GLES");
  check(!RenderBackendGuard.useVulkan(true,80,80),"blocked version: GLES fallback");
  check(RenderBackendGuard.useVulkan(true,79,80),"an app update retries Vulkan");
  check(RenderBackendGuard.useVulkan(true,0,0),"unknown version code still uses Vulkan");

  // The crash loop the guard exists for: launch 1 crashes inside Vulkan, launch 2 must be GLES.
  int pending=0,blocked=0;
  blocked=RenderBackendGuard.blockedAfterStartup(pending,blocked); pending=0;
  check(RenderBackendGuard.useVulkan(true,blocked,80),"launch 1 picks Vulkan");
  pending=80; // recorded before the surface; the process then dies before pause or CLEAN_FRAMES
  blocked=RenderBackendGuard.blockedAfterStartup(pending,blocked); pending=0;
  check(!RenderBackendGuard.useVulkan(true,blocked,80),"launch 2 after a Vulkan crash uses GLES");
  check(!RenderBackendGuard.useVulkan(true,RenderBackendGuard.blockedAfterStartup(pending,blocked),80),"launch 3 stays on GLES");

  // Clean-frame threshold fires once.
  check(!RenderBackendGuard.cleanAfter(1),"first frame is not yet clean");
  check(RenderBackendGuard.cleanAfter(RenderBackendGuard.CLEAN_FRAMES),"clean at the threshold");
  check(!RenderBackendGuard.cleanAfter(RenderBackendGuard.CLEAN_FRAMES+1),"only once");
  System.out.println("RenderBackendGuardChecks: "+checks+" checks passed");
 }
}
