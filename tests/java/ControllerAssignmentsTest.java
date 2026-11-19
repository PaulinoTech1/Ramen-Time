import com.ramentime.game.controllers.Assignments;
public final class ControllerAssignmentsTest {
 static int checks;
 static void check(boolean pass) { checks++; if(!pass) throw new AssertionError("check "+checks); }
 public static void main(String[] args) {
  check(Assignments.LIMIT==12);
  Assignments a=new Assignments();
  for(int p=0;p<12;p++) check(a.join(100+p,"unique"+p,true)==p);
  check(a.join(112,"extra",true)==-1);
  check(a.join(100,"unique0",true)==0);
  a.disconnect(101); check(a.devices[0]==100 && a.devices[1]==-1 && a.devices[2]==102 && a.devices[11]==111);
  check(a.join(112,"extra",true)==-1);
  check(a.join(201,"unique1",true)==1);
  a.disconnect(201); check(!a.reclaim(1,202,"wrong"));
  check(a.reclaim(1,202,"unique1"));
  a.disconnect(100); check(!a.reclaim(0,202,"unique0"));
  a.release(0); check(a.join(300,"new",true)==0);
  check(a.join(301,"last",true)==-1);
  a.release(11); check(a.join(301,"last",true)==11);
  // G-068: releaseReserved frees reserved slots only, never connected ones.
  Assignments c=new Assignments();
  check(c.join(1,"a",true)==0); check(c.join(2,"b",true)==1); check(c.join(3,"c",true)==2);
  c.disconnect(2); // slot 1 reserved (identity kept, no device)
  check(c.identities[1]!=null && c.devices[1]==-1);
  check(c.releaseReserved()==1);
  check(c.identities[1]==null && c.devices[1]==-1);
  check(c.identities[0].equals("a") && c.devices[0]==1 && c.identities[2].equals("c") && c.devices[2]==3);
  check(c.releaseReserved()==0); // idempotent: nothing reserved anymore
  check(c.join(4,"d",true)==1); // the freed slot is reusable
  check(c.releaseReserved()==0); // no reserved slot after a fresh join
  Assignments d=new Assignments();
  check(d.releaseReserved()==0); // empty assignments: nothing to release
  Assignments b=new Assignments();
  check(b.join(1,"same",false)==0); check(b.join(2,"same",false)==1);
  b.disconnect(1); check(b.join(3,"same",false)==2);
  b.disconnect(3); check(b.reclaim(0,4,"same")); check(b.devices[1]==2);
  System.out.println(checks+" assignment checks passed");
 }
}
