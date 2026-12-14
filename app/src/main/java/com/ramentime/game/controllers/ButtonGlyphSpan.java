package com.ramentime.game.controllers;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.text.SpannableStringBuilder;
import android.text.Spanned;
import android.text.style.ReplacementSpan;

/** Draws a button cap in place of a prompt's button label (ButtonGlyphs runs).
 * The label stays the span's underlying text, so accessibility services read
 * the button name and selection offsets do not move. The cap takes the
 * paint's current colour, so a cap inside a selected row or a gold quest
 * line matches its text, and it is sized from the line's font metrics, so
 * UI Scale and RelativeSizeSpan reach it. */
final class ButtonGlyphSpan extends ReplacementSpan {
 private final PromptLabels.Glyph glyph;
 private ButtonCapDrawable drawable;
 private int drawableColor;

 ButtonGlyphSpan(int keyCode,boolean shapes,String label) { glyph=PromptLabels.capGlyph(keyCode,label,shapes); }

 /** Face buttons, sticks and D-pad arrows are round or square caps; shoulder,
  * trigger, pill and generic caps carry their printed label and widen to fit it. */
 private boolean labelled() {
  switch(glyph.shape) {
   case SHOULDER: case TRIGGER: case PILL: case GENERIC_CAP: return true;
   case FACE_CIRCLE: return !isShape(glyph.symbol) && glyph.label.length()>1;
   default: return false;
  }
 }
 private static boolean isShape(String symbol) { return "×".equals(symbol) || "○".equals(symbol) || "□".equals(symbol) || "△".equals(symbol); }

 private static float capHeight(Paint paint) {
  Paint.FontMetrics fm=paint.getFontMetrics();
  return (fm.descent-fm.ascent)*1.05f;
 }
 private float capWidth(Paint paint) {
  float h=capHeight(paint);
  if(!labelled()) return h;
  Paint measure=new Paint(paint);
  measure.setTextSize(h*0.51f);
  measure.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
  return Math.max(h,measure.measureText(glyph.label)+h*0.55f);
 }

 @Override public int getSize(Paint paint,CharSequence text,int start,int end,Paint.FontMetricsInt fm) {
  if(fm!=null) {
   Paint.FontMetricsInt own=paint.getFontMetricsInt();
   fm.ascent=own.ascent; fm.descent=own.descent; fm.top=own.top; fm.bottom=own.bottom; fm.leading=own.leading;
  }
  float pad=capHeight(paint)*0.12f;
  return Math.round(capWidth(paint)+2*pad);
 }

 @Override public void draw(Canvas canvas,CharSequence text,int start,int end,float x,int top,int y,int bottom,Paint paint) {
  int color=paint.getColor();
  if(drawable==null || drawableColor!=color) { drawable=new ButtonCapDrawable(glyph,color,true); drawableColor=color; }
  Paint.FontMetrics fm=paint.getFontMetrics();
  float h=capHeight(paint),w=capWidth(paint),pad=h*0.12f;
  float centre=y+(fm.ascent+fm.descent)/2f; // the x-height centre of the text on this line
  int left=Math.round(x+pad),capTop=Math.round(centre-h/2f);
  drawable.setBounds(left,capTop,left+Math.round(w),capTop+Math.round(h));
  drawable.draw(canvas);
 }

 /** The marked text as styled text: runs become caps over their labels. */
 static SpannableStringBuilder apply(String marked) {
  java.util.List<ButtonGlyphs.Mark> marks=new java.util.ArrayList<>();
  SpannableStringBuilder out=new SpannableStringBuilder(ButtonGlyphs.parse(marked==null?"":marked,marks));
  for(ButtonGlyphs.Mark m:marks) out.setSpan(new ButtonGlyphSpan(m.keyCode,m.shapes,m.label),m.start,m.end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  return out;
 }
}
