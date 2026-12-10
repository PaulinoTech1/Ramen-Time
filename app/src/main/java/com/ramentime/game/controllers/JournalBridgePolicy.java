package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.List;

/** Pure policy for the Batch C (R2) journal-to-map bridge: bridge
 * eligibility, the journal cursor, cursor marking, the S2 query parse,
 * and the Continue-restore clear predicate. Android-free, like
 * TextHidePolicy: no JNI calls and no area derivation live here. The
 * effective map area comes from the native effectiveMapArea query
 * (the single source of truth); this class never derives an area
 * ordinal from quest data, and the cursor quest index always comes
 * from the parsed query, never from parsing journal text.
 *
 * <p>Cursor scope: the cursor covers ALL visible journal entries in
 * journal order (the completed section stays readable by D-pad);
 * Confirm and the bridge act only on pickable entries (lifecycle
 * Discovered or Active). Completed entries are no-ops. The cursor
 * marker ("&gt;" at line start, rendered as the single selection row
 * by HudText/GameHudView) is transient position; the "[ACTIVE]"
 * suffix in the native journal text is persistent pick state, and
 * the two never collide.</p> */
final class JournalBridgePolicy {
 private JournalBridgePolicy() {}
 /** Pause panel id of the Quest Journal (GameActivity pausePanel). */
 static final int JOURNAL_PANEL=2;

 /** One parsed line of the questJournalTargets query:
  * "index,lifecycle,area,visited", in journal order. */
 static final class Target {
  final int quest;
  final int lifecycle;
  final int area;
  final int visited;
  Target(int quest,int lifecycle,int area,int visited) {
   this.quest=quest; this.lifecycle=lifecycle; this.area=area; this.visited=visited;
  }
 }

 /** Parse the questJournalTargets query string. Malformed or
  * out-of-range lines are skipped (fail closed: a bad line never
  * invents a quest); a trailing newline is tolerated. Null or empty
  * input yields an empty list. Order is preserved exactly. */
 static List<Target> parseTargets(String text) {
  List<Target> out=new ArrayList<>();
  if(text==null || text.isEmpty()) return out;
  for(String line:text.split("\n")) {
   if(line.isEmpty()) continue;
   String[] parts=line.split(",",-1);
   if(parts.length!=4) continue;
   try {
    int quest=Integer.parseInt(parts[0]);
    int lifecycle=Integer.parseInt(parts[1]);
    int area=Integer.parseInt(parts[2]);
    int visited=Integer.parseInt(parts[3]);
    // Quest -1 is the Recovery campaign entry (F1): cursor-visible,
    // never pickable (cursorPickable requires quest>=0).
    if(quest<-1 || quest>=24) continue;
    if(lifecycle<1 || lifecycle>3) continue;
    // Journal depth 5: areas run 0..11 since Wave 2 (Shrewsbury
    // Street 10, Elm Park 11); the old cap of 9 dropped those
    // entries from the cursor list, shifting every later cursor
    // row off its journal title line.
    if(area<-1 || area>11) continue;
    if(visited!=0 && visited!=1) continue;
    out.add(new Target(quest,lifecycle,area,visited));
   } catch(NumberFormatException ignored) { /* skip the bad line */ }
  }
  return out;
 }

 /** Pickable entries only: Discovered (1) or Active (2). Completed
  * (3) entries are cursor-visible but never picked. */
 static boolean isPickable(int lifecycle) { return lifecycle==1 || lifecycle==2; }

 /** The quest index under the cursor, or -1 when the list is empty or
  * the cursor is out of range. */
 static int cursorQuest(List<Target> targets,int cursor) {
  if(targets==null || cursor<0 || cursor>=targets.size()) return -1;
  return targets.get(cursor).quest;
 }

 /** True when the cursor entry exists and is pickable. */
 static boolean cursorPickable(List<Target> targets,int cursor) {
  if(targets==null || cursor<0 || cursor>=targets.size()) return false;
  return targets.get(cursor).quest>=0 && isPickable(targets.get(cursor).lifecycle);
 }

 /** Move the cursor one step with wrap. An empty list yields -1; a
  * cursor of -1 lands on the first entry; a zero direction keeps the
  * (clamped) cursor. */
 static int moveCursor(int cursor,int direction,int size) {
  if(size<=0) return -1;
  if(cursor<0) return 0;
  int step=direction<0?-1:direction>0?1:0;
  if(step==0) return clampCursor(cursor,size);
  return ((cursor+step)%size+size)%size;
 }

 /** Clamp the cursor into the list after a refresh: -1 for an empty
  * list, else 0..size-1. */
 static int clampCursor(int cursor,int size) {
  if(size<=0) return -1;
  if(cursor<0) return 0;
  if(cursor>=size) return size-1;
  return cursor;
 }

