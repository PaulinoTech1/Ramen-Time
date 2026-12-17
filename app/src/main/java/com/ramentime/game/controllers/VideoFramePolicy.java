package com.ramentime.game.controllers;
/** How a cutscene video covers the window (Boss play-test 2026-12-15: during the first cutscene the video sat inside the frame and the fight showed around it).
 *
 * <p>Both shipped videos are 1280x720 (16:9). The Pixel 10 Pro XL in landscape is 2404x1080, and the root layout pads the 161px camera cutout out of that (SafeAreaPolicy), so a match-parent TextureView lives in a 2243x1080 box. MediaPlayer fits 16:9 inside that box: the picture is 1920px wide and the leftover ~161px on each side stays transparent, so the arena draws through. The opening fight also extends the GL surface back into the cutout, which adds another strip of arena beside the video.</p>
 *
 * <p>cover() is the view size, in the video's aspect, that covers the whole window. topLeftMargins() centers that view on the window for a top-left FrameLayout child, cancelling the safe-area padding, so the cutout is painted too. The parent clips the overflow: 16:9 on this phone crops the top and bottom and leaves no side gap. fullBleedMargins() does the same for the black plate behind the video, which is match-parent; any seam is black instead of the fight. Pinned by VideoFramePolicyChecks.</p> */
final class VideoFramePolicy {
 private VideoFramePolicy() {}
 /** {width, height} of a video-aspect view that covers the window. Both axes are at least the window, so centering crops instead of letterboxing. Non-positive inputs return {0, 0}. */
 static int[] cover(int windowW,int windowH,int videoW,int videoH) {
  if(windowW<=0 || windowH<=0 || videoW<=0 || videoH<=0) return new int[]{0,0};
  // videoW/videoH > windowW/windowH, compared in cross products so a wide window cannot overflow the multiply.
  if((long)videoW*windowH>(long)windowW*videoH) {
   int w=(int)(((long)windowH*videoW+videoH/2)/videoH);
   if(w<windowW) w=windowW;
   return new int[]{w,windowH};
  }
  int h=(int)(((long)windowW*videoH+videoW/2)/videoW);
  if(h<windowH) h=windowH;
  return new int[]{windowW,h};
 }
 /** {leftMargin, topMargin} for a top-left FrameLayout child of childW x childH. FrameLayout places that child at padding + margin, so the margins cancel the safe-area padding and center the child on the full window. */
 static int[] topLeftMargins(int windowW,int windowH,int padLeft,int padTop,int childW,int childH) {
  return new int[]{(windowW-childW)/2-padLeft,(windowH-childH)/2-padTop};
 }
 /** {left, top, right, bottom} margins that let a match-parent, top-left child fill the window despite the parent's padding. Negative padding clamps to zero. */
 static int[] fullBleedMargins(int padLeft,int padTop,int padRight,int padBottom) {
  return new int[]{-Math.max(0,padLeft),-Math.max(0,padTop),-Math.max(0,padRight),-Math.max(0,padBottom)};
 }
 /** {width, height, translationX, translationY} for a top-left, zero-margin child whose drawn rect is exactly the window. Drawn origin is padding + translation, so the translation cancels the safe-area padding. Non-positive windows return {0,0,0,0}. */
 static int[] platePlacement(int windowW,int windowH,int padLeft,int padTop) {
  if(windowW<=0 || windowH<=0) return new int[]{0,0,0,0};
  return new int[]{windowW,windowH,-Math.max(0,padLeft),-Math.max(0,padTop)};
 }
 /** Uniform scale that zooms a letterboxed video until it covers the view. MediaPlayer fits the frame inside the TextureView and leaves the leftover strips transparent, which is the fight showing through. The scale is viewAspect/videoAspect when the view is wider (the Pixel case: side bars) and the swap when the view is taller. Aspects that match return 1. Non-positive inputs return 1. */
 static float coverScale(int viewW,int viewH,int videoW,int videoH) {
  if(viewW<=0 || viewH<=0 || videoW<=0 || videoH<=0) return 1f;
  long viewWider=(long)viewW*videoH-(long)videoW*viewH;
  if(viewWider>0) return (float)viewW/(float)viewH*(float)videoH/(float)videoW;
  if(viewWider<0) return (float)videoW/(float)videoH*(float)viewH/(float)viewW;
  return 1f;
 }
}
