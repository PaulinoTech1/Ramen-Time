package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Save-migration confirmation driver (Phase F, A-C1). Drives the
 * Phase C journal protocol (save_migration.h) against the "profiles"
 * store: recover first, then prepare, commit, and verify. The protocol
 * relies on exactly one platform guarantee: a SharedPreferences
 * commit() writes its whole Editor batch atomically. This driver
 * upholds it structurally: every protocol step applies its batch
 * through EXACTLY ONE Store.putBatch call, and the production adapter
 * implements putBatch as one Editor commit() (never separate applies).
 * Recovery runs before every run: an AlreadyApplied result does not
 * itself remove a leftover journal, so a stale prepared journal is
 * adjudicated first or the run refuses to start. The driver is
 * Android-free; the Activity supplies the store adapter (prefs +
 * Base64 at the boundary) and the JNI step adapter. Texts cross the
 * JNI bridge unencoded; only the step-result batches are hex-encoded
 * (see HexText). */
final class MigrationDriver {
 /** MigrationOutcome codes, pinned to the enum order in
  * save_migration.h. The JNI bridge returns these codes. */
 static final int PREPARED=0, COMMITTED=1, ALREADY_APPLIED=2, JOURNAL_IN_FLIGHT=3,
  ROSTER_CHANGED=4, NOT_PREPARED=5, INVALID_COMMIT=6, CORRUPT_STORE=7,
  STORAGE_FAILED=8, VERIFY_FAILED=9;
 /** RecoveryOutcome codes, pinned to the enum order in
  * save_migration.h. */
 static final int NO_JOURNAL=0, ROLLED_BACK=1, ROLLED_FORWARD=2,
  CORRUPT_JOURNAL=3, INCONSISTENT=4, RECOVERY_STORAGE_FAILED=5;
 /** recoverFirst returns this when the bridge result is malformed or
  * the batch cannot be applied. */
 static final int BRIDGE_FAILED=-1;
 static final String KEY_ROSTER="roster", KEY_JOURNAL="journal",
  KEY_BACKUP="backup", KEY_APPLIED="applied";
 /** The "profiles" store, in record-text space. putBatch must be
  * atomic: all writes and removals in one commit, or none. */
 interface Store {
  boolean contains(String key);
  String get(String key);
  boolean putBatch(Map<String,String> writes,List<String> removals);
 }
 /** The stateless JNI step functions (ControllerActivity natives).
  * propose/confirm return null on failure; prepare/commit/recover
  * return the encoded step result. */
 interface NativeSteps {
  String propose(byte[] levels,byte[] loadouts,byte[] mastery);
  String confirm(byte[] levels,byte[] loadouts,byte[] mastery,String confirmations,byte[] roster);
  String prepare(String bundle,Snapshot snapshot);
  String commit(String bundle,Snapshot snapshot);
  String recover(Snapshot snapshot);
  boolean verify(String bundle,String roster,String applied,boolean journalPresent);
 }
 /** A consistent read of the four store keys. Texts are null when the
  * key is absent; mask bit 1 roster, 2 journal, 4 backup, 8 applied. */
 static final class Snapshot {
  final String roster, journal, backup, applied; final int mask;
  Snapshot(String roster,String journal,String backup,String applied,int mask) {
   this.roster=roster; this.journal=journal; this.backup=backup; this.applied=applied; this.mask=mask;
  }
  static Snapshot read(Store store) {
   String roster=null,journal=null,backup=null,applied=null; int mask=0;
   if(store.contains(KEY_ROSTER)) { roster=store.get(KEY_ROSTER); mask|=1; }
   if(store.contains(KEY_JOURNAL)) { journal=store.get(KEY_JOURNAL); mask|=2; }
   if(store.contains(KEY_BACKUP)) { backup=store.get(KEY_BACKUP); mask|=4; }
   if(store.contains(KEY_APPLIED)) { applied=store.get(KEY_APPLIED); mask|=8; }
   return new Snapshot(roster,journal,backup,applied,mask);
  }
 }
 /** One proposed slot: the legacy slot, its default template and
  * name, and the progression the migration would copy verbatim. */
 static final class SlotProposal {
  final int slot, templateIndex, level, bossWins, repeatWins; final String name;
  SlotProposal(int slot,int templateIndex,String name,int level,int bossWins,int repeatWins) {
   this.slot=slot; this.templateIndex=templateIndex; this.name=name;
   this.level=level; this.bossWins=bossWins; this.repeatWins=repeatWins;
  }
 }
 static final class Proposal {
  final int slotCount; final List<SlotProposal> slots;
  Proposal(int slotCount,List<SlotProposal> slots) { this.slotCount=slotCount; this.slots=slots; }
 }
 /** One slot's confirmation: confirmed or skipped, with optional
  * template/name overrides (-1 / null keep the proposal). */
 static final class Confirmation {
  final boolean confirmed; final int templateOverride; final String nameOverride;
  Confirmation(boolean confirmed,int templateOverride,String nameOverride) {
   this.confirmed=confirmed; this.templateOverride=templateOverride; this.nameOverride=nameOverride;
  }
 }
 /** A parsed step result: the outcome code plus the single batch the
  * step computed (possibly empty: a refusal carries no batch). */
 static final class ParsedStep {
  final int outcome; final Map<String,String> writes; final List<String> removals;
  ParsedStep(int outcome,Map<String,String> writes,List<String> removals) {
   this.outcome=outcome; this.writes=writes; this.removals=removals;
  }
 }
 static final class Result {
  final int outcome; final String message;
  Result(int outcome,String message) { this.outcome=outcome; this.message=message; }
 }
 private MigrationDriver() {}
 static Proposal propose(NativeSteps nativeSteps,byte[] levels,byte[] loadouts,byte[] mastery) {
  String encoded=nativeSteps.propose(levels,loadouts,mastery);
  return encoded==null?null:parseProposal(encoded);
 }
 static Proposal parseProposal(String encoded) {
  if(encoded==null) return null;
  String[] lines=encoded.split("\n");
  if(lines.length<1) return null;
  int slotCount;
  try { slotCount=Integer.parseInt(lines[0]); } catch(NumberFormatException bad) { return null; }
  if(slotCount<1 || slotCount>12 || lines.length!=slotCount+1) return null;
  List<SlotProposal> slots=new ArrayList<>();
  for(int i=0;i<slotCount;i++) {
   String[] f=lines[i+1].split("\t",-1);
   if(f.length!=7 || !f[0].equals("S")) return null;
   int slot,templateIndex,level,bossWins,repeatWins;
   try {
    slot=Integer.parseInt(f[1]); templateIndex=Integer.parseInt(f[2]);
    level=Integer.parseInt(f[4]); bossWins=Integer.parseInt(f[5]); repeatWins=Integer.parseInt(f[6]);
   } catch(NumberFormatException bad) { return null; }
   if(slot!=i || templateIndex<0 || templateIndex>=12 || level<1) return null;
   String name=HexText.decodeToString(f[3]);
   if(name==null) return null;
   slots.add(new SlotProposal(slot,templateIndex,name,level,bossWins,repeatWins));
  }
  return new Proposal(slotCount,slots);
 }
 /** Encode per-slot confirmations for the JNI bridge: one line per
  * slot, "<slot>\t<0|1>\t<templateOverride>\t<nameHex>". The C++
  * confirm step reads only the proposal's slotCount slots. */
 static String encodeConfirmations(Confirmation[] confirmations) {
  StringBuilder out=new StringBuilder();
  for(int i=0;i<12;i++) {
   Confirmation c=confirmations!=null && i<confirmations.length?confirmations[i]:null;
   boolean confirmed=c!=null && c.confirmed;
   int templateOverride=c==null?-1:c.templateOverride;
   String nameHex=c==null || c.nameOverride==null || c.nameOverride.isEmpty()?"":HexText.encode(c.nameOverride);
   out.append(i).append('\t').append(confirmed?1:0).append('\t').append(templateOverride).append('\t').append(nameHex).append('\n');
  }
  return out.toString();
 }
 static ParsedStep parseStep(String encoded) {
  if(encoded==null || encoded.isEmpty()) return null;
  String[] lines=encoded.split("\n");
  int outcome;
  try { outcome=Integer.parseInt(lines[0]); } catch(NumberFormatException bad) { return null; }
  if(outcome<0 || outcome>9) return null;
  Map<String,String> writes=new LinkedHashMap<>();
  List<String> removals=new ArrayList<>();
  for(int i=1;i<lines.length;i++) {
   String line=lines[i];
   if(line.isEmpty()) return null;
   String[] f=line.split("\t",-1);
   if(f[0].equals("W")) {
    if(f.length!=3 || !isKnownKey(f[1])) return null;
    String value=HexText.decodeToString(f[2]);
    if(value==null || writes.containsKey(f[1])) return null;
    writes.put(f[1],value);
   } else if(f[0].equals("R")) {
    if(f.length!=2 || !isKnownKey(f[1]) || removals.contains(f[1])) return null;
    removals.add(f[1]);
   } else return null;
  }
  return new ParsedStep(outcome,writes,removals);
 }
 private static boolean isKnownKey(String key) {
  return KEY_ROSTER.equals(key) || KEY_JOURNAL.equals(key) || KEY_BACKUP.equals(key) || KEY_APPLIED.equals(key);
 }
 /** Apply one step's batch: EXACTLY ONE putBatch call (A-C1). An
  * empty batch (a refusal) applies nothing and succeeds. */
 static boolean applyBatch(Store store,ParsedStep step) {
  if(step.writes.isEmpty() && step.removals.isEmpty()) return true;
  return store.putBatch(step.writes,step.removals);
 }
 /** Adjudicate a leftover prepared journal before any run. Applies
  * the recovery batch when one is computed (one putBatch). Returns
  * the recovery outcome, or BRIDGE_FAILED when the bridge result is
  * malformed or the batch cannot be applied. */
 static int recoverFirst(Store store,NativeSteps nativeSteps) {
  ParsedStep step=parseStep(nativeSteps.recover(Snapshot.read(store)));
  if(step==null || step.outcome>RECOVERY_STORAGE_FAILED) return BRIDGE_FAILED;
  if(!applyBatch(store,step)) return BRIDGE_FAILED;
  return step.outcome;
 }
 /** The full run: recover first, build the commit bundle, prepare,
  * commit, verify. Each step reads a fresh snapshot and applies at
  * most one batch. Any refusal or failure aborts the run with the
  * outcome and a user-facing message; nothing is retried here. */
 static Result run(Store store,NativeSteps nativeSteps,byte[] levels,byte[] loadouts,byte[] mastery,byte[] roster,Confirmation[] confirmations) {
  int recovery=recoverFirst(store,nativeSteps);
  if(recovery!=NO_JOURNAL && recovery!=ROLLED_BACK && recovery!=ROLLED_FORWARD) {
   if(recovery==CORRUPT_JOURNAL || recovery==INCONSISTENT)
    return new Result(CORRUPT_STORE,"The migration journal is inconsistent. Nothing was changed; the roster is untouched.");
   return new Result(STORAGE_FAILED,"Migration recovery could not finish. Nothing was changed.");
  }
  String bundle=nativeSteps.confirm(levels,loadouts,mastery,encodeConfirmations(confirmations),roster);
  if(bundle==null) return new Result(INVALID_COMMIT,"The migration could not be built. Check that at least one slot is confirmed and the roster is intact.");
  ParsedStep prepared=parseStep(nativeSteps.prepare(bundle,Snapshot.read(store)));
  if(prepared==null) return new Result(INVALID_COMMIT,"The migration prepare step returned an unreadable result. Nothing was changed.");
  if(prepared.outcome==ALREADY_APPLIED) return new Result(ALREADY_APPLIED,"This migration was already applied. No duplicate profiles were created.");
  if(prepared.outcome!=PREPARED) return new Result(prepared.outcome,outcomeMessage(prepared.outcome));
  if(!applyBatch(store,prepared)) return new Result(STORAGE_FAILED,"The migration could not be prepared. Nothing was changed.");
  ParsedStep committed=parseStep(nativeSteps.commit(bundle,Snapshot.read(store)));
  if(committed==null) return new Result(INVALID_COMMIT,"The migration commit step returned an unreadable result. Recovery will adjudicate the prepared journal on the next run.");
  if(committed.outcome!=COMMITTED) return new Result(committed.outcome,outcomeMessage(committed.outcome));
  if(!applyBatch(store,committed)) return new Result(STORAGE_FAILED,"The migration could not be committed. Recovery will adjudicate the prepared journal on the next run.");
  Snapshot fresh=Snapshot.read(store);
  boolean ok=nativeSteps.verify(bundle,fresh.roster,fresh.applied,(fresh.mask&2)!=0);
  if(!ok) return new Result(VERIFY_FAILED,"The migration wrote but did not verify. Recovery will adjudicate on the next run.");
  return new Result(COMMITTED,"Migration complete. The new profiles are in the roster; the legacy save is preserved in the backup.");
 }
 static String outcomeMessage(int outcome) {
  switch(outcome) {
   case PREPARED: return "The migration was prepared but not committed.";
   case COMMITTED: return "Migration complete.";
   case ALREADY_APPLIED: return "This migration was already applied.";
   case JOURNAL_IN_FLIGHT: return "Another migration is in flight. Finish or recover it first.";
   case ROSTER_CHANGED: return "The roster changed since the proposal was built. Review the proposal again.";
   case NOT_PREPARED: return "The migration was not prepared. Nothing was changed.";
   case INVALID_COMMIT: return "The migration bundle failed validation. Nothing was changed.";
   case CORRUPT_STORE: return "The profile store is inconsistent. Nothing was changed.";
   case STORAGE_FAILED: return "The profile store could not be written. Nothing was changed.";
   case VERIFY_FAILED: return "The migration did not verify after writing.";
   default: return "The migration did not complete.";
  }
 }
}
