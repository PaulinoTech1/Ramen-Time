package com.ramentime.game.controllers;
public final class SafeAreaPolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static boolean same(int[] a,int l,int t,int r,int b) { return a.length==4 && a[0]==l && a[1]==t && a[2]==r && a[3]==b; }
 public static void main(String[] args) {
  // Pixel 10 Pro XL, landscape, immersive (system bars hidden): the camera punch hole sits on the left edge, cutout inset 161px (dumpsys display, 2026-11-15).
  check(same(SafeAreaPolicy.padding(new int[]{0,0,0,0},new int[]{161,0,0,0}),161,0,0,0),"hidden bars still keep the game clear of the camera: 2404-161 = 2243 wide");
  check(SafeAreaPolicy.contentWidth(2404,SafeAreaPolicy.padding(new int[]{0,0,0,0},new int[]{161,0,0,0}))==2243,"the game surface is the 2243-wide area beside the camera");
  // Rotated the other way, the hole is on the right edge.
  check(same(SafeAreaPolicy.padding(new int[]{0,0,0,0},new int[]{0,0,161,0}),0,0,161,0),"the camera on the right edge is avoided too");
  // Transient bars swiped in over the cutout side: each side takes the larger inset, never the sum.
  check(same(SafeAreaPolicy.padding(new int[]{161,0,0,63},new int[]{161,0,0,0}),161,0,0,63),"bars and cutout on one side overlap; the larger inset wins");
  check(same(SafeAreaPolicy.padding(new int[]{120,0,0,63},new int[]{161,0,0,0}),161,0,0,63),"a bar narrower than the cutout still leaves the camera clear");
  check(same(SafeAreaPolicy.padding(new int[]{200,0,48,0},new int[]{161,0,0,0}),200,0,48,0),"a bar wider than the cutout is respected");
  // No cutout (desktop window, emulator): bars only, unchanged behaviour.
  check(same(SafeAreaPolicy.padding(new int[]{0,24,0,48},new int[]{0,0,0,0}),0,24,0,48),"without a cutout the padding is the system bars alone");
  check(same(SafeAreaPolicy.padding(new int[]{0,0,0,0},new int[]{0,0,0,0}),0,0,0,0),"nothing to avoid, no padding");
  // Defensive: negative or short arrays never produce negative padding.
  check(same(SafeAreaPolicy.padding(new int[]{-5,0,0,0},new int[]{0,-3,0,0}),0,0,0,0),"negative insets clamp to zero");
  check(same(SafeAreaPolicy.padding(null,new int[]{161,0,0,0}),161,0,0,0),"missing bar insets fall back to the cutout alone");
  check(SafeAreaPolicy.contentWidth(100,new int[]{80,0,80,0})==0,"content width never goes negative");
  // Touch bar ends vs the rounded screen corners (Pixel 10 Pro XL corner radius 123px, dumpsys display): a side already padded for the camera needs no more.
  check(SafeAreaPolicy.cornerInset(123,0)==123,"the right end, unpadded, clears the 123px rounded corner");
  check(SafeAreaPolicy.cornerInset(123,161)==0,"the left end is already 161px clear of the corner via the camera padding");
  check(SafeAreaPolicy.cornerInset(123,100)==23,"a partly padded side tops up to the corner radius");
  check(SafeAreaPolicy.cornerInset(0,0)==0 && SafeAreaPolicy.cornerInset(-4,0)==0,"square or unknown corners need nothing");
  // withBase (lobby, 12-player visual fix, device finding 2026-11-24):
  // the lobby keeps its 20px base margin and adds the safe-area inset
  // on top, so the "Ramen Time" title starts below the status bar.
  check(same(SafeAreaPolicy.withBase(new int[]{0,48,0,16},20),20,68,20,36),"a status bar and gesture bar add to the 20px base");
  check(same(SafeAreaPolicy.withBase(new int[]{0,0,0,0},20),20,20,20,20),"no insets, the base alone");
  check(same(SafeAreaPolicy.withBase(new int[]{161,0,0,0},20),181,20,20,20),"a camera cutout adds to the base on its side");
  check(same(SafeAreaPolicy.withBase(new int[]{-5,-3,0,0},20),20,20,20,20),"negative insets clamp to zero before the base");
  check(same(SafeAreaPolicy.withBase(null,20),20,20,20,20),"missing insets fall back to the base alone");
  System.out.println("SafeAreaPolicy checks passed ("+checks+" checks)");
 }
}
