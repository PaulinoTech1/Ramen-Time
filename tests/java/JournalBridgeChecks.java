package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.List;

/** Batch C (R2): host checks for JournalBridgePolicy (P-cases). The
 * bridge eligibility truth table, cursor movement, cursor marking,
 * title-line detection, the single-selection-row invariant, the
 * Continue-clear predicate, and the S2 query parse. Run via
 * tests/run-java-checks.cmd, like TextHidePolicyChecks.
 *
 * <p>P-6 note: these checks pin the anyRecordPresent predicate
 * semantics. The GameActivity enumeration (one flag per restored*
 * field, captured before the restore block consumes them) is verified
 * by code inspection at gate time: the restore predicate must list
 * every restored* field the block reads, or a Continue with records
 * present only in the missing field would keep a stale pick.</p> */
public final class JournalBridgeChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static JournalBridgePolicy.Target t(int quest,int lifecycle) { return new JournalBridgePolicy.Target(quest,lifecycle,0,1); }
 private static List<JournalBridgePolicy.Target> list(JournalBridgePolicy.Target... ts) {
  List<JournalBridgePolicy.Target> out=new ArrayList<>();
  for(JournalBridgePolicy.Target target:ts) out.add(target);
  return out;
 }
 private static final String JOURNAL="QUEST JOURNAL\n [?] Solo Bowl (discovered)\n    -> Kuru Kuru counter, in the Market\n [*] The Right Ramen (active)\n    -> The mathematician\n--- Completed ---\n [X] The Soft Soul (complete)\n    Ending: Warmth\nComplete: 1/3 known, of 24 quests.\n";
 private static int gtLines(String text) {
  int n=0;
  for(String line:text.split("\n",-1)) if(line.startsWith(">")) n++;
  return n;
 }
 public static void main(String[] args) {
  check(JournalBridgePolicy.JOURNAL_PANEL==2,"the journal panel id is 2");
  // P-1: the full 256-combination truth table, fixed precedence.
  for(int mask=0;mask<256;mask++) {
   boolean paused=(mask&1)!=0; boolean panelIs2=(mask&2)!=0; boolean freshDown=(mask&4)!=0;
   boolean mapBound=(mask&8)!=0; boolean hasSlot=(mask&16)!=0; boolean cursorPickable=(mask&32)!=0;
   boolean mapKnown=(mask&64)!=0; boolean mapBlocked=(mask&128)!=0;
   JournalBridgePolicy.BridgeAbort expected;
   if(!paused) expected=JournalBridgePolicy.BridgeAbort.NOT_PAUSED;
   else if(!panelIs2) expected=JournalBridgePolicy.BridgeAbort.WRONG_PANEL;
   else if(!freshDown) expected=JournalBridgePolicy.BridgeAbort.NOT_FRESH_DOWN;
   else if(!mapBound) expected=JournalBridgePolicy.BridgeAbort.MAP_UNBOUND;
   else if(!hasSlot) expected=JournalBridgePolicy.BridgeAbort.NO_SLOT;
   else if(!cursorPickable) expected=JournalBridgePolicy.BridgeAbort.CURSOR_NOT_PICKABLE;
   else if(!mapKnown) expected=JournalBridgePolicy.BridgeAbort.MAP_UNKNOWN;
   else if(mapBlocked) expected=JournalBridgePolicy.BridgeAbort.MAP_BLOCKED;
   else expected=JournalBridgePolicy.BridgeAbort.ELIGIBLE;
   JournalBridgePolicy.BridgeAbort actual=JournalBridgePolicy.bridgeAbortReason(paused,panelIs2?2:0,freshDown,mapBound,hasSlot,cursorPickable,mapKnown,mapBlocked);
   check(actual==expected,"P-1: truth table mask "+mask);
  }
  // P-1 panel sweep: only panel 2 is eligible when every other gate passes.
  for(int panel=0;panel<=5;panel++) {
   JournalBridgePolicy.BridgeAbort r=JournalBridgePolicy.bridgeAbortReason(true,panel,true,true,true,true,true,false);
   check(r==(panel==2?JournalBridgePolicy.BridgeAbort.ELIGIBLE:JournalBridgePolicy.BridgeAbort.WRONG_PANEL),"P-1: panel sweep "+panel);
  }
  // P-1: bridgeInputEligible agrees with the table's input subset.
  for(int mask=0;mask<64;mask++) {
   boolean paused=(mask&1)!=0; boolean panelIs2=(mask&2)!=0; boolean freshDown=(mask&4)!=0;
   boolean mapBound=(mask&8)!=0; boolean hasSlot=(mask&16)!=0; boolean cursorPickable=(mask&32)!=0;
   boolean eligible=JournalBridgePolicy.bridgeInputEligible(paused,panelIs2?2:0,freshDown,mapBound,hasSlot,cursorPickable);
   check(eligible==(paused&&panelIs2&&freshDown&&mapBound&&hasSlot&&cursorPickable),"P-1: input subset mask "+mask);
  }
  // P-2: cursor movement, wrap, clamp, reset, empty.
  check(JournalBridgePolicy.moveCursor(-1,1,3)==0,"P-2: a cursor of -1 lands on the first entry");
  check(JournalBridgePolicy.moveCursor(0,1,3)==1,"P-2: down moves forward");
  check(JournalBridgePolicy.moveCursor(2,1,3)==0,"P-2: down wraps at the end");
  check(JournalBridgePolicy.moveCursor(0,-1,3)==2,"P-2: up wraps at the start");
  check(JournalBridgePolicy.moveCursor(1,-1,3)==0,"P-2: up moves backward");
  check(JournalBridgePolicy.moveCursor(1,0,3)==1,"P-2: a zero direction keeps the cursor");
  check(JournalBridgePolicy.moveCursor(0,1,0)==-1,"P-2: an empty list yields -1");
  check(JournalBridgePolicy.moveCursor(9,0,3)==2,"P-2: a zero direction clamps an overshoot");
  check(JournalBridgePolicy.moveCursor(9,1,3)==1,"P-2: movement from an overshoot wraps from the clamped position");
  check(JournalBridgePolicy.clampCursor(-1,3)==0,"P-2: clamp lifts a negative cursor");
  check(JournalBridgePolicy.clampCursor(9,3)==2,"P-2: clamp caps an overshoot");
  check(JournalBridgePolicy.clampCursor(1,3)==1,"P-2: clamp keeps an in-range cursor");
  check(JournalBridgePolicy.clampCursor(0,0)==-1,"P-2: clamp on an empty list is -1");
  check(JournalBridgePolicy.resetCursor(3)==0,"P-2: reset lands on the first entry");
  check(JournalBridgePolicy.resetCursor(0)==-1,"P-2: reset on an empty list is -1");
  List<JournalBridgePolicy.Target> targets=list(t(0,1),t(1,2),t(2,3));
  check(JournalBridgePolicy.cursorQuest(targets,0)==0 && JournalBridgePolicy.cursorQuest(targets,2)==2,"P-2: cursor quest reads the parsed index");
  check(JournalBridgePolicy.cursorQuest(targets,-1)==-1 && JournalBridgePolicy.cursorQuest(targets,3)==-1,"P-2: cursor quest is -1 out of range");
  check(JournalBridgePolicy.cursorQuest(null,0)==-1 && JournalBridgePolicy.cursorQuest(list(),0)==-1,"P-2: cursor quest is -1 for a null or empty list");
  check(JournalBridgePolicy.cursorPickable(targets,0) && JournalBridgePolicy.cursorPickable(targets,1),"P-2: Discovered and Active entries are pickable");
  check(!JournalBridgePolicy.cursorPickable(targets,2),"P-2: a Completed entry is never pickable");
  check(!JournalBridgePolicy.cursorPickable(targets,3) && !JournalBridgePolicy.cursorPickable(null,0),"P-2: cursor pickable is false out of range");
  check(!JournalBridgePolicy.isPickable(0) && JournalBridgePolicy.isPickable(1) && JournalBridgePolicy.isPickable(2) && !JournalBridgePolicy.isPickable(3) && !JournalBridgePolicy.isPickable(4),"P-2: pickable is exactly lifecycles 1 and 2");
  // P-3: marking the Nth title line, out-of-range and empty safety.
  String marked0=JournalBridgePolicy.markJournalCursor(JOURNAL,0);
  check(marked0.contains(">[?] Solo Bowl (discovered)"),"P-3: cursor 0 marks the first title line");
  check(!marked0.contains(">[*]") && !marked0.contains(">[X]"),"P-3: cursor 0 marks only the first title line");
  String marked1=JournalBridgePolicy.markJournalCursor(JOURNAL,1);
  check(marked1.contains(">[*] The Right Ramen (active)"),"P-3: cursor 1 marks the second title line");
  String marked2=JournalBridgePolicy.markJournalCursor(JOURNAL,2);
  check(marked2.contains(">[X] The Soft Soul (complete)"),"P-3: cursor 2 marks the completed title line (readable by D-pad, still not pickable)");
  check(JournalBridgePolicy.markJournalCursor(JOURNAL,3).equals(JOURNAL),"P-3: an out-of-range cursor returns the text unchanged");
  check(JournalBridgePolicy.markJournalCursor(JOURNAL,99).equals(JOURNAL),"P-3: a far out-of-range cursor returns the text unchanged");
  check(JournalBridgePolicy.markJournalCursor(JOURNAL,-1).equals(JOURNAL),"P-3: a negative cursor returns the text unchanged");
  check(JournalBridgePolicy.markJournalCursor("",0).equals(""),"P-3: empty text returns unchanged");
  check(JournalBridgePolicy.markJournalCursor(null,0)==null,"P-3: null text returns null");
  check(JournalBridgePolicy.markJournalCursor("QUEST JOURNAL\nNo quests discovered yet.\n",0).equals("QUEST JOURNAL\nNo quests discovered yet.\n"),"P-3: text with no title lines returns unchanged");
  check(marked1.replace(">[*]"," [*]").equals(JOURNAL),"P-3: marking changes only the leading space of one line");
  // P-4: title-line detection.
  check(JournalBridgePolicy.isJournalTitleLine(" [X] Foo"),"P-4: [X] is a title line");
  check(JournalBridgePolicy.isJournalTitleLine(" [*] Foo"),"P-4: [*] is a title line");
  check(JournalBridgePolicy.isJournalTitleLine(" [?] Foo"),"P-4: [?] is a title line");
  check(!JournalBridgePolicy.isJournalTitleLine(" [ ] Foo"),"P-4: a blank glyph is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("--- Completed ---"),"P-4: the divider is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("Complete: 1/3 known, of 24 quests."),"P-4: the count line is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("    -> Kuru Kuru counter"),"P-4: a where-line is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("    Ending: Warmth"),"P-4: a body line is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("QUEST JOURNAL"),"P-4: the header is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("> [X] Foo"),"P-4: an already-marked line is never a title line");
  check(!JournalBridgePolicy.isJournalTitleLine("") && !JournalBridgePolicy.isJournalTitleLine(" [") && !JournalBridgePolicy.isJournalTitleLine(" [X") && !JournalBridgePolicy.isJournalTitleLine(null),"P-4: short and null lines are never title lines");
  // P-5: exactly one selection row in marked text, none unmarked.
  check(gtLines(JOURNAL)==0,"P-5: unmarked text has no selection row");
  check(gtLines(marked0)==1 && gtLines(marked1)==1 && gtLines(marked2)==1,"P-5: marked text has exactly one selection row");
  check(marked0.split("\n",-1).length==JOURNAL.split("\n",-1).length,"P-5: marking preserves the line count");
  // P-6: the Continue-clear predicate.
  check(!JournalBridgePolicy.anyRecordPresent(),"P-6: no records means no clear");
  check(!JournalBridgePolicy.anyRecordPresent(false,false,false),"P-6: all-false means no clear");
  check(JournalBridgePolicy.anyRecordPresent(true),"P-6: one record means clear");
  check(JournalBridgePolicy.anyRecordPresent(false,false,true),"P-6: a late true means clear");
  check(JournalBridgePolicy.anyRecordPresent(true,false,false),"P-6: an early true means clear");
  check(!JournalBridgePolicy.anyRecordPresent((boolean[])null),"P-6: a null array means no clear");
  // S2 query parse: order preserved, malformed lines skipped.
  List<JournalBridgePolicy.Target> parsed=JournalBridgePolicy.parseTargets("0,1,0,1\n1,2,0,1\n3,2,1,0\n2,3,0,1\n");
  check(parsed.size()==4,"parse: four valid lines parse");
  check(parsed.get(0).quest==0 && parsed.get(1).quest==1 && parsed.get(2).quest==3 && parsed.get(3).quest==2,"parse: order is preserved exactly");
  check(parsed.get(2).lifecycle==2 && parsed.get(2).area==1 && parsed.get(2).visited==0,"parse: fields land in the right slots");
  List<JournalBridgePolicy.Target> noArea=JournalBridgePolicy.parseTargets("5,2,-1,0\n");
  check(noArea.size()==1 && noArea.get(0).quest==5 && noArea.get(0).lifecycle==2 && noArea.get(0).area==-1 && noArea.get(0).visited==0,"parse: area -1 parses with visited 0");
  List<JournalBridgePolicy.Target> dirty=JournalBridgePolicy.parseTargets("0,1,0,1\nbogus\n1,2,0\n24,2,0,1\n-2,2,0,1\n4,0,0,1\n5,4,0,1\n6,2,-2,1\n7,2,12,1\n8,2,0,2\n9,2,0,1,extra\n10,2,0,1\n");
  check(dirty.size()==2 && dirty.get(0).quest==0 && dirty.get(1).quest==10,"parse: every malformed or out-of-range line is skipped, valid lines survive");
  // F1: the Recovery campaign line (quest -1) parses, rests under the
  // cursor, and is never pickable.
  List<JournalBridgePolicy.Target> campaign=JournalBridgePolicy.parseTargets("-1,2,7,0\n0,1,0,1\n");
  check(campaign.size()==2 && campaign.get(0).quest==-1 && campaign.get(0).lifecycle==2,"parse: the campaign line parses");
  check(!JournalBridgePolicy.cursorPickable(campaign,0) && JournalBridgePolicy.cursorPickable(campaign,1),"F1: the campaign entry is cursor-visible but never pickable");
  check(JournalBridgePolicy.cursorQuest(campaign,0)==-1,"F1: the campaign entry names no quest");
  // Journal depth 5: Wave 2 areas 10 and 11 parse; area 12 does not.
  List<JournalBridgePolicy.Target> wave2=JournalBridgePolicy.parseTargets("5,2,10,1\n6,2,11,0\n7,2,12,1\n");
  check(wave2.size()==2 && wave2.get(0).area==10 && wave2.get(1).area==11,"parse: Wave 2 areas 10 and 11 parse, 12 is skipped");
  check(JournalBridgePolicy.parseTargets(null).isEmpty() && JournalBridgePolicy.parseTargets("").isEmpty(),"parse: null and empty input yield an empty list");
  check(JournalBridgePolicy.parseTargets("\n\n").isEmpty(),"parse: blank lines yield an empty list");
  System.out.println("JournalBridgeChecks: "+checks+" checks passed");
 }
}
