package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/** Character-select checks: duplicate prevention at the UI layer,
 * input ownership (one controller edits only its own slot), cycling,
 * host naming and fallback, roster-drop rules, and the validate
 * invariant. */
public final class CharacterSelectChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static List<CharacterSelect.Entry> roster(long... ids) {
  List<CharacterSelect.Entry> entries=new ArrayList<>();
  for(long id:ids) entries.add(new CharacterSelect.Entry(id,"Hero"+id,1));
  return entries;
 }
 private static List<CharacterSelect.Template> templates() {
  return Arrays.asList(new CharacterSelect.Template(0,"June","the regular"),
   new CharacterSelect.Template(4,"Noor","the provisional fifth"));
 }
 private static CharacterSelect fresh() {
  CharacterSelect select=new CharacterSelect();
  select.setRoster(roster(1,2,3,4,5),templates());
  return select;
 }
 public static void main(String[] args) {
  // Duplicate prevention (UI layer, on top of bindSlot uniqueness).
  CharacterSelect select=fresh();
  check(select.select(0,CharacterSelect.HOST,1),"the host assigns slot 0");
  check(select.profileAt(0)==1,"slot 0 holds the assigned profile");
  check(!select.select(1,CharacterSelect.HOST,1),"the same profile cannot activate twice");
  check(select.profileAt(1)==0,"a rejected duplicate leaves the slot empty");
  check(select.select(0,CharacterSelect.HOST,1),"re-assigning the same id to its own slot succeeds");
  check(!select.select(1,CharacterSelect.HOST,99),"an unknown id cannot activate");
  check(!select.select(12,CharacterSelect.HOST,2),"an out-of-range slot cannot activate");
  check(!select.select(-1,CharacterSelect.HOST,2),"a negative slot cannot activate");
  check(select.validate(),"the invariant holds after duplicate attempts");
  // Input ownership: a controller edits only its own slot.
  check(select.select(1,1,2),"a controller assigns its own slot");
  check(!select.select(2,1,3),"a controller cannot edit another slot");
  check(select.profileAt(2)==0,"a cross-slot edit leaves the slot unchanged");
  check(select.select(2,CharacterSelect.HOST,3),"the host may assign any slot");
  check(!select.clear(0,1),"a controller cannot clear another slot");
  check(select.clear(0,0),"a controller clears its own slot");
  check(select.select(0,CharacterSelect.HOST,1),"the host re-assigns slot 0");
  check(!select.select(3,5,4),"an editor naming a different slot is rejected");
  check(!select.cycle(0,1,1),"a controller cannot cycle another slot");
  check(select.validate(),"the invariant holds after ownership attempts");
  // Cycling: order, wrap, skipping, empty-slot landing.
  CharacterSelect cyc=fresh();
  check(cyc.cycle(0,0,1) && cyc.profileAt(0)==1,"an empty slot cycling down lands on the first entry");
  check(cyc.cycle(0,0,1) && cyc.profileAt(0)==2,"cycling down advances");
  check(cyc.cycle(0,0,-1) && cyc.profileAt(0)==1,"cycling up goes back");
  check(cyc.cycle(0,0,-1) && cyc.profileAt(0)==5,"cycling up from the first wraps to the last");
  check(cyc.cycle(0,0,1) && cyc.profileAt(0)==1,"cycling down from the last wraps to the first");
  CharacterSelect up=fresh();
  check(up.cycle(0,0,-1) && up.profileAt(0)==5,"an empty slot cycling up lands on the last entry");
  check(cyc.select(1,CharacterSelect.HOST,2),"slot 1 takes the second entry");
  check(cyc.profileAt(0)==1 && cyc.cycle(0,0,1) && cyc.profileAt(0)==3,"cycling skips profiles active in other slots");
  check(!cyc.cycle(0,0,0),"a zero direction cycles nothing");
  CharacterSelect full=new CharacterSelect();
  full.setRoster(roster(1,2,3,4,5),templates());
  for(int slot=0;slot<5;slot++) check(full.select(slot,CharacterSelect.HOST,slot+1),"filling five slots");
  check(!full.cycle(5,5,1) && full.profileAt(5)==0,"cycling is a no-op when every entry is active elsewhere");
  CharacterSelect empty=new CharacterSelect();
  empty.setRoster(new ArrayList<>(),templates());
  check(!empty.cycle(0,0,1),"cycling is a no-op with an empty roster");
  // Host naming: host-only, requires an active profile; fallback order.
  CharacterSelect host=fresh();
  check(host.hostProfile()==0,"no host with no bindings");
  check(host.select(2,CharacterSelect.HOST,3) && host.hostProfile()==3,"the first bound slot hosts by default");
  check(host.select(0,CharacterSelect.HOST,1) && host.hostProfile()==1,"the fallback follows the lowest bound slot");
  check(!host.setHost(3,2),"a controller cannot name the host");
  check(!host.setHost(99,CharacterSelect.HOST),"an inactive profile cannot be named host");
  check(!host.setHost(0,CharacterSelect.HOST),"an empty id cannot be named host");
  check(host.setHost(3,CharacterSelect.HOST) && host.hostProfile()==3,"the host names an active profile");
  check(host.clear(2,CharacterSelect.HOST) && host.hostProfile()==1,"clearing the host slot falls back to the first bound slot");
  // Roster drops: a deleted profile never stays selected.
  CharacterSelect drop=fresh();
  check(drop.select(0,CharacterSelect.HOST,1) && drop.select(1,CharacterSelect.HOST,2),"two slots bind");
  check(drop.setHost(2,CharacterSelect.HOST),"slot 1 hosts");
  drop.setRoster(roster(1),templates());
  check(drop.profileAt(0)==1 && drop.profileAt(1)==0,"assignments naming removed profiles are dropped");
  check(drop.hostProfile()==1,"the host falls back when its profile leaves the roster");
  check(drop.validate(),"the invariant holds after a roster drop");
  // Bindings copies are isolated.
  long[] bindings=drop.bindings();
  check(bindings.length==12 && bindings[0]==1,"bindings carry the slot ids");
  bindings[0]=99;
  check(drop.profileAt(0)==1,"mutating a bindings copy changes nothing");
  check(drop.find(1)!=null && drop.find(2)==null,"find resolves roster membership");
  check(drop.slotOf(1)==0 && drop.slotOf(2)==-1 && drop.slotOf(0)==-1,"slotOf resolves active ids only");
  check(drop.profileAt(-1)==0 && drop.profileAt(12)==0,"out-of-range slots read empty");
  check(drop.templates().size()==2 && drop.roster().size()==1,"roster and template snapshots are listed");
  System.out.println("CharacterSelect checks="+checks+" PASS");
 }
}
