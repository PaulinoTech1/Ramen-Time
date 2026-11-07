import com.ramentime.game.controllers.TriggerReport;
public class TriggerReportTest {
 static void check(boolean pass) { if(!pass) throw new AssertionError(); }
 public static void main(String[] args) {
  byte[] l=TriggerReport.create(true,false,true), r=TriggerReport.create(false,true,true), off=TriggerReport.create(true,true,false);
  check(l.length==48 && l[0]==2 && l[1]==8 && l[22]==1 && l[23]==0x60 && l[24]==0x30);
  check(r[1]==4 && r[11]==1 && r[12]==0x60 && r[13]==0x30);
  for(int i=2;i<48;i++) { check(l[i]==((i==22)?1:(i==23)?0x60:(i==24)?0x30:0)); check(r[i]==((i==11)?1:(i==12)?0x60:(i==13)?0x30:0)); check(off[i]==0); }
  check(off[0]==2 && off[1]==12);
  System.out.println("Trigger reports: size, flags, isolated offsets, reserved bytes, reset PASS");
 }
}
