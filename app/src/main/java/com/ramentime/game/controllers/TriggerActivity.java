package com.ramentime.game.controllers;

import android.app.*;
import android.os.*;
import android.content.*;
import android.hardware.usb.*;
import android.widget.*;
import java.util.*;
import java.util.concurrent.*;

/** Isolated manual experiment: forced USB HID claim only as a fallback, no background game integration. */
public final class TriggerActivity extends Activity {
 private UsbManager usb;
 private TextView status;
 private Spinner devices;
 private final ArrayList<UsbDevice> candidates=new ArrayList<>();
 private final ScheduledExecutorService worker=Executors.newSingleThreadScheduledExecutor();
 private UsbDeviceConnection active;
 private UsbInterface hid;
 private UsbEndpoint output;
 private boolean claimed;
 private ScheduledFuture<?> reset;
 private void message(String s) { android.util.Log.i("RamenTrigger",s); runOnUiThread(()->status.setText(s)); }
 private void runOnWorker(Runnable r) {
  if(worker.isShutdown()) return;
  try { worker.execute(r); } catch(RejectedExecutionException ignored) { /* Shutting down. */ }
 }
 @Override public void onCreate(Bundle saved) {
  super.onCreate(saved); usb=getSystemService(UsbManager.class);
  LinearLayout layout=new LinearLayout(this); layout.setOrientation(LinearLayout.VERTICAL); layout.setPadding(24,30,24,20);
  setContentView(layout);
  TextView title=new TextView(this); title.setText("RAMEN TIME - EXPERIMENTAL L2/R2\nUSB device selection is separate from player assignment.\nLow resistance for 1.5 seconds, then reset. Firmware compatibility is unverified.\nIf the app or reset fails, unplug/reconnect the controller to clear resistance. If needed, the USB HID interface is taken over (Bluetooth input is unaffected)."); layout.addView(title);
  devices=new Spinner(this); layout.addView(devices);
  status=new TextView(this); layout.addView(status);
  add(layout,"REFRESH USB DEVICES",this::refresh);
  add(layout,"AUTHORIZE SELECTED USB CONTROLLER",()->{
   if(usb==null) { message("USB service unavailable"); return; }
   UsbDevice d=selected(); if(d==null) return;
   Intent intent=new Intent(getPackageName()+".TRIGGER_USB_PERMISSION").setPackage(getPackageName());
   usb.requestPermission(d,PendingIntent.getBroadcast(this,d.getDeviceId(),intent,PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT));
   message("Approve Android USB access, then press an L2/R2 test. No effect starts on authorization.");
  });
  add(layout,"TEST L2 - 1.5 SECONDS",()->test(true,false));
  add(layout,"TEST R2 - 1.5 SECONDS",()->test(false,true));
  add(layout,"RESET BOTH TRIGGERS",()->{ UsbDevice d=selected(); runOnWorker(()->{ stop(); if(usb!=null && d!=null && usb.hasPermission(d)) try { hid=findHid(d); if(hid==null) return; active=usb.openDevice(d); if(active!=null) message("Explicit reset returned "+stop()+"/48"); } catch(RuntimeException e) { stop(); message("Reset failed; reconnect controller"); } }); });
  add(layout,"BACK TO CONTROLLER DIAGNOSTICS",this::finish);
  refresh();
 }
 private void add(LinearLayout layout,String label,Runnable r) { Button b=new Button(this); b.setText(label); b.setOnClickListener(v->r.run()); layout.addView(b); }
 private void refresh() {
  candidates.clear();
  if(usb==null) {
   devices.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,new ArrayList<>()));
   message("USB service unavailable.");
   return;
  }
  for(UsbDevice d:usb.getDeviceList().values()) if(d.getVendorId()==0x054c && d.getProductId()==0x0ce6) candidates.add(d);
  candidates.sort(Comparator.comparing(UsbDevice::getDeviceName));
  ArrayList<String> names=new ArrayList<>();
  for(UsbDevice d:candidates) names.add(d.getDeviceName()+" 054c:0ce6 revision "+d.getVersion());
  devices.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,names));
  message(candidates.size()+" supported USB identities found. Select and authorize one controller. Physical effect remains UNVERIFIED.");
 }
 private UsbDevice selected() { int i=devices.getSelectedItemPosition(); return i>=0 && i<candidates.size()?candidates.get(i):null; }
 private UsbInterface findHid(UsbDevice d) { for(int i=0;i<d.getInterfaceCount();i++) if(d.getInterface(i).getInterfaceClass()==UsbConstants.USB_CLASS_HID) return d.getInterface(i); return null; }
 private void test(boolean left,boolean right) {
  if(usb==null) { message("USB service unavailable"); return; }
  UsbDevice d=selected(); if(d==null) { message("No supported USB controller selected"); return; }
  if(!usb.hasPermission(d)) { message("Android USB authorization required. Press AUTHORIZE first."); return; }
  runOnWorker(()->{
   stop();
   try {
    hid=findHid(d); if(hid==null) { message("BLOCKED: no HID interface"); return; }
    active=usb.openDevice(d); if(active==null) { message("BLOCKED: USB open failed"); return; }
    // HID SET_REPORT(Output report 2), interface recipient, 250ms bounded I/O.
    // Try without claiming first; the forced claim below is the fallback.
    int n=send(TriggerReport.create(left,right,true));
    if(n!=48) {
     claimed=active.claimInterface(hid,false);
     // Bluetooth-first fallback (2026-12-07 Pixel test): with the pad paired over
     // Bluetooth, gameplay input arrives on the Bluetooth HID device and the USB
     // HID interface only carries charge/audio, yet the kernel HID driver still
     // holds it, so the non-forced claim is denied. Detach the kernel driver from
     // the USB interface only (releaseInterface reattaches it; unplug also clears).
     boolean forced=false;
     if(!claimed) { claimed=active.claimInterface(hid,true); forced=claimed; }
     if(!claimed) { message("BLOCKED: SET_REPORT returned "+n+"/48; HID claim denied even when forced. Input driver not detached."); stop(); return; }
     if(forced) android.util.Log.i("RamenTrigger","USB HID interface claimed with force (kernel driver detached from USB only)");
     for(int i=0;i<hid.getEndpointCount();i++) {
      UsbEndpoint ep=hid.getEndpoint(i);
      if(ep.getDirection()==UsbConstants.USB_DIR_OUT && ep.getType()==UsbConstants.USB_ENDPOINT_XFER_INT) { output=ep; break; }
     }
     if(output==null) { message("BLOCKED: no interrupt OUT endpoint. Input driver not detached."); stop(); return; }
     n=send(TriggerReport.create(left,right,true));
     if(n!=48) { message("BLOCKED: interrupt OUT returned "+n+"/48. Input driver not detached."); stop(); return; }
    }
    message("USB "+d.getDeviceName()+": "+(left?"L2":"R2")+" report accepted. Gently press trigger now. Physical resistance UNVERIFIED.");
    reset=worker.schedule(()->{
     int result=stop(); message("Reset returned "+result+"/48. "+(result==48?"Report accepted; confirm trigger feels normal.":"Reset unconfirmed: unplug/reconnect controller."));
    },1500,TimeUnit.MILLISECONDS);
   } catch(RuntimeException e) { stop(); message("FAILED: "+e.getClass().getSimpleName()+". Reconnect controller if resistance remains."); }
  });
 }
 private int send(byte[] report) { if(output!=null) return active.bulkTransfer(output,report,report.length,250); return active.controlTransfer(0x21,0x09,0x0202,hid.getId(),report,report.length,250); }
 private int stop() {
  if(reset!=null) { reset.cancel(false); reset=null; }
  int n=-1;
  if(active!=null) {
   UsbDeviceConnection conn=active; UsbInterface iface=hid; boolean wasClaimed=claimed;
   try { n=send(TriggerReport.create(true,true,false)); } catch(RuntimeException ignored) { /* Visible caller reports reset result. */ }
   finally {
    try { if(wasClaimed && iface!=null) conn.releaseInterface(iface); }
    finally { conn.close(); active=null; hid=null; output=null; claimed=false; }
   }
  }
  return n;
 }
 @Override protected void onPause() { runOnWorker(()->{ int n=stop(); if(n>=0) message("Paused: trigger reset returned "+n+"/48"); }); super.onPause(); }
 @Override protected void onDestroy() { runOnWorker(this::stop); worker.shutdown(); super.onDestroy(); }
}