 /** The cursor on panel entry: the first entry, or -1 when empty. */
 static int resetCursor(int size) { return size<=0?-1:0; }

 /** A journal title line: " [X] ", " [*] ", or " [?] " at line start
  * (the questJournalEntryText title format). The divider, the count
  * line, and the 4-space-indented body lines never match. */
 static boolean isJournalTitleLine(String line) {
  return line!=null && line.length()>=5 && line.charAt(0)==' ' && line.charAt(1)=='['
   && (line.charAt(2)=='X' || line.charAt(2)=='*' || line.charAt(2)=='?')
   && line.charAt(3)==']' && line.charAt(4)==' ';
 }

 /** Mark the Nth title line (N = cursor index) as the selection row by
  * replacing its leading space with "&gt;", which HudText.readable
  * converts to the single "› " selection row GameHudView scrolls into
  * view. Out-of-range index, no title lines, or null/empty text
  * return the text unmarked. Exactly one line is ever marked. */
 static String markJournalCursor(String text,int cursorIndex) {
  if(text==null || text.isEmpty() || cursorIndex<0) return text;
  String[] lines=text.split("\n",-1);
  int seen=-1;
  for(int i=0;i<lines.length;i++) {
   if(!isJournalTitleLine(lines[i])) continue;
   seen++;
   if(seen==cursorIndex) {
    lines[i]=">"+lines[i].substring(1);
    break;
   }
  }
  if(seen<cursorIndex) return text;
  StringBuilder out=new StringBuilder();
  for(int i=0;i<lines.length;i++) { if(i>0) out.append('\n'); out.append(lines[i]); }
  return out.toString();
 }

 /** Why a bridge press does not proceed. ELIGIBLE means every gate
  * passed. Precedence is fixed (paused, panel, fresh-down, bound,
  * slot, cursor, known, blocked) so each ineligible combination has
  * exactly one expected reason. Map-already-open is eligible: the
  * bridge skips the toggle and unpauses only. */
 enum BridgeAbort { ELIGIBLE, NOT_PAUSED, WRONG_PANEL, NOT_FRESH_DOWN, MAP_UNBOUND, NO_SLOT, CURSOR_NOT_PICKABLE, MAP_UNKNOWN, MAP_BLOCKED }

 /** The full bridge eligibility truth table. At runtime GameActivity
  * evaluates the input subset (see bridgeInputEligible) and the
  * native mapToggle enforces the map-known/map-blocked gates by
  * returning false; this table pins the complete rule for tests. */
 static BridgeAbort bridgeAbortReason(boolean paused,int panel,boolean freshDown,boolean mapBound,boolean hasSlot,boolean cursorPickable,boolean mapKnown,boolean mapBlocked) {
  if(!paused) return BridgeAbort.NOT_PAUSED;
  if(panel!=JOURNAL_PANEL) return BridgeAbort.WRONG_PANEL;
  if(!freshDown) return BridgeAbort.NOT_FRESH_DOWN;
  if(!mapBound) return BridgeAbort.MAP_UNBOUND;
  if(!hasSlot) return BridgeAbort.NO_SLOT;
  if(!cursorPickable) return BridgeAbort.CURSOR_NOT_PICKABLE;
  if(!mapKnown) return BridgeAbort.MAP_UNKNOWN;
  if(mapBlocked) return BridgeAbort.MAP_BLOCKED;
  return BridgeAbort.ELIGIBLE;
 }

 /** The input subset the paused-branch caller chain evaluates before
  * attempting the bridge: paused, journal panel, fresh ACTION_DOWN,
  * the Map action bound, an assigned slot, and a pickable cursor
  * entry (GameActivity enforces these across the paused branch, the
  * panel-2 binding condition, and runJournalBridge, rather than
  * calling this method). The map-known and map-blocked gates are
  * enforced by the native mapToggle. */
 static boolean bridgeInputEligible(boolean paused,int panel,boolean freshDown,boolean mapBound,boolean hasSlot,boolean cursorPickable) {
  return bridgeAbortReason(paused,panel,freshDown,mapBound,hasSlot,cursorPickable,true,false)==BridgeAbort.ELIGIBLE;
 }

 /** The Continue-clear predicate: true when at least one save record
  * was present for restore. GameActivity passes one flag per
  * restored* field, captured before the restore block consumes them.
  * Fresh campaigns and empty boss-suite state present no records, so
  * the predicate is false there (those paths reconstruct the Session
  * via newCampaign, which clears the pick by construction). */
 static boolean anyRecordPresent(boolean... present) {
  if(present==null) return false;
  for(boolean p:present) if(p) return true;
  return false;
 }
}
