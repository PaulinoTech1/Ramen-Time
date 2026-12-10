package com.ramentime.game.controllers;

/** Save depth pass checks: slot occupancy and summary honesty. */
public final class SaveSlotPolicyChecks {
 private static int checks;
 private static void require(boolean ok,String what) {
  ++checks;
  if(!ok) { System.err.println("FAIL: "+what); System.exit(1); }
 }
 public static void main(String[] args) {
  require(!SaveSlotPolicy.occupied(0),"empty prefs read empty");
  require(SaveSlotPolicy.occupied(1),"any single record occupies the slot");
  require(SaveSlotPolicy.occupied(44),"full bundle occupies the slot");

  SaveSlotPolicy.Summary s=SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 4 2\n");
  require(s!=null && s.seals==3 && s.day==2,"well-formed record parses");
  s=SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 0 -1 1\n");
  require(s!=null && s.seals==0 && s.day==1,"valid zero seals is a real summary, not a fallback trigger");
  require(SaveSlotPolicy.parseSummary(0,null)==null,"absent record falls back");
  require(SaveSlotPolicy.parseSummary(0,"") ==null,"empty record falls back");
  require(SaveSlotPolicy.parseSummary(1,"RTSLOT 1 12345\n0 1 3 4 2\n")==null,"record naming another slot falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 0 0 -1 1\n")==null,"unoccupied record falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 999 4 2\n")==null,"seals out of range falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 -1 4 2\n")==null,"negative seals falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 19 2\n")==null,"checkpoint boss out of range falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 4 0\n")==null,"day zero falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 4 100001\n")==null,"day past cap falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 2 12345\n0 1 3 4 2\n")==null,"unknown version falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTBOSS 1 12345\n0 1 3 4 2\n")==null,"wrong magic falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 4 2 extra\n")==null,"trailing tokens fall back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 three 4 2\n")==null,"non-numeric seals falls back");
  require(SaveSlotPolicy.parseSummary(4,"RTSLOT 1 12345\n4 1 3 4 2\n")==null,"slot out of range falls back");
  // Save depth pass 2 strictness: Susano checkpoint, seals without a
  // checkpoint, non-canonical integers, non-numeric hash.
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 14 18 2\n")==null,"Susano checkpoint falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 3 -1 2\n")==null,"seals without a checkpoint falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 0 15 2\n")!=null,"pig checkpoint at zero seals is a real summary");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 +3 4 2\n")==null,"plus-signed seals falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 12345\n0 1 03 4 2\n")==null,"leading-zero seals falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 notahash\n0 1 3 4 2\n")==null,"non-numeric hash falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 4294967296\n0 1 3 4 2\n")==null,"hash past uint32 falls back");
  require(SaveSlotPolicy.parseSummary(0,"RTSLOT 1 4294967295\n0 1 3 4 2\n")!=null,"max uint32 hash parses");
  System.out.println("SaveSlotPolicyChecks: "+checks+" checks passed");
 }
}
