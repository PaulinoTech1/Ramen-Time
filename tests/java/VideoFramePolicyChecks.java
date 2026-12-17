package com.ramentime.game.controllers;
public final class VideoFramePolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  // Pixel 10 Pro XL, landscape, immersive. Window 2404x1080, camera cutout 161px on the left (SafeAreaPolicy, device read 2026-11-15). Both cutscenes are 1280x720.
  int[] cover=VideoFramePolicy.cover(2404,1080,1280,720);
  check(cover[0]==2404 && cover[1]==1352,"16:9 on the 2404x1080 window matches the width and crops top and bottom");
  check(cover[0]>2243,"the video is sized to the full window, not the 2243px box beside the camera");
  int[] at=VideoFramePolicy.topLeftMargins(2404,1080,161,0,cover[0],cover[1]);
  check(at[0]==-161 && at[1]==-136,"top-left gravity needs margins that clear the 161px padding and center the extra height");
  check(covers(2404,1080,161,0,cover,at),"the placed video covers every pixel, including the camera strip");
  // The black plate is match-parent. Negative margins cancel the padding, and top-left gravity then starts it at the window origin.
  int[] plate=VideoFramePolicy.fullBleedMargins(161,0,0,0);
  check(plate[0]==-161 && plate[1]==0 && plate[2]==0 && plate[3]==0,"the plate margin is the cutout, negated");
  check(2404-161-0-plate[0]-plate[2]==2404 && 161+plate[0]==0,"the plate measures the full width and starts at x=0");
  check(1080-plate[1]-plate[3]==1080 && plate[1]==0,"the plate measures the full height and starts at y=0");
  // The other rotation: the hole is on the right, so the right margin is what pulls the plate across.
  int[] right=VideoFramePolicy.fullBleedMargins(0,0,161,0);
  check(right[2]==-161 && 2404-0-161-right[0]-right[2]==2404,"a right-edge camera is covered the same way");
  // A 16:9 window needs no crop.
  int[] exact=VideoFramePolicy.cover(1920,1080,1280,720);
  check(exact[0]==1920 && exact[1]==1080,"a 16:9 window shows the whole frame");
  int[] exactAt=VideoFramePolicy.topLeftMargins(1920,1080,0,0,exact[0],exact[1]);
  check(exactAt[0]==0 && exactAt[1]==0 && covers(1920,1080,0,0,exact,exactAt),"an exact fit sits at the origin with no margin");
  // The other branch: a window narrower than 16:9 crops the sides and keeps the full height.
  int[] tall=VideoFramePolicy.cover(1080,1080,1280,720);
  check(tall[0]==1920 && tall[1]==1080,"a square window matches the height and lets the width overflow");
  int[] tallAt=VideoFramePolicy.topLeftMargins(1080,1080,0,0,tall[0],tall[1]);
  check(covers(1080,1080,0,0,tall,tallAt),"the side overflow still covers the square window");
  // Defensive inputs never produce a negative view.
  check(VideoFramePolicy.cover(0,1080,1280,720)[0]==0 && VideoFramePolicy.cover(2404,1080,0,720)[1]==0,"a zero window or video yields no view");
  check(VideoFramePolicy.cover(-5,1080,1280,720)[0]==0,"a negative window yields no view");
  int[] clamped=VideoFramePolicy.fullBleedMargins(-4,0,-1,8);
  check(clamped[0]==0 && clamped[1]==0 && clamped[2]==0 && clamped[3]==-8,"negative padding clamps before it is negated");
  // The plate is an exact window-sized child. Translation cancels the padding, so the second cutscene covers the cutout the same way the first does.
  int[] platePlace=VideoFramePolicy.platePlacement(2404,1080,161,0);
  check(platePlace[0]==2404 && platePlace[1]==1080 && platePlace[2]==-161 && platePlace[3]==0,"the plate is the full 2404x1080 window, shifted over the camera");
  check(161+platePlace[2]==0 && platePlace[3]==0,"drawn origin is the window origin, not the padded content box");
  check(VideoFramePolicy.platePlacement(0,1080,0,0)[0]==0,"a zero window places nothing");
  // MediaPlayer letterboxes. On the wider Pixel window the zoom pushes the side bars off; a 16:9 view needs none.
  float pixel=VideoFramePolicy.coverScale(2404,1080,1280,720);
  check(Math.abs(pixel-(2404f/1920f))<0.001f,"2404x1080 zooms 16:9 by 2404/1920 so the side bars leave the screen");
  float content=VideoFramePolicy.coverScale(2243,1080,1280,720);
  check(content>1.15f && content<1.18f,"the 2243-wide box beside the camera still zooms the side bars away");
  check(Math.abs(VideoFramePolicy.coverScale(1920,1080,1280,720)-1f)<0.001f,"a 16:9 view is already covered");
  float square=VideoFramePolicy.coverScale(1080,1080,1280,720);
  check(Math.abs(square-(1280f/720f))<0.001f,"a square view zooms a wider video until the top and bottom bars leave");
  check(VideoFramePolicy.coverScale(0,1080,1280,720)==1f && VideoFramePolicy.coverScale(1920,1080,0,720)==1f,"a zero side does not zoom");
  System.out.println("VideoFramePolicy checks passed ("+checks+" checks)");
 }
 /** FrameLayout top-left placement: child origin is padding + margin. True when that rect covers the window. */
 private static boolean covers(int windowW,int windowH,int padLeft,int padTop,int[] size,int[] margins) {
  int left=padLeft+margins[0],top=padTop+margins[1];
  return left<=0 && top<=0 && left+size[0]>=windowW && top+size[1]>=windowH;
 }
}
