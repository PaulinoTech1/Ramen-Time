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
  r.synchronize(range(1,13));
  check(r.rejected().size()==1 && r.rejectionReason(13)!=null);
  check(g.evaluate(13,r,false)==JoinGate.Verdict.REJECTED_FULL);
  check(g.evaluate(13,r,true)==JoinGate.Verdict.REJECTED_FULL);
  check(g.evaluate(1,r,false)==JoinGate.Verdict.ALLOWED);
  r.synchronize(range(1,12));
  check(g.evaluate(13,r,false)==JoinGate.Verdict.ALLOWED);
  // A-E2 race, pinned at the registry contract: a 13th pad evaluated
  // against a STALE 12-device snapshot is ALLOWED (the race), while the
  // same evaluate against a snapshot synchronized with 13 devices is
  // REJECTED_FULL. Controllers.key() refreshes before evaluate so the
  // verdict always comes from the fresh snapshot.
  ControllerRegistry stale=new ControllerRegistry();
  stale.synchronize(range(1,12));
  check(g.evaluate(13,stale,false)==JoinGate.Verdict.ALLOWED);
  stale.synchronize(range(1,13));
  check(stale.rejected().size()==1 && stale.rejectionReason(13)!=null);
  check(g.evaluate(13,stale,false)==JoinGate.Verdict.REJECTED_FULL);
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
