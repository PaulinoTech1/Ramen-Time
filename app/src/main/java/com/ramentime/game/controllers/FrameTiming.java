package com.ramentime.game.controllers;
import java.util.Arrays;
import java.util.Locale;
/** Bounded callback/submission timing window. Not GPU completion or display-present timing. */
public final class FrameTiming {
 private final long[] intervals=new long[600],submissions=new long[600];
 // Java work before and after the native frame call, for the frame about to be recorded. Unsampled unless recordJava is called.
 private final long[] javaPre=new long[600],javaPost=new long[600];
 private int count,javaCount;
 public boolean record(long interval,long submission) {
  if(interval<=0 || submission<0) throw new IllegalArgumentException("Invalid timing");
  if(count==intervals.length) return false;
  intervals[count]=interval; submissions[count]=submission; return ++count==intervals.length;
 }
 public void reset() { count=0; javaCount=0; }
 /** Call before record() for the same frame. Nanoseconds. */
 public void recordJava(long pre,long post) {
  if(pre<0 || post<0) throw new IllegalArgumentException("Invalid timing");
  if(javaCount<javaPre.length) { javaPre[javaCount]=pre; javaPost[javaCount]=post; javaCount++; }
 }
 private static String span(String name,long[] values,int n) {
  if(n==0) return name+" unsampled";
  long[] sorted=Arrays.copyOf(values,n); Arrays.sort(sorted);
  return String.format(Locale.ROOT,"%s p50=%.3f p95=%.3f max=%.3f",name,sorted[Math.max(0,(int)Math.ceil(.5*n)-1)]/1e6,sorted[Math.max(0,(int)Math.ceil(.95*n)-1)]/1e6,sorted[n-1]/1e6);
 }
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
  return String.format(Locale.ROOT,"n=%d callbackHz=%.2f callback_ms p50=%.3f p95=%.3f p99=%.3f max=%.3f JNI_submission_ms p50=%.3f p95=%.3f p99=%.3f",count,1e9/(total/count),intervalPercentile(.5),intervalPercentile(.95),intervalPercentile(.99),intervalPercentile(1),submissionPercentile(.5),submissionPercentile(.95),submissionPercentile(.99))+" "+span("java_pre_ms",javaPre,javaCount)+" "+span("java_post_ms",javaPost,javaCount);
 }
}
