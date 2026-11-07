import com.ramentime.game.controllers.FrameTiming;
public final class FrameTimingTest {
 static void check(boolean v) { if(!v) throw new AssertionError(); }
 public static void main(String[] args) {
  FrameTiming t=new FrameTiming();
  for(int i=0;i<599;i++) check(!t.record(10000000,2000000));
  check(t.record(1000000000,20000000));
  check(t.intervalPercentile(.5)==10 && t.intervalPercentile(.95)==10 && t.intervalPercentile(1)==1000);
  check(t.submissionPercentile(.99)==2 && t.submissionPercentile(1)==20);
  check(t.summary().contains("n=600")); t.reset(); check(!t.record(12000000,1000000)); check(t.intervalPercentile(.5)==12);
  boolean rejected=false; try { t.record(0,0); } catch(IllegalArgumentException expected) { rejected=true; } check(rejected);
  System.out.println("Timing percentile/window/reset/retained-stall validation PASS");
 }
}
