package com.ramentime.game.controllers;

import android.app.*;
import android.content.*;
import android.hardware.input.InputManager;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Hosting UI for the Stage D CalibrationWizard (the follow-up the
 * Phase E design left open; the wizard runs outside GameActivity per
 * the Stage A audit). No game state, no JNI, no save record is touched:
 * profiles live in the "controllers" prefs, one v2 key per device, the
 * same contract as the binding flow. The wizard measures one connected
 * controller at a time; its working profile is a copy, and nothing is
 * persisted until Save on the summary screen. Cancel, discard, and
 * disconnect all throw the working copy away, exactly like
 * CalibrationWizard.cancel().
 *
 * Input discipline: only the selected device drives the wizard. Motion
 * events feed RAW axis values, never the normalized map: the wizard
 * measures rest neutrals itself, and ControllerMapper would apply the
 * very neutrals and dead zones being measured. During the BUTTONS step
 * every key from the selected device is a binding candidate; on other
 * steps the starting profile's Confirm advances and Dodge cancels, so
 * the wizard works from the controller alone. Touch buttons always
 * work. Rotation does not recreate this Activity (configChanges in the
 * manifest): wizard samples are transient and non-parcelable, and a
 * mid-wizard restart would silently discard progress. If the process
 * dies, the wizard restarts at the picker and nothing was persisted.
 * Voice: the wizard speaks no text (C4 boundary: lobby-adjacent text
 * stays unspoken). Inversion flags are preserved from the starting
 * profile; there is no invert UI (no product decision on it). */
