package com.ramentime.game.controllers;
import java.util.ArrayList;
/** Host checks for FramePacing (pacing/GPU batch): target math, attach
 * order, report/update rules, re-attach lifecycle, fail-closed behavior.
 * The fake backend records every call; no Android classes are touched. */
public final class FramePacingChecks {
 private static int checks;
 private static void check(boolean ok) { ++checks; if(!ok) throw new AssertionError("frame pacing check "+checks); }
 private static final class Fake implements FramePacing.Backend {
  final ArrayList<String> calls=new ArrayList<>();
  boolean throwOnPriority,throwOnCreate,throwOnReport;
  public void setThreadPriority() { calls.add("priority"); if(throwOnPriority) throw new IllegalStateException("probe"); }
  public void createSession(int tid,long target) { calls.add("create:"+tid+":"+target); if(throwOnCreate) throw new IllegalStateException("probe"); }
  public void updateTarget(long target) { calls.add("target:"+target); }
  public void report(long actual) { calls.add("report:"+actual); if(throwOnReport) throw new IllegalStateException("probe"); }
  public void closeSession() { calls.add("close"); }
 }
 public static void main(String[] args) {
  check(FramePacing.targetNanos(60)==16_666_666L);
  check(FramePacing.targetNanos(30)==33_333_333L);
  check(FramePacing.targetNanos(120)==8_333_333L);
  check(FramePacing.targetNanos(0)==16_666_666L);
  check(FramePacing.targetNanos(-5)==16_666_666L);
  // Report before attach is a no-op.
  Fake f=new Fake(); FramePacing p=new FramePacing(f);
  p.report(5_000_000L,60); check(f.calls.isEmpty());
  p.detach(); check(f.calls.isEmpty());
  // Attach raises priority first, then creates the session at 60 fps.
  p.attach(111,60);
  check(f.calls.size()==2 && f.calls.get(0).equals("priority") && f.calls.get(1).equals("create:111:16666666"));
  // Same-fps reports pass the actual duration through, no retarget.
  p.report(5_000_000L,60); check(f.calls.size()==3 && f.calls.get(2).equals("report:5000000"));
  p.report(4_300_000L,60); check(f.calls.size()==4 && f.calls.get(3).equals("report:4300000"));
  // The thermal 60 -> 30 step retargets once, then stays quiet.
  p.report(5_000_000L,30);
  check(f.calls.size()==6 && f.calls.get(4).equals("target:33333333") && f.calls.get(5).equals("report:5000000"));
  p.report(5_000_000L,30); check(f.calls.size()==7 && f.calls.get(6).equals("report:5000000"));
  // Back to 60 retargets once more.
  p.report(5_000_000L,60);
  check(f.calls.size()==9 && f.calls.get(7).equals("target:16666666") && f.calls.get(8).equals("report:5000000"));
  // Re-attach on a new GL thread id closes the old session first.
  f.calls.clear(); p.attach(222,60);
  check(f.calls.size()==3 && f.calls.get(0).equals("priority") && f.calls.get(1).equals("close") && f.calls.get(2).equals("create:222:16666666"));
  // Detach closes once; later reports and detaches are no-ops.
  f.calls.clear(); p.detach();
  check(f.calls.size()==1 && f.calls.get(0).equals("close"));
  p.report(5_000_000L,60); p.detach(); check(f.calls.size()==1);
  // A throwing priority call never propagates and leaves pacing off.
  Fake bad=new Fake(); bad.throwOnPriority=true; FramePacing q=new FramePacing(bad);
  q.attach(111,60); check(bad.calls.size()==1 && bad.calls.get(0).equals("priority"));
  q.report(5_000_000L,60); check(bad.calls.size()==1);
  // A throwing create leaves pacing off, with no session to close.
  Fake badCreate=new Fake(); badCreate.throwOnCreate=true; FramePacing r=new FramePacing(badCreate);
  r.attach(111,60);
  check(badCreate.calls.size()==2 && badCreate.calls.get(1).equals("create:111:16666666"));
  r.report(5_000_000L,60); check(badCreate.calls.size()==2);
  // A throwing report closes the session, disables pacing, and never propagates.
  Fake badReport=new Fake(); badReport.throwOnReport=true; FramePacing s=new FramePacing(badReport);
  s.attach(111,60); badReport.calls.clear();
  s.report(5_000_000L,60);
  check(badReport.calls.size()==2 && badReport.calls.get(0).equals("report:5000000") && badReport.calls.get(1).equals("close"));
  s.report(5_000_000L,60); check(badReport.calls.size()==2);
  System.out.println(checks+" frame-pacing checks passed");
 }
}
