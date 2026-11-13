package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.List;

/** Character-select state machine (Phase F, spec section 8). Twelve
 * slots, each bound to at most one roster profile; the same profile
 * can never be active twice (the UI-layer duplicate prevention, on top
 * of the Phase E bindSlot uniqueness the session enforces at load).
 * Input ownership: a controller edit names its own slot and is
 * rejected for any other slot; host/touch edits (editor HOST) may
 * change any slot. Roster mutations (create/rename/delete) run through
 * the Phase B/C APIs in the Activity; this class holds the roster
 * snapshot and drops assignments that name profiles the snapshot no
 * longer contains. The host is the explicit host profile when set and
 * active, else the first bound slot's profile, else none (0).
 * Android-free; the Activity drives it from buttons, dialogs, and
 * per-device D-pad input. */
final class CharacterSelect {
 static final int SLOTS=12;
 /** Editor id for host/touch edits, which may change any slot. A
  * controller edit passes its own slot number instead. */
 static final int HOST=-1;
 /** One roster row: the profile id, display name, and level. Template
  * identity is baked into the profile at creation and is not listed. */
 static final class Entry {
  final long id; final String name; final int level;
  Entry(long id,String name,int level) { this.id=id; this.name=name; this.level=level; }
 }
 /** One template row for the create dialog. */
 static final class Template {
  final int index; final String name; final String blurb;
  Template(int index,String name,String blurb) { this.index=index; this.name=name; this.blurb=blurb; }
 }
 private final List<Entry> roster=new ArrayList<>();
 private final List<Template> templates=new ArrayList<>();
 private final long[] slotProfile=new long[SLOTS];
 private long explicitHost;
 /** Replace the roster snapshot (after a load or a roster mutation).
  * Assignments naming ids the snapshot no longer holds are dropped
  * (fail closed: a deleted profile never stays selected); the
  * explicit host is cleared when its profile is gone. */
 void setRoster(List<Entry> entries,List<Template> templateList) {
  roster.clear();
  if(entries!=null) roster.addAll(entries);
  templates.clear();
  if(templateList!=null) templates.addAll(templateList);
  for(int i=0;i<SLOTS;i++) if(slotProfile[i]!=0 && find(slotProfile[i])==null) slotProfile[i]=0;
  if(explicitHost!=0 && (find(explicitHost)==null || slotOf(explicitHost)<0)) explicitHost=0;
 }
 List<Entry> roster() { return new ArrayList<>(roster); }
 List<Template> templates() { return new ArrayList<>(templates); }
 Entry find(long id) {
  for(Entry e:roster) if(e.id==id) return e;
  return null;
 }
 int slotOf(long id) {
  if(id==0) return -1;
  for(int i=0;i<SLOTS;i++) if(slotProfile[i]==id) return i;
  return -1;
 }
 long profileAt(int slot) { return slot<0 || slot>=SLOTS?0:slotProfile[slot]; }
 /** Assign a profile to a slot. Rejected (state unchanged) when the
  * editor is a controller naming another slot, the slot is out of
  * range, the id is not in the roster, or the id is already active in
  * another slot. Assigning the id already on this slot is a no-op
  * success. */
 boolean select(int slot,int editor,long profileId) {
  if(slot<0 || slot>=SLOTS || (editor!=HOST && editor!=slot)) return false;
  if(profileId==0) return clear(slot,editor);
  if(find(profileId)==null) return false;
  int other=slotOf(profileId);
  if(other>=0 && other!=slot) return false;
  slotProfile[slot]=profileId;
  return true;
 }
 boolean clear(int slot,int editor) {
  if(slot<0 || slot>=SLOTS || (editor!=HOST && editor!=slot)) return false;
  slotProfile[slot]=0;
  return true;
 }
 /** Move a slot's selection to the next/previous roster entry,
  * skipping profiles active in other slots and wrapping around. An
  * empty slot lands on the first (direction>0) or last
  * (direction<0) available entry. No-op when the roster is empty or
  * every entry is active elsewhere. */
 boolean cycle(int slot,int editor,int direction) {
  if(slot<0 || slot>=SLOTS || (editor!=HOST && editor!=slot) || direction==0 || roster.isEmpty()) return false;
  int step=direction>0?1:-1;
  int start=-1;
  for(int i=0;i<roster.size();i++) if(roster.get(i).id==slotProfile[slot]) { start=i; break; }
  if(start<0 && step<0) start=roster.size(); // empty + up: the first candidate is the last entry
  for(int n=1;n<=roster.size();n++) {
   int at=((start+n*step)%roster.size()+roster.size())%roster.size();
   long id=roster.get(at).id;
   int other=slotOf(id);
   if(other<0 || other==slot) { slotProfile[slot]=id; return true; }
  }
  return false;
 }
 /** Name the host profile. Host-only (touch): a controller cannot
  * name itself host. The profile must be active in some slot. */
 boolean setHost(long profileId,int editor) {
  if(editor!=HOST || profileId==0 || slotOf(profileId)<0) return false;
  explicitHost=profileId;
  return true;
 }
 /** The effective host profile: explicit when set and active, else
  * the first bound slot's profile, else 0 (no host). */
 long hostProfile() {
  if(explicitHost!=0 && slotOf(explicitHost)>=0) return explicitHost;
  for(int i=0;i<SLOTS;i++) if(slotProfile[i]!=0) return slotProfile[i];
  return 0;
 }
 /** The slot bindings for the game Intent: profile ids per slot, 0
  * for empty slots. A copy; mutating it changes nothing here. */
 long[] bindings() { return slotProfile.clone(); }
 /** Invariant check: every active id is in the roster and no id is
  * active twice. */
 boolean validate() {
  for(int i=0;i<SLOTS;i++) {
   if(slotProfile[i]==0) continue;
   if(find(slotProfile[i])==null) return false;
   for(int j=i+1;j<SLOTS;j++) if(slotProfile[j]==slotProfile[i]) return false;
  }
  return true;
 }
}
