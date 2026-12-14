package com.ramentime.game.controllers;

/** A drawn button cap: the QTE cue's glyph (Boss playtest 2026-12-01) and, since
 * 2026-12-14, the inline button symbol in HUD prompts (ButtonGlyphSpan). Shapes are drawn
 * geometrically (cross, ring, square, triangle, shoulder ticks, stick ring, D-pad plus)
 * mirroring the tutorial button model's vocabulary, so no font glyph carries the meaning
 * and colour never does either. Moved out of GameActivity unchanged apart from the colour
 * and inline parameters. */
final class ButtonCapDrawable extends android.graphics.drawable.Drawable {
 private final PromptLabels.Glyph glyph;
 private final android.graphics.Paint stroke=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
 private final android.graphics.Paint fill=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
 private final android.graphics.Paint text=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
 private final boolean inline;
 ButtonCapDrawable(PromptLabels.Glyph glyph) { this(glyph,GlassTextStylePolicy.QTE_TEXT_ARGB,false); }
 /** inline: a cap drawn at text size inside a HUD line (ButtonGlyphSpan). The printed label
  * on shoulder, trigger, pill and generic caps grows so it stays readable at ~20dp, where the
  * 56dp QTE proportions would print it at 6dp. */
 ButtonCapDrawable(PromptLabels.Glyph glyph,int color,boolean inline) {
  this.glyph=glyph; this.inline=inline;
  stroke.setStyle(android.graphics.Paint.Style.STROKE); stroke.setColor(color); stroke.setStrokeCap(android.graphics.Paint.Cap.ROUND); stroke.setStrokeJoin(android.graphics.Paint.Join.ROUND);
  fill.setStyle(android.graphics.Paint.Style.FILL); fill.setColor(0x40ffffff);
  text.setColor(color); text.setTextAlign(android.graphics.Paint.Align.CENTER); text.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
 }
 @Override public void draw(android.graphics.Canvas canvas) {
  android.graphics.Rect b=getBounds();
  float w=b.width(),h=b.height(),cx=b.left+w/2f,cy=b.top+h/2f,u=Math.min(w,h);
  if(inline) stroke.setStrokeWidth(Math.max(1.5f,u*0.08f));
  if(!inline) stroke.setStrokeWidth(Math.max(2f,u*0.055f));
  android.graphics.RectF cap=new android.graphics.RectF(b.left+u*0.06f,b.top+u*0.06f,b.right-u*0.06f,b.bottom-u*0.06f);
  switch(glyph.shape) {
   case FACE_CIRCLE: canvas.drawOval(cap,fill); canvas.drawOval(cap,stroke); faceSymbol(canvas,cx,cy,u); break;
   case STICK: canvas.drawOval(cap,fill); canvas.drawOval(cap,stroke); stickSymbol(canvas,cx,cy,u); break;
   case SHOULDER: shoulder(canvas,cap,u,false); break;
   case TRIGGER: shoulder(canvas,cap,u,true); break;
   case PILL: { android.graphics.RectF pill=new android.graphics.RectF(cap.left,cy-u*0.20f,cap.right,cy+u*0.20f); canvas.drawRoundRect(pill,u*0.20f,u*0.20f,fill); canvas.drawRoundRect(pill,u*0.20f,u*0.20f,stroke); capText(canvas,cx,cy,u*0.30f); break; }
   case DPAD: dpad(canvas,cx,cy,u); break;
   default: canvas.drawRoundRect(cap,u*0.16f,u*0.16f,fill); canvas.drawRoundRect(cap,u*0.16f,u*0.16f,stroke); capText(canvas,cx,cy,u*0.34f); break;
  }
  if(glyph.holdRelease) { // down chevron then up chevron at the cap foot: press, then let go
   float y=b.bottom-u*0.10f;
   canvas.drawLine(cx-u*0.18f,y-u*0.08f,cx-u*0.09f,y,stroke); canvas.drawLine(cx-u*0.09f,y,cx,y-u*0.08f,stroke);
   canvas.drawLine(cx+u*0.02f,y,cx+u*0.11f,y-u*0.08f,stroke); canvas.drawLine(cx+u*0.11f,y-u*0.08f,cx+u*0.20f,y,stroke);
  }
  if(glyph.repeat>1) { // repeat dots: the same press, again
   float y=b.top+u*0.10f;
   for(int i=0;i<glyph.repeat;i++) canvas.drawCircle(cx+(i-(glyph.repeat-1)/2f)*u*0.16f,y,u*0.035f,text);
  }
 }
 private void faceSymbol(android.graphics.Canvas canvas,float cx,float cy,float u) {
  float r=u*0.24f;
  if(glyph.symbol.equals("×")) { canvas.drawLine(cx-r,cy-r,cx+r,cy+r,stroke); canvas.drawLine(cx-r,cy+r,cx+r,cy-r,stroke); }
  else if(glyph.symbol.equals("○")) canvas.drawCircle(cx,cy,r,stroke);
  else if(glyph.symbol.equals("□")) canvas.drawRect(cx-r,cy-r,cx+r,cy+r,stroke);
  else if(glyph.symbol.equals("△")) { android.graphics.Path tri=new android.graphics.Path(); tri.moveTo(cx,cy-r); tri.lineTo(cx+r,cy+r*0.8f); tri.lineTo(cx-r,cy+r*0.8f); tri.close(); canvas.drawPath(tri,stroke); }
  else capText(canvas,cx,cy,u*0.34f);
 }
 private void stickSymbol(android.graphics.Canvas canvas,float cx,float cy,float u) {
  if(glyph.symbol.equals("◀") || glyph.symbol.equals("▶")) {
   float dir=glyph.symbol.equals("◀")?-1f:1f;
   android.graphics.Path arrow=new android.graphics.Path();
   arrow.moveTo(cx+dir*u*0.24f,cy); arrow.lineTo(cx-dir*u*0.16f,cy-u*0.20f); arrow.lineTo(cx-dir*u*0.16f,cy+u*0.20f); arrow.close();
   canvas.drawPath(arrow,text);
  } else { canvas.drawCircle(cx,cy,u*0.24f,stroke); canvas.drawCircle(cx,cy,u*0.07f,text); }
 }
 private void shoulder(android.graphics.Canvas canvas,android.graphics.RectF cap,float u,boolean trigger) {
  android.graphics.RectF body=new android.graphics.RectF(cap.left,cap.top+u*0.14f,cap.right,cap.bottom-(trigger?u*0.20f:u*0.26f));
  canvas.drawRoundRect(body,u*0.14f,u*0.14f,fill); canvas.drawRoundRect(body,u*0.14f,u*0.14f,stroke);
  capText(canvas,(body.left+body.right)/2f,(body.top+body.bottom)/2f,u*0.30f);
  float side=glyph.label.startsWith("L")?-1f:1f; // notch ticks on the button's own side, as in the tutorial model
  int ticks=trigger?2:1;
  for(int i=0;i<ticks;i++) { float x=(body.left+body.right)/2f+side*(u*0.30f-i*u*0.16f); canvas.drawLine(x,body.bottom+u*0.05f,x,body.bottom+u*0.16f,stroke); }
 }
 private void dpad(android.graphics.Canvas canvas,float cx,float cy,float u) {
  float arm=u*0.15f,reach=u*0.40f;
  android.graphics.Path plus=new android.graphics.Path();
  plus.moveTo(cx-arm,cy-reach); plus.lineTo(cx+arm,cy-reach); plus.lineTo(cx+arm,cy-arm); plus.lineTo(cx+reach,cy-arm);
  plus.lineTo(cx+reach,cy+arm); plus.lineTo(cx+arm,cy+arm); plus.lineTo(cx+arm,cy+reach); plus.lineTo(cx-arm,cy+reach);
  plus.lineTo(cx-arm,cy+arm); plus.lineTo(cx-reach,cy+arm); plus.lineTo(cx-reach,cy-arm); plus.lineTo(cx-arm,cy-arm); plus.close();
  canvas.drawPath(plus,fill); canvas.drawPath(plus,stroke);
  float dx=glyph.symbol.equals("◀")?-1f:glyph.symbol.equals("▶")?1f:0f,dy=glyph.symbol.equals("▲")?-1f:glyph.symbol.equals("▼")?1f:0f;
  canvas.drawCircle(cx+dx*u*0.24f,cy+dy*u*0.24f,u*0.06f,text);
 }
 private void capText(android.graphics.Canvas canvas,float cx,float cy,float size) {
  text.setTextSize(inline?size*1.7f:size);
  android.graphics.Paint.FontMetrics fm=text.getFontMetrics();
  canvas.drawText(glyph.label,cx,cy-(fm.ascent+fm.descent)/2f,text);
 }
 @Override public void setAlpha(int alpha) { stroke.setAlpha(alpha); fill.setAlpha(alpha); text.setAlpha(alpha); }
 @Override public void setColorFilter(android.graphics.ColorFilter colorFilter) { stroke.setColorFilter(colorFilter); fill.setColorFilter(colorFilter); text.setColorFilter(colorFilter); }
 @Override public int getOpacity() { return android.graphics.PixelFormat.TRANSLUCENT; }
 }
