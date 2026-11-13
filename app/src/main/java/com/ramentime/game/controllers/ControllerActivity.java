package com.ramentime.game.controllers;

import android.app.*;
import android.os.*;
import android.content.*;
import android.hardware.usb.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Controller lobby and diagnostics; native arena is a separate Activity. */
public final class ControllerActivity extends Activity {
 private Controllers controllers;
 private LinearLayout root;
 private LinearLayout diagnostics;
 private TextView heading,inventory;
 private final TextView[] rows=new TextView[4];
 private final Handler handler=new Handler(Looper.getMainLooper());
 private boolean pending=false,session=false;
 private final Runnable render=()->{ pending=false; refresh(); };
 private void schedule() { if(!pending) { pending=true; handler.postDelayed(render,100); } }
 @Override public void onCreate(Bundle state) {
  super.onCreate(state);
  controllers=new Controllers(this,this::schedule);
  if(state!=null) {
   session=state.getBoolean("session");
   String[] identities=state.getStringArray("identities");
   int[] ids=state.getIntArray("devices");
   if(identities!=null && ids!=null && identities.length==Assignments.LIMIT && ids.length==Assignments.LIMIT) for(int p=0;p<Assignments.LIMIT;p++) {
    controllers.assignments.identities[p]=identities[p];
    InputDevice d=InputDevice.getDevice(ids[p]);
    controllers.assignments.devices[p]=d!=null && Controllers.identity(d).equals(identities[p])?ids[p]:-1;
   }
   ArrayList<String> ambiguous=state.getStringArrayList("ambiguous");
   if(ambiguous!=null) controllers.ambiguous.addAll(ambiguous);
  }
  ScrollView scroll=new ScrollView(this); root=new LinearLayout(this); root.setOrientation(LinearLayout.VERTICAL); root.setPadding(20,20,20,20); scroll.addView(root); setContentView(scroll);
  root.setBackgroundColor(0xff191b22);
  TextView gameTitle=text("Ramen Time"); gameTitle.setTextSize(32); gameTitle.setTextColor(0xffffd27d); gameTitle.setTypeface(android.graphics.Typeface.create("sans-serif-medium",0));
  heading=text("Gather your party");
  button("Continue game",this::startArena);
  button("New game",()->startArena(true));
  button("Controller settings",()->diagnostics.setVisibility(diagnostics.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE));
  LinearLayout menu=root;
  diagnostics=new LinearLayout(this); diagnostics.setOrientation(LinearLayout.VERTICAL); diagnostics.setVisibility(View.GONE); menu.addView(diagnostics); root=diagnostics;
  button("EXPERIMENTAL L2/R2 TRIGGER TEST",()->startActivity(new Intent(this,TriggerActivity.class)));
  inventory=text("");
  text("Native arena: movement, renewable eggs and target practice.\nStandard vibration supported when available. Adaptive triggers remain experimental.");
  CheckBox global=new CheckBox(this); global.setText("Rumble enabled globally"); global.setChecked(controllers.feedback.globallyEnabled); root.addView(global);
  global.setOnCheckedChangeListener((b,on)->{ controllers.feedback.globallyEnabled=on; if(!on) controllers.feedback.stopAll(); });
  text("Global vibration intensity"); slider(Math.round(controllers.feedback.global*100),n->{ controllers.feedback.global=n/100f; controllers.feedback.stopAll(); });
  CheckBox reduced=new CheckBox(this); reduced.setText("Reduced intensity (fixed-amplitude devices cannot scale intensity)"); reduced.setChecked(controllers.feedback.reduced); root.addView(reduced); reduced.setOnCheckedChangeListener((b,on)->{ controllers.feedback.reduced=on; controllers.feedback.stopAll(); });
  text("Stick dead zone"); slider(Math.round(controllers.deadZone*100),n->{ controllers.deadZone=Math.min(.9f,n/100f); });
  for(int i=0;i<4;i++) {
   final int p=i; rows[i]=text("PLAYER "+(i+1)+": Waiting...");
   button("P"+(i+1)+" TEST VIBRATION",()->{ controllers.feedback.play(p,Feedback.Event.EggThrow); schedule(); });
   button("P"+(i+1)+" STOP",()->controllers.feedback.stop(p));
   CheckBox enabled=new CheckBox(this); enabled.setText("P"+(i+1)+" rumble enabled"); enabled.setChecked(controllers.feedback.enabled[p]); root.addView(enabled); enabled.setOnCheckedChangeListener((b,on)->{ controllers.feedback.enabled[p]=on; controllers.feedback.stop(p); });
   slider(Math.round(controllers.feedback.intensity[p]*100),n->{ controllers.feedback.intensity[p]=n/100f; controllers.feedback.stop(p); });
   button("P"+(i+1)+" RECLAIM: then press X on matching controller",()->{ controllers.reclaim=p; controllers.notice="Awaiting explicit reclaim for P"+(p+1); schedule(); });
   button("P"+(i+1)+" RELEASE SLOT",()->new AlertDialog.Builder(this).setMessage("Release reserved player identity?").setPositiveButton("Release",(d,w)->{ controllers.feedback.stop(p); controllers.assignments.release(p); controllers.latest[p]="Waiting..."; schedule(); }).setNegativeButton("Cancel",null).show());
  }
  button("REMAP BUTTON ACTION",()->{
   String[] actions=MappingProfile.ACTIONS.clone();
   new AlertDialog.Builder(this).setItems(actions,(d,w)->{ controllers.binding=actions[w]; controllers.notice="Press desired controller button for "+actions[w]; schedule(); }).show();
  });
  button("STOP ALL FEEDBACK",()->controllers.feedback.stopAll());
  root=menu;
  refresh();
 }
 private void startArena() { startArena(false); }
 private void startArena(boolean newGame) {
  Intent intent=new Intent(this,GameActivity.class);
  intent.putExtra("gfxProbe",getIntent().getBooleanExtra("gfxProbe",false));
  intent.putExtra("gfxProbeScene",getIntent().getIntExtra("gfxProbeScene",0));
  intent.putExtra("gfxMode",getIntent().getIntExtra("gfxMode",0));
  intent.putExtra("newGame",newGame); intent.putExtra("campaign",newGame || getSharedPreferences("market-campaign",MODE_PRIVATE).contains("opening"));
  intent.putExtra("identities",controllers.assignments.identities.clone());
  intent.putExtra("devices",controllers.assignments.devices.clone());
  intent.putStringArrayListExtra("ambiguous",new ArrayList<>(controllers.ambiguous));
  intent.putExtra("deadZone",controllers.deadZone);
  intent.putExtra("global",controllers.feedback.global);
  intent.putExtra("globalEnabled",controllers.feedback.globallyEnabled);
  intent.putExtra("reduced",controllers.feedback.reduced);
  intent.putExtra("enabled",controllers.feedback.enabled.clone());
  intent.putExtra("intensity",controllers.feedback.intensity.clone());
  startActivityForResult(intent,701);
 }
 private TextView text(String value) { TextView t=new TextView(this); t.setText(value); t.setTextColor(0xfffff5df); t.setTextSize(16); t.setLineSpacing(6,1.05f); t.setPadding(0,12,0,12); root.addView(t); return t; }
 private void button(String value,Runnable action) { Button b=new Button(this); b.setText(value); b.setAllCaps(false); b.setTextSize(20); b.setTypeface(android.graphics.Typeface.DEFAULT_BOLD); b.setTextColor(0xfffff5df); b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(value.equals("Continue game")?0xff2e6b50:0xff33485f)); b.setMinimumHeight(Math.round(56*getResources().getDisplayMetrics().density)); b.setFocusable(false); b.setOnClickListener(v->action.run()); root.addView(b); }
 private void slider(int initial,java.util.function.IntConsumer change) { SeekBar s=new SeekBar(this); s.setMax(100); s.setProgress(initial); root.addView(s); s.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { public void onProgressChanged(SeekBar b,int n,boolean user){ if(user) change.accept(n); } public void onStartTrackingTouch(SeekBar b){} public void onStopTrackingTouch(SeekBar b){} }); }
 private void refresh() {
  if(controllers==null || heading==null) return;
  StringBuilder slots=new StringBuilder();
  for(int p=0;p<Assignments.LIMIT;p++) slots.append("\nPLAYER ").append(p+1).append(": ").append(controllers.assignments.identities[p]==null?"Waiting...":controllers.assignments.devices[p]<0?"Disconnected (reserved)":"Joined");
  heading.setText("Gather your party\nX: join  ·  Options: continue\n"+slots.toString().replace("PLAYER ","Player ").replace("Waiting...","Press X to join").replace("Joined","Ready").replace("Disconnected (reserved)","Reconnect your controller"));
  UsbManager usb=getSystemService(UsbManager.class);
  StringBuilder list=new StringBuilder("Detected gamepads: "+controllers.connected.size()+" (registered: "+controllers.registry.size()+"/"+ControllerRegistry.CAPACITY+", maximum assigned: "+Assignments.LIMIT+")\n");
  for(InputDevice d:controllers.connected.values()) {
   list.append("id=").append(d.getId()).append(" ").append(d.getName()).append(" VID/PID=").append(d.getVendorId()).append("/").append(d.getProductId());
   DeviceRecord record=controllers.registry.findByDeviceId(d.getId());
   if(record==null) { String reason=controllers.registry.rejectionReason(d.getId()); list.append(reason==null?" (unregistered)":" (unregistered: "+reason+")"); }
   else if(record.ambiguous) list.append(" (ambiguous identity)");
   list.append("\n");
  }
  list.append("USB device count: ").append(usb.getDeviceList().size()).append("; VID/PID correlation alone does not prove transport.\nMappings (global): ").append(controllers.globalProfile()).append("\nRight stick Z/RZ or RX/RY, triggers LTRIGGER/RTRIGGER or BRAKE/GAS: inspect reported ranges below; defaults UNVERIFIED. D-pad: HAT_X/Y and/or key events.");
  inventory.setText(list);
  for(int p=0;p<4;p++) {
   if(rows[p]==null) continue;
   int id=controllers.assignments.devices[p]; InputDevice d=id>=0?InputDevice.getDevice(id):null;
   StringBuilder s=new StringBuilder("PLAYER "+(p+1)+"\n");
   if(d==null) s.append(controllers.assignments.identities[p]==null?"Waiting...":"DISCONNECTED — identity reserved; controls disabled");
   else {
    boolean usbCandidate=false; for(UsbDevice u:usb.getDeviceList().values()) if(u.getVendorId()==d.getVendorId() && u.getProductId()==d.getProductId()) usbCandidate=true;
    s.append("Controller: ").append(d.getName()).append("\nConnection: ").append(usbCandidate?"USB candidate (VID/PID matched; verify cable)":"UNVERIFIED").append("\nDevice ID: ").append(id).append(" Descriptor: ").append(d.getDescriptor()).append("\nVID/PID: ").append(d.getVendorId()).append("/").append(d.getProductId()).append(" Sources: 0x").append(Integer.toHexString(d.getSources()));
    s.append("\nInput: ").append(controllers.latest[p]).append("\nRumble: ").append(controllers.feedback.supportsRumble(p)?"API CAPABILITY PRESENT; physical output UNVERIFIED":"UNSUPPORTED via standard API").append("\n").append(controllers.feedback.result[p]);
    s.append("\nAxes (normalized): ").append(controllers.axes.getOrDefault(id,Collections.emptyMap()));
    s.append("\nRanges: "); for(InputDevice.MotionRange r:d.getMotionRanges()) s.append(MotionEvent.axisToString(r.getAxis())).append("[").append(r.getMin()).append(",").append(r.getMax()).append(" flat=").append(r.getFlat()).append("] ");
   }
   rows[p].setText(s);
  }
 }
 @Override public boolean dispatchKeyEvent(KeyEvent e) {
  if(controllers!=null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Pause") && controllers.assignments.slot(e.getDeviceId())>=0) { startArena(); return true; }
  return controllers.key(e) || super.dispatchKeyEvent(e);
 }
 @Override public boolean dispatchGenericMotionEvent(MotionEvent e) { return controllers.motion(e) || super.dispatchGenericMotionEvent(e); }
 @Override protected void onSaveInstanceState(Bundle out) {
  super.onSaveInstanceState(out);
  out.putStringArray("identities",controllers.assignments.identities.clone());
  out.putIntArray("devices",controllers.assignments.devices.clone());
  out.putStringArrayList("ambiguous",new ArrayList<>(controllers.ambiguous));
  out.putBoolean("session",session);
 }
 @Override protected void onActivityResult(int request,int result,Intent data) {
  super.onActivityResult(request,result,data);
  if(request!=701 || result!=RESULT_OK || data==null) return;
  String[] identities=data.getStringArrayExtra("identities"); int[] ids=data.getIntArrayExtra("devices");
  if(identities==null || ids==null || identities.length!=Assignments.LIMIT || ids.length!=Assignments.LIMIT) return;
  for(int p=0;p<Assignments.LIMIT;p++) { controllers.assignments.identities[p]=identities[p]; InputDevice d=ids[p]>=0?InputDevice.getDevice(ids[p]):null; controllers.assignments.devices[p]=d!=null && Controllers.identity(d).equals(identities[p])?ids[p]:-1; }
  ArrayList<String> ambiguous=data.getStringArrayListExtra("ambiguous"); if(ambiguous!=null) controllers.ambiguous.addAll(ambiguous); controllers.clearInput();
 }
 @Override protected void onResume() { super.onResume(); controllers.start(); }
 @Override protected void onPause() { controllers.close(); handler.removeCallbacks(render); pending=false; super.onPause(); }
 @Override public void onWindowFocusChanged(boolean focus) { super.onWindowFocusChanged(focus); if(!focus && controllers!=null) { controllers.feedback.stopAll(); controllers.clearInput(); } }
 @Override protected void onDestroy() { handler.removeCallbacksAndMessages(null); super.onDestroy(); }
}
