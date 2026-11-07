package com.ramentime.game.controllers;
import java.util.Arrays;
import java.util.Locale;
/** Bounded callback/submission timing window. Not GPU completion or display-present timing. */
public final class FrameTiming {
 private final long[] intervals=new long[600],submissions=new long[600];
 private int count;
 public boolean record(long interval,long submission) {
  if(interval<=0 || submission<0) throw new IllegalArgumentException("Invalid timing");
  if(count==intervals.length) return false;
  intervals[count]=interval; submissions[count]=submission; return ++count==intervals.length;
 }
 public void reset() { count=0; }
 public double intervalPercentile(double fraction) { return percentile(intervals,fraction); }
 public double submissionPercentile(double fraction) { return percentile(submissions,fraction); }
 private double percentile(long[] values,double fraction) {
  if(count==0 || !(fraction>0 && fraction<=1)) throw new IllegalArgumentException("Empty/invalid percentile");
  long[] sorted=Arrays.copyOf(values,count); Arrays.sort(sorted);
  return sorted[Math.max(0,(int)Math.ceil(fraction*count)-1)]/1e6;
 }
 public String summary() {
  if(count==0) return "Empty timing window";
  double total=0; for(int i=0;i<count;i++) total+=intervals[i];
  return String.format(Locale.ROOT,"n=%d callbackHz=%.2f callback_ms p50=%.3f p95=%.3f p99=%.3f max=%.3f JNI_submission_ms p50=%.3f p95=%.3f p99=%.3f",count,1e9/(total/count),intervalPercentile(.5),intervalPercentile(.95),intervalPercentile(.99),intervalPercentile(1),submissionPercentile(.5),submissionPercentile(.95),submissionPercentile(.99));
 }
}
