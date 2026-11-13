package com.ramentime.game.controllers;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Migration driver checks: recover-first ordering, exactly one
 * putBatch per protocol step (A-C1), AlreadyApplied short-circuit,
 * refusal handling, fresh snapshots per step, and strict parsing of
 * proposals, confirmations, and step results. The fakes stand in for
 * the prefs store and the JNI bridge; the production adapter's one
 * commit() per batch is the platform half of A-C1. */
public final class MigrationDriverChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }

 static final class FakeStore implements MigrationDriver.Store {
  final Map<String,String> data=new LinkedHashMap<>();
  int putBatchCalls;
  final List<Map<String,String>> batches=new ArrayList<>();
  final List<List<String>> batchRemovals=new ArrayList<>();
  boolean failNext;
  public boolean contains(String key) { return data.containsKey(key); }
  public String get(String key) { return data.get(key); }
  public boolean putBatch(Map<String,String> writes,List<String> removals) {
   ++putBatchCalls;
   batches.add(new LinkedHashMap<>(writes));
   batchRemovals.add(new ArrayList<>(removals));
   if(failNext) { failNext=false; return false; }
   data.putAll(writes);
   for(String key:removals) data.remove(key);
   return true;
  }
 }

 static final class FakeSteps implements MigrationDriver.NativeSteps {
  final List<String> calls=new ArrayList<>();
  String proposeResult, confirmResult, prepareResult, commitResult, recoverResult;
  boolean verifyResult=true;
  int prepareMask=-1, commitMask=-1;
  String lastBundle, lastConfirmations;
  public String propose(byte[] levels,byte[] loadouts,byte[] mastery) { calls.add("propose"); return proposeResult; }
  public String confirm(byte[] levels,byte[] loadouts,byte[] mastery,String confirmations,byte[] roster) {
   calls.add("confirm"); lastConfirmations=confirmations; return confirmResult;
  }
  public String prepare(String bundle,MigrationDriver.Snapshot snapshot) { calls.add("prepare"); lastBundle=bundle; prepareMask=snapshot.mask; return prepareResult; }
  public String commit(String bundle,MigrationDriver.Snapshot snapshot) { calls.add("commit"); commitMask=snapshot.mask; return commitResult; }
  public String recover(MigrationDriver.Snapshot snapshot) { calls.add("recover"); return recoverResult; }
  public boolean verify(String bundle,String roster,String applied,boolean journalPresent) { calls.add("verify"); return verifyResult; }
 }

 private static MigrationDriver.Confirmation[] allConfirmed() {
  MigrationDriver.Confirmation[] confirmations=new MigrationDriver.Confirmation[12];
  for(int i=0;i<12;i++) confirmations[i]=new MigrationDriver.Confirmation(true,-1,null);
  return confirmations;
 }

 public static void main(String[] args) {
  byte[] legacy=new byte[]{1,2,3};
  // --- recoverFirst: order, single batch, empty batch, failures ---
  {
   FakeStore store=new FakeStore();
   store.data.put(MigrationDriver.KEY_JOURNAL,"stale");
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="1\nR\tjournal";
   check(MigrationDriver.recoverFirst(store,steps)==MigrationDriver.ROLLED_BACK,"recovery reports the roll-back");
   check(store.putBatchCalls==1,"recovery applies exactly one batch");
   check(!store.contains(MigrationDriver.KEY_JOURNAL),"the recovery batch removes the stale journal");
   check(steps.calls.equals(Arrays.asList("recover")),"recoverFirst calls only recover");
  }
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   check(MigrationDriver.recoverFirst(store,steps)==MigrationDriver.NO_JOURNAL,"no journal reports cleanly");
   check(store.putBatchCalls==0,"an empty recovery batch applies no putBatch");
  }
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="garbage";
   check(MigrationDriver.recoverFirst(store,steps)==MigrationDriver.BRIDGE_FAILED,"a malformed recovery result fails the bridge");
   check(store.putBatchCalls==0,"a malformed recovery applies nothing");
   steps.recoverResult="7";
   check(MigrationDriver.recoverFirst(store,steps)==MigrationDriver.BRIDGE_FAILED,"a migration outcome code is not a recovery outcome");
  }
  {
   FakeStore store=new FakeStore();
   store.data.put(MigrationDriver.KEY_JOURNAL,"stale");
   store.failNext=true;
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="1\nR\tjournal";
   check(MigrationDriver.recoverFirst(store,steps)==MigrationDriver.BRIDGE_FAILED,"a failed batch fails recovery");
   check(store.putBatchCalls==1,"the failed batch was attempted exactly once");
  }
  // --- applyBatch: exactly one call, empty is a no-op success ---
  {
   FakeStore store=new FakeStore();
   Map<String,String> writes=new LinkedHashMap<>();
   writes.put(MigrationDriver.KEY_ROSTER,"r");
   MigrationDriver.ParsedStep step=new MigrationDriver.ParsedStep(0,writes,new ArrayList<>());
   check(MigrationDriver.applyBatch(store,step) && store.putBatchCalls==1,"a non-empty batch applies once");
   MigrationDriver.ParsedStep empty=new MigrationDriver.ParsedStep(0,new LinkedHashMap<>(),new ArrayList<>());
   check(MigrationDriver.applyBatch(store,empty) && store.putBatchCalls==1,"an empty batch applies no putBatch");
  }
  // --- Full run: order, two batches, fresh snapshots, verify ---
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="0\nW\tjournal\t4a\nW\tbackup\t42";
   steps.commitResult="1\nW\troster\t52\nW\tapplied\t41\nR\tjournal";
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.COMMITTED,"the happy path commits");
   check(steps.calls.equals(Arrays.asList("recover","confirm","prepare","commit","verify")),"the run orders recover, confirm, prepare, commit, verify");
   check(store.putBatchCalls==2,"the run applies exactly two batches: prepare and commit");
   check(steps.prepareMask==0,"prepare reads a fresh snapshot of the empty store");
   check(steps.commitMask==6,"commit reads a fresh snapshot including the prepared journal and backup");
   check("R".equals(store.get(MigrationDriver.KEY_ROSTER)) && "A".equals(store.get(MigrationDriver.KEY_APPLIED)),"the commit batch writes roster and applied log");
   check(!store.contains(MigrationDriver.KEY_JOURNAL) && "B".equals(store.get(MigrationDriver.KEY_BACKUP)),"the commit batch removes the journal and keeps the backup");
   check(steps.lastConfirmations!=null && steps.lastConfirmations.split("\n").length==12,"confirm receives twelve confirmation lines");
  }
  // --- Recovery rolls forward, then the run proceeds (three batches) ---
  {
   FakeStore store=new FakeStore();
   store.data.put(MigrationDriver.KEY_JOURNAL,"stale");
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="2\nR\tjournal";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="0\nW\tjournal\t4a";
   steps.commitResult="1\nW\troster\t52\nR\tjournal";
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.COMMITTED,"a rolled-forward recovery lets the run proceed");
   check(store.putBatchCalls==3,"recovery plus prepare plus commit is three single batches");
  }
  // --- AlreadyApplied short-circuits with no batch and no commit ---
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="2";
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.ALREADY_APPLIED,"an applied migration short-circuits");
   check(store.putBatchCalls==0,"the short-circuit writes nothing");
   check(!steps.calls.contains("commit") && !steps.calls.contains("verify"),"the short-circuit never commits or verifies");
  }
  // --- Corrupt or inconsistent journals refuse before confirm ---
  for(String code:new String[]{"3","4"}) {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult=code;
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.CORRUPT_STORE,"a bad journal refuses the run");
   check(steps.calls.equals(Arrays.asList("recover")),"a bad journal never reaches confirm");
   check(store.putBatchCalls==0,"a bad journal writes nothing");
  }
  // --- Prepare refusals abort with no commit ---
  for(String code:new String[]{"3","4"}) {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult=code;
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==Integer.parseInt(code),"a prepare refusal reports its outcome");
   check(!steps.calls.contains("commit"),"a prepare refusal never commits");
   check(store.putBatchCalls==0,"a prepare refusal writes nothing");
  }
  // --- Commit refusal after a prepared batch ---
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="0\nW\tjournal\t4a";
   steps.commitResult="5";
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.NOT_PREPARED,"a commit refusal reports not-prepared");
   check(store.putBatchCalls==1,"only the prepare batch was applied");
   check(!steps.calls.contains("verify"),"a commit refusal never verifies");
  }
  // --- Verify failure after a committed batch ---
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="0\nW\tjournal\t4a";
   steps.commitResult="1\nW\troster\t52\nR\tjournal";
   steps.verifyResult=false;
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.VERIFY_FAILED,"a failed verify reports verify-failed");
   check(store.putBatchCalls==2,"prepare and commit batches were applied before verify");
  }
  // --- Null bundle and malformed steps ---
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult=null;
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.INVALID_COMMIT,"a null bundle aborts before prepare");
   check(!steps.calls.contains("prepare"),"a null bundle never prepares");
  }
  {
   FakeStore store=new FakeStore();
   FakeSteps steps=new FakeSteps();
   steps.recoverResult="0";
   steps.confirmResult="BUNDLE";
   steps.prepareResult="bogus";
   MigrationDriver.Result result=MigrationDriver.run(store,steps,legacy,legacy,legacy,null,allConfirmed());
   check(result.outcome==MigrationDriver.INVALID_COMMIT,"a malformed prepare result aborts");
   check(store.putBatchCalls==0,"a malformed prepare writes nothing");
  }
  // --- parseStep strictness ---
  check(MigrationDriver.parseStep(null)==null,"a null step is rejected");
  check(MigrationDriver.parseStep("")==null,"an empty step is rejected");
  check(MigrationDriver.parseStep("10")==null,"an out-of-range outcome is rejected");
  check(MigrationDriver.parseStep("-1")==null,"a negative outcome is rejected");
  check(MigrationDriver.parseStep("0\nX\troster")==null,"an unknown batch op is rejected");
  check(MigrationDriver.parseStep("0\nW\tbogus\t61")==null,"an unknown key is rejected");
  check(MigrationDriver.parseStep("0\nW\troster\tzz")==null,"a non-hex value is rejected");
  check(MigrationDriver.parseStep("0\nW\troster\t61\nW\troster\t62")==null,"a duplicate write key is rejected");
  check(MigrationDriver.parseStep("0\nR\tjournal\nR\tjournal")==null,"a duplicate removal is rejected");
  check(MigrationDriver.parseStep("0\nW\troster")==null,"a short write line is rejected");
  check(MigrationDriver.parseStep("0\nR")==null,"a short removal line is rejected");
  check(MigrationDriver.parseStep("0\n")!=null && MigrationDriver.parseStep("0\n").outcome==0,"a trailing newline is tolerated");
  {
   MigrationDriver.ParsedStep parsed=MigrationDriver.parseStep("1\nW\troster\t52\nW\tapplied\t41\nR\tjournal");
   check(parsed!=null && parsed.outcome==1 && "R".equals(parsed.writes.get("roster")) && "A".equals(parsed.writes.get("applied")) && parsed.removals.equals(Arrays.asList("journal")),"a well-formed step parses writes and removals");
  }
  // --- parseProposal strictness ---
  check(MigrationDriver.parseProposal(null)==null,"a null proposal is rejected");
  {
   MigrationDriver.Proposal proposal=MigrationDriver.parseProposal("2\nS\t0\t0\t4a756e65\t1\t0\t0\nS\t1\t1\t5468656f\t3\t2\t1");
   check(proposal!=null && proposal.slotCount==2 && proposal.slots.size()==2,"a well-formed proposal parses");
   check(proposal.slots.get(0).name.equals("June") && proposal.slots.get(0).level==1,"the first slot carries its name and level");
   check(proposal.slots.get(1).name.equals("Theo") && proposal.slots.get(1).templateIndex==1 && proposal.slots.get(1).bossWins==2 && proposal.slots.get(1).repeatWins==1,"the second slot carries template and wins");
  }
  check(MigrationDriver.parseProposal("0")==null,"a zero slot count is rejected");
  check(MigrationDriver.parseProposal("13")==null,"a slot count over twelve is rejected");
  check(MigrationDriver.parseProposal("2\nS\t0\t0\t4a756e65\t1\t0\t0")==null,"a short proposal is rejected");
  check(MigrationDriver.parseProposal("1\nS\t0\t0\t4a756e65\t1\t0\t0\nS\t1\t1\t5468656f\t3\t2\t1")==null,"a long proposal is rejected");
  check(MigrationDriver.parseProposal("2\nS\t1\t1\t5468656f\t3\t2\t1\nS\t0\t0\t4a756e65\t1\t0\t0")==null,"out-of-order slots are rejected");
  check(MigrationDriver.parseProposal("1\nS\t0\t12\t4a756e65\t1\t0\t0")==null,"an out-of-range template is rejected");
  check(MigrationDriver.parseProposal("1\nS\t0\t0\t4a756e65\t0\t0\t0")==null,"a zero level is rejected");
  check(MigrationDriver.parseProposal("1\nS\t0\t0\tzz\t1\t0\t0")==null,"a malformed hex name is rejected");
  check(MigrationDriver.parseProposal("1\nX\t0\t0\t4a756e65\t1\t0\t0")==null,"a non-S line is rejected");
  check(MigrationDriver.parseProposal("1\nS\t0\t0\t4a756e65\t1\t0")==null,"a short slot line is rejected");
  // --- encodeConfirmations: twelve lines, overrides, nulls ---
  {
   String encoded=MigrationDriver.encodeConfirmations(allConfirmed());
   check(encoded.split("\n").length==12 && encoded.startsWith("0\t1\t-1\t\n"),"twelve confirmed lines encode");
   check(MigrationDriver.encodeConfirmations(null).split("\n").length==12,"a null array encodes twelve skipped lines");
   check(MigrationDriver.encodeConfirmations(null).startsWith("0\t0\t-1\t\n"),"null confirmations default to skipped");
   MigrationDriver.Confirmation[] mixed=new MigrationDriver.Confirmation[12];
   for(int i=0;i<12;i++) mixed[i]=new MigrationDriver.Confirmation(false,-1,null);
   mixed[0]=new MigrationDriver.Confirmation(true,3,"Zed");
   mixed[1]=new MigrationDriver.Confirmation(true,-1,"");
   String mixedEncoded=MigrationDriver.encodeConfirmations(mixed);
   check(mixedEncoded.startsWith("0\t1\t3\t5a6564\n1\t1\t-1\t\n"),"template and name overrides encode per slot");
   MigrationDriver.Confirmation[] shortArray=new MigrationDriver.Confirmation[2];
   shortArray[0]=new MigrationDriver.Confirmation(true,-1,null);
   shortArray[1]=new MigrationDriver.Confirmation(true,-1,null);
   check(MigrationDriver.encodeConfirmations(shortArray).split("\n").length==12,"a short array still encodes twelve lines");
  }
  // --- propose delegates and outcome messages cover every code ---
  {
   FakeSteps steps=new FakeSteps();
   steps.proposeResult="1\nS\t0\t0\t4a756e65\t1\t0\t0";
   MigrationDriver.Proposal proposal=MigrationDriver.propose(steps,legacy,legacy,legacy);
   check(proposal!=null && proposal.slotCount==1,"propose parses the bridge result");
   steps.proposeResult=null;
   check(MigrationDriver.propose(steps,legacy,legacy,legacy)==null,"a null bridge result proposes nothing");
  }
  for(int code=0;code<=9;code++) {
   String message=MigrationDriver.outcomeMessage(code);
   check(message!=null && !message.isEmpty(),"every outcome code has a message");
  }
  check(MigrationDriver.outcomeMessage(99).equals("The migration did not complete."),"an unknown code gets the default message");
  // --- Snapshot.read: mask bits and absent keys ---
  {
   FakeStore store=new FakeStore();
   store.data.put(MigrationDriver.KEY_ROSTER,"r");
   store.data.put(MigrationDriver.KEY_APPLIED,"a");
   MigrationDriver.Snapshot snapshot=MigrationDriver.Snapshot.read(store);
   check(snapshot.mask==9 && "r".equals(snapshot.roster) && snapshot.journal==null && snapshot.backup==null && "a".equals(snapshot.applied),"the snapshot masks present keys and nulls absent ones");
  }
  System.out.println("MigrationDriver checks="+checks+" PASS");
 }
}
