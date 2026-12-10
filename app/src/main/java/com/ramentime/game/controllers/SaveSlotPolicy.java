package com.ramentime.game.controllers;

/** Save-slot lobby policy (save depth pass, 2026-12-10).
 *
 * Pure and Android-free so the PC checks can pin it. The C++ side
 * (gameplay/save_slots.h) owns the RTSLOT record; this policy only
 * decides what the lobby may claim about a slot:
 *
 * - Occupied means the slot prefs hold ANY record. The old test
 *   (opening/world/boss keys only) read a slot holding any other
 *   campaign records as Empty, so New Game overwrote it with no
 *   overwrite confirmation.
 * - A slot summary trusts the RTSLOT record only when it parses
 *   whole and in range for THIS slot. The old parse accepted any
 *   seals/day integers (a corrupt record read "Seals 999/14"), a
 *   record naming another slot, and an unoccupied record; and a
 *   valid seals=0 was overridden by the boss-record fallback.
 *   The mealHash is verified on the native side at load; the lobby
 *   never claims more than range-checked fields. */
public final class SaveSlotPolicy {
 private SaveSlotPolicy() {}

 public static final int SLOT_COUNT=4;
 public static final int SEAL_COUNT=14;
 public static final int BOSS_COUNT=19;
 public static final int MAX_DAY=100000;

 /** True when a slot prefs file holds any record at all. */
 public static boolean occupied(int recordCount) { return recordCount>0; }

 /** Parsed, range-checked slot summary fields. */
 public static final class Summary {
  public final int seals;
  public final int day;
  Summary(int seals,int day) { this.seals=seals; this.day=day; }
 }

 /** Parse an RTSLOT record ("RTSLOT 1 <hash>" line, then
  * "<slot> <occupied> <seals> <checkpointBoss> <day>") for the
  * given slot. Returns null when the record is absent, malformed,
  * names another slot, is unoccupied, or carries out-of-range
  * fields; the caller then falls back to the boss record. */
 public static Summary parseSummary(int slot,String record) {
  if(slot<0 || slot>=SLOT_COUNT || record==null) return null;
  String[] tok=record.trim().split("\\s+");
  if(tok.length!=8 || !"RTSLOT".equals(tok[0]) || !"1".equals(tok[1])) return null;
  try {
   int recordSlot=Integer.parseInt(tok[3]);
   int occupied=Integer.parseInt(tok[4]);
   int seals=Integer.parseInt(tok[5]);
   int checkpointBoss=Integer.parseInt(tok[6]);
   int day=Integer.parseInt(tok[7]);
   if(recordSlot!=slot || occupied!=1) return null;
   if(seals<0 || seals>SEAL_COUNT) return null;
   if(checkpointBoss<-1 || checkpointBoss>=BOSS_COUNT) return null;
   if(day<1 || day>MAX_DAY) return null;
   return new Summary(seals,day);
  } catch(NumberFormatException bad) { return null; }
 }
}
