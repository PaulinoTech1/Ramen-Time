import com.ramentime.game.controllers.ControllerRegistry;
import com.ramentime.game.controllers.DeviceRecord;
import com.ramentime.game.controllers.JoinGate;
import java.util.*;

public final class JoinGateChecks {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 static DeviceRecord rec(int id) {
  DeviceRecord r=new DeviceRecord(id,"Pad"+id,0x54c,0xce6,"desc"+id);
  r.sources=0x501; r.setAxes(new int[]{0,1,11,14});
  return r;
 }
 static ArrayList<DeviceRecord> range(int first,int last) {
  ArrayList<DeviceRecord> list=new ArrayList<>();
  for(int id=first;id<=last;id++) list.add(rec(id));
  return list;
 }
 public static void main(String[] args) {
  JoinGate g=new JoinGate();
  check(g.evaluate(1,null,false)==JoinGate.Verdict.ALLOWED);
  check(g.evaluate(1,null,true)==JoinGate.Verdict.DEFERRED_FIGHT);
  ControllerRegistry r=new ControllerRegistry();
  r.synchronize(range(1,12));
  check(g.evaluate(1,r,false)==JoinGate.Verdict.ALLOWED);
  check(g.evaluate(1,r,true)==JoinGate.Verdict.DEFERRED_FIGHT);
  check(g.evaluate(99,r,false)==JoinGate.Verdict.ALLOWED);
  check(g.evaluate(99,r,true)==JoinGate.Verdict.DEFERRED_FIGHT);
  // C1 seat rule (Boss 2026-11-19): seats only for joined players. A
  // registry-rejected device may still join while seats remain: with
  // 13 detected devices and none joined, the 13th is ALLOWED, not
  // REJECTED_FULL. The registry cap is bookkeeping, not seats.
  r.synchronize(range(1,13));
  check(r.rejected().size()==1 && r.rejectionReason(13)!=null);
  check(r.joinedCount()==0);
  check(g.evaluate(13,r,false)==JoinGate.Verdict.ALLOWED);
  check(g.evaluate(13,r,true)==JoinGate.Verdict.DEFERRED_FIGHT);
  check(g.evaluate(1,r,false)==JoinGate.Verdict.ALLOWED);
  // All 12 seats held: the 13th join is rejected as full, in and out
  // of a fight (REJECTED_FULL still beats DEFERRED_FIGHT). Marking the
  // slots on the registered records is the test's stand-in for
  // Controllers.recordFor, which sets slot from Assignments at sync.
  for(int i=0;i<12;i++) r.recordAt(i).slot=i;
  check(r.joinedCount()==12);
  check(g.evaluate(13,r,false)==JoinGate.Verdict.REJECTED_FULL);
  check(g.evaluate(13,r,true)==JoinGate.Verdict.REJECTED_FULL);
  // 11 seats held: a 13th join is allowed outside a fight and deferred
  // inside one.
  r.recordAt(11).slot=-1;
  check(r.joinedCount()==11);
  check(g.evaluate(13,r,false)==JoinGate.Verdict.ALLOWED);
  check(g.evaluate(13,r,true)==JoinGate.Verdict.DEFERRED_FIGHT);
  // A joined device pushed onto the rejected list still holds its seat
  // (V4b shape): it counts toward joinedCount from the rejected list.
  ControllerRegistry pushed=new ControllerRegistry();
  ArrayList<DeviceRecord> thirteen=range(1,13);
  thirteen.get(12).slot=0;
  pushed.synchronize(thirteen);
  check(pushed.rejected().size()==1 && pushed.rejected().get(0).deviceId==13);
  check(pushed.joinedCount()==1);
  check(g.evaluate(14,pushed,false)==JoinGate.Verdict.ALLOWED);
  r.synchronize(range(1,12));
  check(g.evaluate(13,r,false)==JoinGate.Verdict.ALLOWED);
  // A-E2 race, pinned at the registry contract: a 13th pad evaluated
  // against a STALE 12-device snapshot is ALLOWED, and so is the same
  // evaluate against a snapshot synchronized with 13 UNJOINED devices:
  // under the seat rule the stale snapshot can no longer refuse a
  // legitimate join. Controllers.key() refreshes before evaluate so the
  // verdict always comes from the fresh snapshot, which is what makes
  // the true-full verdict exact.
  ControllerRegistry stale=new ControllerRegistry();
  stale.synchronize(range(1,12));
  check(g.evaluate(13,stale,false)==JoinGate.Verdict.ALLOWED);
  stale.synchronize(range(1,13));
  check(stale.rejected().size()==1 && stale.rejectionReason(13)!=null);
  check(g.evaluate(13,stale,false)==JoinGate.Verdict.ALLOWED);
  g.defer(5,"id-a");
  check(g.pendingCount()==1 && g.isPending(5));
  g.defer(5,"id-b");
  check(g.pendingCount()==1);
  g.defer(3,"id-c"); g.defer(7,"id-d");
  Map<Integer,String> drained=g.drain();
  check(drained.size()==3 && drained.get(5).equals("id-b"));
  check(new ArrayList<>(drained.keySet()).equals(Arrays.asList(5,3,7)));
  check(g.pendingCount()==0 && !g.isPending(5));
  check(g.drain().isEmpty());
  System.out.println(checks+" join gate checks passed");
 }
}
