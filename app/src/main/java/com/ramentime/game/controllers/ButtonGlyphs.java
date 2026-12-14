package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.List;

/** Inline button symbols for HUD prompts (2026-12-14: "the buttons [need]
 * to be represented with a Symbol"). A prompt label that names a pad
 * button travels through the text as a marked run: OPEN, one keycode
 * char, one style char, the printed label, CLOSE. The HUD replaces each
 * run with a drawn button cap (ButtonGlyphSpan) and keeps the label as
 * the underlying text, so TalkBack, copy and the selection logic still
 * read "X" or "A". Every other reader (voice, comparisons) strips the
 * markers with plain(). Characters come from the Unicode private use
 * area, which no authored game string uses. Android-free. */
final class ButtonGlyphs {
 static final char OPEN='\uE000',CLOSE='\uE001';
 /** Style chars: the pad's face buttons carry PlayStation shapes, or the printed letters. */
 static final char SHAPES='\uE010',LETTERS='\uE011';
 private static final char KEY_BASE='\uE100';
 private static final int MAX_KEY=0x3FF;
 private ButtonGlyphs() {}

 /** One parsed run: [start,end) of the label in the plain text. */
 static final class Mark {
  final int start,end,keyCode; final boolean shapes; final String label;
  Mark(int start,int end,int keyCode,boolean shapes,String label) { this.start=start; this.end=end; this.keyCode=keyCode; this.shapes=shapes; this.label=label; }
 }

 /** The marked run for a pad button. A label that is empty, or a keycode
  * out of range, returns the label as plain text: no symbol is better
  * than a wrong one. */
 static String mark(int keyCode,boolean shapes,String label) {
  if(label==null || label.isEmpty()) return label==null?"":label;
  if(keyCode<0 || keyCode>MAX_KEY || hasMarker(label)) return plain(label);
  return new StringBuilder(label.length()+4).append(OPEN).append((char)(KEY_BASE+keyCode)).append(shapes?SHAPES:LETTERS).append(label).append(CLOSE).toString();
 }

 static boolean hasMarker(String text) {
  if(text==null) return false;
  for(int i=0;i<text.length();i++) { char c=text.charAt(i); if(c==OPEN || c==CLOSE) return true; }
  return false;
 }

 /** The text with every run reduced to its label (voice, logs, equality). */
 static String plain(String text) {
  if(text==null || !hasMarker(text)) return text==null?"":text;
  return parse(text,null);
 }

 /** The plain text, collecting each run's position into marks (when not null).
  * A malformed run (no CLOSE, short header) keeps its label text and draws
  * no symbol; stray CLOSE chars are dropped. */
 static String parse(String text,List<Mark> marks) {
  StringBuilder out=new StringBuilder(text.length());
  int i=0;
  while(i<text.length()) {
   char c=text.charAt(i);
   if(c==OPEN) {
    int close=text.indexOf(CLOSE,i+1);
    if(close>=i+3) {
     char key=text.charAt(i+1),style=text.charAt(i+2);
     String label=text.substring(i+3,close);
     int keyCode=key-KEY_BASE;
     boolean valid=keyCode>=0 && keyCode<=MAX_KEY && (style==SHAPES || style==LETTERS) && !label.isEmpty() && label.indexOf(OPEN)<0;
     int start=out.length();
     out.append(valid?label:plainTail(text.substring(i+1,close)));
     if(valid && marks!=null) marks.add(new Mark(start,out.length(),keyCode,style==SHAPES,label));
     i=close+1;
     continue;
    }
    i++; // an unterminated OPEN: drop it, keep what follows as text
    continue;
   }
   if(c==CLOSE) { i++; continue; }
   if(c>=KEY_BASE && c<=KEY_BASE+MAX_KEY || c==SHAPES || c==LETTERS) { i++; continue; }
   out.append(c); i++;
  }
  return out.toString();
 }
 private static String plainTail(String inner) {
  StringBuilder out=new StringBuilder(inner.length());
  for(int i=0;i<inner.length();i++) { char c=inner.charAt(i); if(c==OPEN || c==CLOSE || c==SHAPES || c==LETTERS || (c>=KEY_BASE && c<=KEY_BASE+MAX_KEY)) continue; out.append(c); }
  return out.toString();
 }

 static List<Mark> marks(String text) {
  List<Mark> marks=new ArrayList<>();
  parse(text==null?"":text,marks);
  return marks;
 }
}