public final class CalibrationActivity extends Activity implements InputManager.InputDeviceListener {
 private ProfileStore profiles;
 private SharedPreferences prefs;
 private InputManager input;
 private final Handler handler=new Handler(Looper.getMainLooper());
 private boolean readoutPending=false;
 private final Runnable readoutRun=()->{ readoutPending=false; refreshReadout(); };
 private LinearLayout pickerLayout,wizardLayout,summaryLayout;
 private LinearLayout pickerList;
 private TextView pickerNotice,stepTitle,instruction,readout,statusText,summaryText;
 private ProgressBar meterL,meterR;
 private TextView meterLText,meterRText;
 private Button nextButton,skipButton;
 private int targetId=-1;
 private String targetIdentity,targetName;
 private CalibrationWizard wizard;
 private MappingProfile startProfile;
 private int confirmKey,dodgeKey;
 private Map<Integer,Float> latestRaw=new HashMap<>();
 private final int[] samplesPerStep=new int[CalibrationWizard.Step.values().length];
 private String notice="";
 // Accessibility depth 6: calibration reads UI Scale and high contrast
 // from the same display prefs the pause settings write, like the lobby
 // (depth 5). Before this it was the one player-facing screen with
 // fixed 28/16/20sp glass fills, and button focus read by fill alone.
 private int calibrationUiScale=1;
 private boolean calibrationHighContrast=false;
 private float calibrationSp(float base) { return base*PromptLabels.uiScaleFactor(calibrationUiScale); }
 @Override public void onCreate(Bundle saved) {
  super.onCreate(saved);
  input=getSystemService(InputManager.class);
  prefs=getSharedPreferences("controllers",MODE_PRIVATE);
  android.content.SharedPreferences display=getSharedPreferences("display",MODE_PRIVATE);
  calibrationUiScale=Math.max(0,Math.min(2,display.getInt("uiScale",1)));
  calibrationHighContrast=display.getBoolean("highContrastUi",false);
  profiles=new ProfileStore(Controllers.DEFAULT_KEYS);
  profiles.loadFrom(prefs.getAll());
  ScrollView scroll=new ScrollView(this);
  LinearLayout root=new LinearLayout(this); root.setOrientation(LinearLayout.VERTICAL); root.setPadding(20,20,20,20);
  root.setBackgroundColor(calibrationHighContrast?GlassTextStylePolicy.PANEL_HIGH_CONTRAST_ARGB:0xff191b22); scroll.addView(root); setContentView(scroll);
  TextView title=new TextView(this); title.setText("Calibrate controller"); title.setTextSize(calibrationSp(28)); title.setTextColor(0xffffd27d); title.setTypeface(android.graphics.Typeface.create("sans-serif-medium",android.graphics.Typeface.NORMAL)); root.addView(title);
  pickerLayout=new LinearLayout(this); pickerLayout.setOrientation(LinearLayout.VERTICAL); root.addView(pickerLayout);
  pickerNotice=textIn(pickerLayout,"Choose a connected controller to calibrate. Calibration is per controller: other controllers keep their own settings.");
  pickerList=new LinearLayout(this); pickerList.setOrientation(LinearLayout.VERTICAL); pickerLayout.addView(pickerList);
  buttonIn(pickerLayout,"BACK TO CONTROLLERS",this::finish);
  wizardLayout=new LinearLayout(this); wizardLayout.setOrientation(LinearLayout.VERTICAL); root.addView(wizardLayout);
  stepTitle=textIn(wizardLayout,"");
  instruction=textIn(wizardLayout,"");
  readout=textIn(wizardLayout,"");
  meterLText=textIn(wizardLayout,"Left trigger: 0.00");
  meterL=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal); meterL.setMax(100); wizardLayout.addView(meterL);
  meterRText=textIn(wizardLayout,"Right trigger: 0.00");
  meterR=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal); meterR.setMax(100); wizardLayout.addView(meterR);
  statusText=textIn(wizardLayout,"");
  nextButton=buttonIn(wizardLayout,"NEXT",this::onNext);
  skipButton=buttonIn(wizardLayout,"SKIP THIS BUTTON",this::onSkip);
  buttonIn(wizardLayout,"CANCEL (DISCARD)",this::onCancel);
  summaryLayout=new LinearLayout(this); summaryLayout.setOrientation(LinearLayout.VERTICAL); root.addView(summaryLayout);
  summaryText=textIn(summaryLayout,"");
  buttonIn(summaryLayout,"SAVE CALIBRATION",this::onSave);
  buttonIn(summaryLayout,"DISCARD",this::onDiscard);
  showPicker();
 }
 private TextView textIn(LinearLayout parent,String value) { TextView t=new TextView(this); t.setText(value); t.setTextColor(0xfffff5df); t.setTextSize(calibrationSp(16)); t.setLineSpacing(6,1.05f); t.setPadding(0,12,0,12); parent.addView(t); return t; }
 private Button buttonIn(LinearLayout parent,String value,Runnable action) { Button b=new Button(this); b.setText(value); b.setAllCaps(false); b.setTextSize(calibrationSp(20)); b.setTypeface(android.graphics.Typeface.DEFAULT_BOLD); b.setTextColor(0xfffff5df); b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GlassTextStylePolicy.lobbyButtonArgb(calibrationHighContrast,false))); b.setMinimumHeight(Math.round(56*getResources().getDisplayMetrics().density)); b.setFocusable(true); b.setOnFocusChangeListener((v,has)->{ v.setBackgroundTintList(android.content.res.ColorStateList.valueOf(has?GlassTextStylePolicy.lobbyFocusArgb(calibrationHighContrast):GlassTextStylePolicy.lobbyButtonArgb(calibrationHighContrast,false))); b.setText(MenuControls.focusedLabel(b.getText().toString(),has)); }); /* Focus reads by marker text as well as background color. */ b.setOnClickListener(v->action.run()); parent.addView(b); return b; }
 private void showPicker() {
  targetId=-1; targetIdentity=null; targetName=null; wizard=null; startProfile=null;
  Arrays.fill(samplesPerStep,0); latestRaw=new HashMap<>();
  pickerLayout.setVisibility(View.VISIBLE); wizardLayout.setVisibility(View.GONE); summaryLayout.setVisibility(View.GONE);
  pickerNotice.setText(notice.isEmpty()?"Choose a connected controller to calibrate. Calibration is per controller: other controllers keep their own settings.":notice);
  notice="";
  refreshPicker();
 }
 private void refreshPicker() {
  if(pickerList==null) return;
  pickerList.removeAllViews();
  int count=0;
  for(int id:InputDevice.getDeviceIds()) {
   InputDevice d=InputDevice.getDevice(id);
   if(!Controllers.gamepad(d)) continue;
   count++;
   final InputDevice device=d;
   buttonIn(pickerList,d.getName()+" (id "+id+")",()->startWizard(device));
  }
  if(count==0) textIn(pickerList,"No controllers connected. Connect a controller and it appears here.");
 }
 private boolean hasJoystickAxes(InputDevice d) {
  for(InputDevice.MotionRange r:d.getMotionRanges()) if((r.getSource() & InputDevice.SOURCE_CLASS_JOYSTICK)!=0) return true;
  return false;
 }
 private void startWizard(InputDevice d) {
  if(!hasJoystickAxes(d)) { notice=d.getName()+" reports no stick axes and cannot be calibrated."; showPicker(); return; }
  targetId=d.getId(); targetIdentity=Controllers.identity(d); targetName=d.getName();
  startProfile=profiles.profileFor(targetIdentity);
  confirmKey=startProfile.binding("Confirm"); dodgeKey=startProfile.binding("Dodge");
  wizard=new CalibrationWizard(startProfile);
  Arrays.fill(samplesPerStep,0); latestRaw=new HashMap<>();
  pickerLayout.setVisibility(View.GONE); wizardLayout.setVisibility(View.VISIBLE); summaryLayout.setVisibility(View.GONE);
  refreshWizard();
 }
 private void refreshWizard() {
  if(wizard==null || wizard.step()==CalibrationWizard.Step.DONE) return;
  CalibrationWizard.Step step=wizard.step();
  String[] names={"Left stick","Right stick","Triggers","Buttons","D-pad","Rest check"};
  stepTitle.setText(targetName+"\nStep "+(step.ordinal()+1)+" of 6: "+names[step.ordinal()]);
  switch(step) {
   case LEFT_STICK: instruction.setText("Move the left stick in slow circles. Keep the right stick still. Then press Next."); break;
   case RIGHT_STICK: instruction.setText("Move the right stick in slow circles. Keep the left stick still. Then press Next."); break;
   case TRIGGERS: instruction.setText("Leave both triggers untouched. The meters show the live rest values. Then press Next."); break;
   case BUTTONS: {
    String action=wizard.currentButtonAction();
    instruction.setText("Press the button for: "+action+".\nCurrently bound to: "+KeyEvent.keyCodeToString(startProfile.binding(action))+".\nTap Skip to keep the current binding.");
    break;
   }
   case DPAD: instruction.setText("Press the D-pad in any direction. Then press Next.\nD-pad seen: "+(wizard.dpadSeen()?"Yes":"Not yet")+"."); break;
   case NEUTRAL: instruction.setText("Leave both sticks centered. Then press Next."+(wizard.neutralWarned()?"\nSticks moved during the rest check; the neutrals from the stick steps are kept.":"")); break;
   case DONE: break;
  }
  statusText.setText(wizard.status());
  nextButton.setVisibility(step==CalibrationWizard.Step.BUTTONS?View.GONE:View.VISIBLE);
  skipButton.setVisibility(step==CalibrationWizard.Step.BUTTONS?View.VISIBLE:View.GONE);
  refreshReadout();
 }
 private void refreshReadout() {
  if(wizard==null || wizard.step()==CalibrationWizard.Step.DONE) return;
  float x=raw(MotionEvent.AXIS_X),y=raw(MotionEvent.AXIS_Y);
  float ax=latestRaw.containsKey(MotionEvent.AXIS_Z)?raw(MotionEvent.AXIS_Z):raw(MotionEvent.AXIS_RX);
  float ay=latestRaw.containsKey(MotionEvent.AXIS_RZ)?raw(MotionEvent.AXIS_RZ):raw(MotionEvent.AXIS_RY);
  float tl=latestRaw.containsKey(MotionEvent.AXIS_LTRIGGER)?raw(MotionEvent.AXIS_LTRIGGER):raw(MotionEvent.AXIS_BRAKE);
  float tr=latestRaw.containsKey(MotionEvent.AXIS_RTRIGGER)?raw(MotionEvent.AXIS_RTRIGGER):raw(MotionEvent.AXIS_GAS);
  float hx=raw(MotionEvent.AXIS_HAT_X),hy=raw(MotionEvent.AXIS_HAT_Y);
  readout.setText(String.format(Locale.US,"Left stick: (%.2f, %.2f)   Right stick: (%.2f, %.2f)\nD-pad: (%.0f, %.0f)   Samples this step: %d",x,y,ax,ay,hx,hy,samplesPerStep[wizard.step().ordinal()]));
  meterL.setProgress(Math.round(clamp01(tl)*100)); meterLText.setText(String.format(Locale.US,"Left trigger: %.2f",tl));
  meterR.setProgress(Math.round(clamp01(tr)*100)); meterRText.setText(String.format(Locale.US,"Right trigger: %.2f",tr));
 }
 private float raw(int axis) { Float v=latestRaw.get(axis); return v==null?0:v; }
 private static float clamp01(float v) { return Math.max(0,Math.min(1,v)); }
 private void scheduleReadout() { if(!readoutPending) { readoutPending=true; handler.postDelayed(readoutRun,100); } }
 private void onNext() {
  if(wizard==null) return;
  if(!wizard.next()) { refreshWizard(); return; }
  if(wizard.step()==CalibrationWizard.Step.DONE) showSummary(); else refreshWizard();
 }
 private void onSkip() { if(wizard!=null && wizard.skipButton()) refreshWizard(); }
 private void onCancel() { if(wizard!=null) wizard.cancel(); notice="Calibration discarded. Nothing was saved."; showPicker(); }
 private void showSummary() {
  if(wizard==null) { notice="Nothing to summarize."; showPicker(); return; }
  MappingProfile result=wizard.result();
  if(result==null) { notice="Calibration result unavailable. Nothing was saved."; showPicker(); return; }
  StringBuilder s=new StringBuilder(targetName+"\nCalibration complete. Review before saving:\n");
  s.append(String.format(Locale.US,"Left stick rest: (%.3f, %.3f)\nRight stick rest: (%.3f, %.3f)\nStick dead zone: %.3f\nTrigger rest floor: %.3f\nD-pad detected: %s\n",result.neutral[0],result.neutral[1],result.neutral[2],result.neutral[3],result.deadZone,result.triggerDeadZone,wizard.dpadSeen()?"Yes":"No"));
  s.append("Axis inversion: unchanged by calibration.\nButtons:\n");
  for(String action:MappingProfile.ACTIONS) s.append(action).append(": ").append(KeyEvent.keyCodeToString(result.binding(action))).append("\n");
  s.append("Save writes this profile for this controller only. Other controllers are unchanged.");
  summaryText.setText(s);
  pickerLayout.setVisibility(View.GONE); wizardLayout.setVisibility(View.GONE); summaryLayout.setVisibility(View.VISIBLE);
 }
 private void onSave() {
  if(wizard==null) return;
  MappingProfile result=wizard.result();
  if(result==null) { notice="Nothing to save."; showPicker(); return; }
  profiles.setDeviceProfile(targetIdentity,result);
  prefs.edit().putString(ProfileStore.PREFIX+targetIdentity,result.serialize()).apply();
  notice="Saved calibration for "+targetName+".";
  showPicker();
 }
 private void onDiscard() { if(wizard!=null) wizard.cancel(); notice="Calibration discarded. Nothing was saved."; showPicker(); }
 private void onTargetDisconnect() {
  if(wizard!=null) wizard.cancel();
  notice="Controller disconnected. Calibration discarded; nothing was saved.";
  showPicker();
 }
 @Override public boolean dispatchKeyEvent(KeyEvent e) {
  if(wizard!=null && wizard.step()!=CalibrationWizard.Step.DONE && e.getDeviceId()==targetId && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0) {
   InputDevice d=InputDevice.getDevice(e.getDeviceId());
   if(Controllers.gamepad(d)) {
    if(wizard.step()==CalibrationWizard.Step.BUTTONS) { wizard.feedKey(e.getKeyCode()); refreshWizard(); return true; }
    if(e.getKeyCode()==confirmKey) { onNext(); return true; }
    if(e.getKeyCode()==dodgeKey) { onCancel(); return true; }
   }
  }
  return super.dispatchKeyEvent(e);
 }
 @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
  if(wizard!=null && wizard.step()!=CalibrationWizard.Step.DONE && e.getDeviceId()==targetId && e.isFromSource(InputDevice.SOURCE_JOYSTICK)) {
   InputDevice d=InputDevice.getDevice(e.getDeviceId());
   if(Controllers.gamepad(d)) {
    Map<Integer,Float> raw=new TreeMap<>();
    for(InputDevice.MotionRange range:d.getMotionRanges()) if((range.getSource() & InputDevice.SOURCE_CLASS_JOYSTICK)!=0) {
     float value=e.getAxisValue(range.getAxis());
     raw.put(range.getAxis(),Float.isFinite(value)?value:0);
    }
    CalibrationWizard.Step before=wizard.step();
    if(wizard.feedAxes(raw)) {
     latestRaw=raw;
     if(before==CalibrationWizard.Step.LEFT_STICK || before==CalibrationWizard.Step.RIGHT_STICK || before==CalibrationWizard.Step.TRIGGERS) samplesPerStep[before.ordinal()]++;
     scheduleReadout();
    } else refreshWizard();
    return true;
   }
  }
  return super.dispatchGenericMotionEvent(e);
 }
 @Override public void onInputDeviceAdded(int id) { if(wizard==null) refreshPicker(); }
 @Override public void onInputDeviceChanged(int id) { if(wizard==null) refreshPicker(); }
 @Override public void onInputDeviceRemoved(int id) {
  if(id==targetId && wizard!=null) onTargetDisconnect();
  else if(wizard==null) refreshPicker();
 }
 @Override protected void onResume() {
  super.onResume();
  if(input!=null) input.registerInputDeviceListener(this,null);
  if(wizard!=null && InputDevice.getDevice(targetId)==null) onTargetDisconnect();
  else if(wizard==null) refreshPicker();
 }
 @Override protected void onPause() { if(input!=null) input.unregisterInputDeviceListener(this); handler.removeCallbacks(readoutRun); readoutPending=false; super.onPause(); }
 @Override protected void onDestroy() { handler.removeCallbacksAndMessages(null); super.onDestroy(); }
}
