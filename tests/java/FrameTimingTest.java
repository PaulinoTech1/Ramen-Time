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
  // Java-side spans around the native frame call (live-gameplay measurement).
  FrameTiming j=new FrameTiming();
  for(int i=0;i<600;i++) j.record(16000000,3000000);
  check(j.summary().contains("java_pre_ms unsampled java_post_ms unsampled")); // never a measured zero
  j.reset();
  for(int i=0;i<599;i++) { j.recordJava(1000000,2000000); j.record(16000000,3000000); }
  j.recordJava(5000000,7000000); check(j.record(16000000,3000000));
  check(j.summary().contains("java_pre_ms p50=1.000 p95=1.000 max=5.000 java_post_ms p50=2.000 p95=2.000 max=7.000"));
  j.reset(); j.record(16000000,3000000); check(j.summary().contains("java_pre_ms unsampled")); // reset clears the Java spans too
  boolean negative=false; try { j.recordJava(-1,0); } catch(IllegalArgumentException expected) { negative=true; } check(negative);
  System.out.println("Timing percentile/window/reset/retained-stall validation PASS");
 }
}
