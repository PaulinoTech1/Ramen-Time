package com.ramentime.game.controllers;

import android.app.*;
import android.os.*;
import android.content.*;
import android.hardware.usb.*;
import android.view.*;
import android.widget.*;
import com.ramentime.game.controllers.wireless.*;
import java.util.*;

/** Controller lobby and diagnostics; native arena is a separate Activity.
 * Phase F: the lobby grows to 12 diagnostic rows (controller Stage E),
 * hosts character select (spec section 8) and the save-migration
 * confirmation driver (A-C1), and passes the slot bindings + host
 * profile to the arena. Roster and migration work needs the native
 * library; when it is missing the lobby degrades to diagnostics +
 * arena launch with a notice, never a crash. */
public final class ControllerActivity extends Activity {
 private Controllers controllers;
 private LinearLayout root;
 private LinearLayout diagnostics,partyDrawer,extrasDrawer;
 private TextView heading,saveBanner,partyRosterText,inventory;
 private final TextView[] rows=new TextView[Assignments.LIMIT];
 private final Handler handler=new Handler(Looper.getMainLooper());
 private boolean pending=false,session=false;
 private final Runnable render=()->{ pending=false; refresh(); };
 private final CharacterSelect select=new CharacterSelect();
 private LinearLayout charSelect;
 private Button continueButton,newGameButton,partyButton,extrasButton,settingsButton;
 private final MenuNavigation lobbyNav=new MenuNavigation(); // F2: one shared nav instance for the lobby D-pad keys and hat/stick axis, so a hat press and its synthesized D-pad key step exactly once.
 private long lastLobbyMoveAt=-1; // rapid nav+confirm guard (menus depth 4)
 private TextView charStatus;
 private boolean nativeReady=false;
 private boolean crewEnabled=true; // PLAY-SOLO-1 (D-3): NPC crew companions on by default for solo play
 private boolean secondWindEnabled=false; // PLAY-SOLO-1 (D-1): optional solo Second Wind accessibility toggle
 private native boolean profileRosterLoad(byte[] data);
 private native byte[] profileRosterSave();
 private native void profileRosterConfirm();
 private native String profileList();
 private native long profileCreate(int templateIndex,String name);
 private native boolean profileRename(long id,String name);
 private native boolean profileDelete(long id,boolean confirmed);
 private native String migrationPropose(byte[] levels,byte[] loadouts,byte[] mastery);
 private native String migrationConfirm(byte[] levels,byte[] loadouts,byte[] mastery,String confirmations,byte[] roster);
 private native String migrationPrepare(String bundle,String roster,String journal,String backup,String applied,int mask);
 private native String migrationCommit(String bundle,String roster,String journal,String backup,String applied,int mask);
 private native String migrationRecover(String roster,String journal,String backup,String applied,int mask);
 private native boolean migrationVerify(String bundle,String roster,String applied,boolean journalPresent);
 private void schedule() { if(!pending) { pending=true; handler.postDelayed(render,100); } }
 // Accessibility depth 5: the lobby reads UI Scale and high contrast
 // from the same display prefs the pause settings write, so the first
 // screen honors the setting instead of fixed 16/20sp glass.
 private int lobbyUiScale=1;
 private boolean lobbyHighContrast=false;
 private float lobbySp(float base) { return base*PromptLabels.uiScaleFactor(lobbyUiScale); }
 // Pre-Android 11 (SDK<30) has no WindowInsets.Type: the legacy
 // system-window insets are the only API on those devices, deprecated
 // since API 30. Suppressed here so the lobby adds no new deprecation
 // warnings (the arena's identical legacy branch carries the 4
 // pre-existing ones); the call itself is the correct API for SDK<30.
 @SuppressWarnings("deprecation")
 private static int[] legacyLobbyPadding(android.view.WindowInsets insets) {
  return new int[]{20+insets.getSystemWindowInsetLeft(),20+insets.getSystemWindowInsetTop(),20+insets.getSystemWindowInsetRight(),20+insets.getSystemWindowInsetBottom()};
 }
 @Override public void onCreate(Bundle state) {
  super.onCreate(state);
  android.content.SharedPreferences display=getSharedPreferences("display",MODE_PRIVATE);
  lobbyUiScale=Math.max(0,Math.min(2,display.getInt("uiScale",1)));
  lobbyHighContrast=display.getBoolean("highContrastUi",false);
  controllers=new Controllers(this,this::schedule);
  if(state!=null) {
   session=state.getBoolean("session");
   crewEnabled=state.getBoolean("crewEnabled",true);
   secondWindEnabled=state.getBoolean("secondWindEnabled",false);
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
  ScrollView scroll=new ScrollView(this); scroll.setFillViewport(true); scroll.setBackgroundColor(0xff160f0b);
  getWindow().getDecorView().setBackgroundColor(0xff160f0b);
  immersiveLobby();
  root=new LinearLayout(this); root.setOrientation(LinearLayout.VERTICAL); root.setPadding(20,20,20,20); scroll.addView(root); setContentView(scroll);
  // Lobby safe area (device finding 2026-11-24): the lobby drew under the
  // status bar, so the "Ramen Time" title at y=20px sat under the system
  // icons (14-lobby.xml: title bounds [20,20][1060,149]). The root keeps
  // its 20px base margin and adds the safe-area inset on top, the same
  // SafeAreaPolicy the arena uses, so the title starts below the status
  // bar and the last row clears the gesture bar. The listener reads the
  // root field at fire time (after onCreate it is the outer layout).
  scroll.setOnApplyWindowInsetsListener((v,insets)->{
   if(android.os.Build.VERSION.SDK_INT>=30) {
    android.graphics.Insets bars=insets.getInsets(WindowInsets.Type.systemBars()),cut=insets.getInsets(WindowInsets.Type.displayCutout());
    int[] pad=SafeAreaPolicy.withBase(SafeAreaPolicy.padding(new int[]{bars.left,bars.top,bars.right,bars.bottom},new int[]{cut.left,cut.top,cut.right,cut.bottom}),20);
    root.setPadding(pad[0],pad[1],pad[2],pad[3]);
   } else { int[] pad=legacyLobbyPadding(insets); root.setPadding(pad[0],pad[1],pad[2],pad[3]); }
   return insets;
  });
  root.setBackgroundColor(0xff160f0b);
  float uiDensity=getResources().getDisplayMetrics().density;
  LinearLayout headerCard=new LinearLayout(this); headerCard.setOrientation(LinearLayout.VERTICAL);
  headerCard.setPadding(Math.round(18*uiDensity),Math.round(14*uiDensity),Math.round(18*uiDensity),Math.round(14*uiDensity));
  android.graphics.drawable.GradientDrawable headerBg=new android.graphics.drawable.GradientDrawable();
  headerBg.setColor(lobbyHighContrast?GlassTextStylePolicy.PANEL_HIGH_CONTRAST_ARGB:0xff241710);
  headerBg.setCornerRadius(16*uiDensity);
  headerBg.setStroke(Math.max(2,Math.round(1.5f*uiDensity)),0xCCE8C882);
  headerCard.setBackground(headerBg);
  LinearLayout.LayoutParams headerLp=new LinearLayout.LayoutParams(-1,-2); headerLp.bottomMargin=Math.round(10*uiDensity);
  root.addView(headerCard,headerLp);
  TextView norenBadge=new TextView(this);
  norenBadge.setText("WORCESTER, MA  ·  NOODLE & BROTH CO-OP  ·  1–12 PLAYERS");
  norenBadge.setTextSize(lobbySp(11)); norenBadge.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
  norenBadge.setTextColor(0xfffff5df);
  norenBadge.setPadding(Math.round(10*uiDensity),Math.round(4*uiDensity),Math.round(10*uiDensity),Math.round(4*uiDensity));
  android.graphics.drawable.GradientDrawable badgeBg=new android.graphics.drawable.GradientDrawable();
  badgeBg.setColor(0xff9c3121); badgeBg.setCornerRadius(8*uiDensity);
  norenBadge.setBackground(badgeBg);
  LinearLayout.LayoutParams badgeLp=new LinearLayout.LayoutParams(-2,-2); badgeLp.bottomMargin=Math.round(6*uiDensity);
  headerCard.addView(norenBadge,badgeLp);
  TextView gameTitle=new TextView(this); gameTitle.setText("RAMEN TIME");
  gameTitle.setTextSize(lobbySp(34)); gameTitle.setTextColor(0xffffd27d);
  gameTitle.setTypeface(android.graphics.Typeface.create("serif",android.graphics.Typeface.BOLD));
  gameTitle.setPadding(0,2,0,2); headerCard.addView(gameTitle);
  TextView subTitle=new TextView(this); subTitle.setText("Worcester Public Market  ·  Fresh Broth, Eggs & Co-op Boss Fights");
  subTitle.setTextSize(lobbySp(14)); subTitle.setTextColor(0xffe8d7bc); subTitle.setPadding(0,2,0,0);
  headerCard.addView(subTitle);
  saveBanner=text(""); saveBanner.setTextSize(lobbySp(15)); saveBanner.setTextColor(0xffeaa04c); saveBanner.setPadding(Math.round(14*uiDensity),Math.round(10*uiDensity),Math.round(14*uiDensity),Math.round(10*uiDensity));
  android.graphics.drawable.GradientDrawable bannerBg=new android.graphics.drawable.GradientDrawable();
  bannerBg.setColor(lobbyHighContrast?GlassTextStylePolicy.PANEL_HIGH_CONTRAST_ARGB:0xff281b12); bannerBg.setCornerRadius(14*uiDensity); bannerBg.setStroke(Math.max(1,Math.round(uiDensity)),0x88e8c882);
  saveBanner.setBackground(bannerBg);
  heading=text("Ready to play solo"); heading.setTextSize(lobbySp(15)); heading.setPadding(0,8,0,8);
  continueButton=button("Continue game",()->showSlotDialog(false));
  newGameButton=button("New game",this::onNewGamePressed);
  root.post(()->{ Button primary=LobbyRows.continueFocusedFirst(hasSavedCampaign())?continueButton:newGameButton; if(primary!=null) primary.requestFocus(); });
  CheckBox crewToggle=checkBox("Crew companions (Theo & Wren fill the party to 3)",crewEnabled);
  crewToggle.setOnCheckedChangeListener((b,on)->{ crewEnabled=on; refresh(); });
  CheckBox swToggle=checkBox("Second wind (solo self-revive once per fight; needs crew off)",secondWindEnabled);
  swToggle.setOnCheckedChangeListener((b,on)->{ secondWindEnabled=on; refresh(); });
  LinearLayout mainMenu=root;
  partyButton=button("Co-op Party & Profiles",()->partyDrawer.setVisibility(partyDrawer.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE));
  partyDrawer=new LinearLayout(this); partyDrawer.setOrientation(LinearLayout.VERTICAL); partyDrawer.setVisibility(View.GONE); mainMenu.addView(partyDrawer); root=partyDrawer;
  partyRosterText=text("");
  text("Character select");
  charSelect=new LinearLayout(this); charSelect.setOrientation(LinearLayout.VERTICAL); root.addView(charSelect);
  charStatus=text("");
  button("Create profile",this::showCreateDialog);
  button("Migrate legacy save",this::showMigrationDialog);
  root=mainMenu;
  extrasButton=button("Extras & Arcade",()->extrasDrawer.setVisibility(extrasDrawer.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE));
  extrasDrawer=new LinearLayout(this); extrasDrawer.setOrientation(LinearLayout.VERTICAL); extrasDrawer.setVisibility(View.GONE); mainMenu.addView(extrasDrawer); root=extrasDrawer;
  button("RAMEN PARTY",this::showPartyPanel);
  button("BOSS SUITE",this::startBossSuite);
  text("Arcade note: Boss Suite lets you Spar directly against all 19 Worcester bosses.");
  root=mainMenu;
  settingsButton=button("Controller settings",()->diagnostics.setVisibility(diagnostics.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE));
  LinearLayout menu=root;
  diagnostics=new LinearLayout(this); diagnostics.setOrientation(LinearLayout.VERTICAL); diagnostics.setVisibility(View.GONE); menu.addView(diagnostics); root=diagnostics;
  button("EXPERIMENTAL L2/R2 TRIGGER TEST",()->startActivity(new Intent(this,TriggerActivity.class)));
  inventory=text("");
  text("Native arena: movement, renewable eggs and target practice.\nStandard vibration supported when available. Adaptive triggers remain experimental.");
  CheckBox global=checkBox("Rumble enabled globally",controllers.feedback.globallyEnabled);
  global.setOnCheckedChangeListener((b,on)->{ controllers.feedback.globallyEnabled=on; if(!on) controllers.feedback.stopAll(); });
  text("Global vibration intensity"); slider(Math.round(controllers.feedback.global*100),n->{ controllers.feedback.global=n/100f; controllers.feedback.stopAll(); });
  CheckBox reduced=checkBox("Reduced intensity (fixed-amplitude devices cannot scale intensity)",controllers.feedback.reduced);
  reduced.setOnCheckedChangeListener((b,on)->{ controllers.feedback.reduced=on; controllers.feedback.stopAll(); });
  text("Stick dead zone (calibration can raise it per controller)"); slider(Math.round(controllers.deadZone*100),n->{ controllers.deadZone=Math.min(.9f,n/100f); controllers.saveSettings(); });
  for(int i=0;i<Assignments.LIMIT;i++) {
   final int p=i; rows[i]=text("PLAYER "+(i+1)+": Waiting...");
   button("P"+(i+1)+" TEST VIBRATION",()->{ controllers.feedback.play(p,Feedback.Event.EggThrow); schedule(); });
   button("P"+(i+1)+" STOP",()->controllers.feedback.stop(p));
   CheckBox enabled=checkBox("P"+(i+1)+" rumble enabled",controllers.feedback.enabled[p]); enabled.setOnCheckedChangeListener((b,on)->{ controllers.feedback.enabled[p]=on; controllers.feedback.stop(p); });
   slider(Math.round(controllers.feedback.intensity[p]*100),n->{ controllers.feedback.intensity[p]=n/100f; controllers.feedback.stop(p); });
   Button reclaimButton=button("P"+(i+1)+" RECLAIM: then press Confirm on matching controller",()->{ controllers.armReclaim(p); schedule(); }); reclaimButton.setTag("reclaim:"+p); // N-4: the tag marks the reclaim button for the dispatch pre-check below.
   button("P"+(i+1)+" RELEASE SLOT",()->showReleaseSlotDialog(p));
  }
  button("REMAP BUTTON ACTION",()->{
   if(controllers.binding!=null) { controllers.notice="Remap cancelled; "+controllers.binding+" unchanged"; controllers.binding=null; schedule(); return; }
   String[] actions=MappingProfile.ACTIONS.clone();
   new AlertDialog.Builder(this).setItems(actions,(d,w)->{ controllers.binding=actions[w]; controllers.notice="Press desired controller button for "+actions[w]+" (tap REMAP BUTTON ACTION again to cancel)"; schedule(); }).show();
  });
  button("CALIBRATE CONTROLLER",()->startActivity(new Intent(this,CalibrationActivity.class)));
  button("STOP ALL FEEDBACK",()->controllers.feedback.stopAll());
  root=menu;
  try { System.loadLibrary("ramentime"); nativeReady=true; } catch(UnsatisfiedLinkError e) { nativeReady=false; }
  if(nativeReady) {
   loadRoster();
   if(state!=null) {
    long[] bindings=state.getLongArray("profileBindings");
    if(bindings!=null) for(int p=0;p<Math.min(CharacterSelect.SLOTS,bindings.length);p++) if(bindings[p]>0) select.select(p,CharacterSelect.HOST,bindings[p]);
    long host=state.getLong("hostProfile",0);
    if(host>0) select.setHost(host,CharacterSelect.HOST);
   }
  } else charStatus.setText("Character profiles need the native library. Diagnostics and the arena still work.");
  refreshCharacterSelect();
  refresh();
 }
 private void immersiveLobby() {
  if(android.os.Build.VERSION.SDK_INT<30) return;
  WindowInsetsController c=getWindow().getInsetsController(); if(c==null) return;
  if(isInMultiWindowMode()) { c.show(WindowInsets.Type.systemBars()); return; }
  c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); c.hide(WindowInsets.Type.systemBars());
 }
 // Save slots (Boss design 2026-12-09): four independent campaign
 // slots, each its own prefs file. Slot 1 also reads the legacy
 // pre-slot "market-campaign" file until GameActivity migrates it.
 private static final int SAVE_SLOTS=4;
 private String slotPrefsName(int slot) { return "market-campaign-slot"+slot; }
 private boolean slotOccupied(int slot) {
  // Any record occupies the slot (SaveSlotPolicy): a slot holding
  // campaign records other than opening/world/boss must still get
  // the overwrite confirmation, never a silent erase.
  if(SaveSlotPolicy.occupied(getSharedPreferences(slotPrefsName(slot),MODE_PRIVATE).getAll().size())) return true;
  if(slot==0) return SaveSlotPolicy.occupied(getSharedPreferences("market-campaign",MODE_PRIVATE).getAll().size());
  return false;
 }
 private String slotSummary(int slot) {
  if(!slotOccupied(slot)) return "Slot "+(slot+1)+" - Empty";
  String prefs=slotPrefsName(slot);
  if(getSharedPreferences(prefs,MODE_PRIVATE).getAll().isEmpty()) prefs="market-campaign";
  int seals=0,day=1;
  byte[] slotBytes=readPrefsBytes(prefs,"slot");
  SaveSlotPolicy.Summary summary=slotBytes==null?null:SaveSlotPolicy.parseSummary(slot,new String(slotBytes,java.nio.charset.StandardCharsets.UTF_8));
  if(summary!=null) { seals=summary.seals; day=summary.day; }
  else {
   byte[] bossBytes=readPrefsBytes(prefs,"boss");
   if(bossBytes!=null) {
    try {
     String[] lines=new String(bossBytes,java.nio.charset.StandardCharsets.UTF_8).trim().split("\\n");
     for(int i=1;i<Math.min(lines.length,15);i++) {
      String[] tok=lines[i].trim().split("\\s+");
      if(tok.length>=3 && "1".equals(tok[2])) seals++;
     }
    } catch(Exception ignored) {}
   }
  }
  return "Slot "+(slot+1)+" - Seals "+seals+"/14 - Day "+day;
 }
 private boolean hasSavedCampaign() {
  for(int slot=0;slot<SAVE_SLOTS;slot++) if(slotOccupied(slot)) return true;
  return false;
 }
 private void onNewGamePressed() { showSlotDialog(true); }
 private void showSlotDialog(boolean newGame) {
  String[] labels=new String[SAVE_SLOTS];
  for(int slot=0;slot<SAVE_SLOTS;slot++) labels[slot]=LobbyRows.slotChoiceLabel(slotSummary(slot),slotOccupied(slot),newGame);
  AlertDialog dialog=new AlertDialog.Builder(this)
   .setTitle(newGame?"New game: choose a save slot":"Continue: choose a save slot")
   .setItems(labels,(d,which)->{
    if(newGame) {
     if(LobbyRows.overwriteWarning(true,slotOccupied(which))) {
      AlertDialog confirm=new AlertDialog.Builder(this)
       .setMessage("Overwrite "+labels[which]+"? That saved campaign will be erased. This cannot be undone.")
       .setPositiveButton("Overwrite slot",(dd,w)->startArena(true,which))
       .setNegativeButton("Cancel",null).create();
      confirm.show(); padDialog(confirm);
      Button cancel=confirm.getButton(AlertDialog.BUTTON_NEGATIVE);
      if(cancel!=null) cancel.requestFocus(); // menus depth 4: destructive overwrite holds Cancel focus like delete/release, never the erase choice by default
     } else startArena(true,which);
    } else if(slotOccupied(which)) startArena(false,which);
    else saveBanner.setText("Slot "+(which+1)+" is empty; there is nothing to continue there."); // menus depth 4: an empty Continue tap answers instead of closing silently
   })
   .setNegativeButton("Cancel",null).create();
  dialog.show();
  padDialog(dialog);
  // D17: open on a visible row so the first pad Confirm acts (see
  // LobbyRows.slotDialogDefaultRow). Touch mode shows no highlight, so
  // a touch-opened dialog keeps the select-first rule in activateFocused.
  boolean[] occupied=new boolean[SAVE_SLOTS];
  for(int slot=0;slot<SAVE_SLOTS;slot++) occupied[slot]=slotOccupied(slot);
  final int defaultRow=LobbyRows.slotDialogDefaultRow(newGame,occupied);
  final android.widget.ListView list=dialog.getListView();
  final boolean padPresent=controllers!=null && !controllers.connected.isEmpty();
  if(defaultRow>=0 && list!=null) list.post(()->{
   if(!dialog.isShowing() || defaultRow>=list.getCount()) return;
   if(list.isInTouchMode() && !padPresent) return;
   if(list.isInTouchMode()) list.requestFocusFromTouch();
   else list.requestFocus();
   list.setSelection(defaultRow);
  });
 }
 private void startArena() { showSlotDialog(!hasSavedCampaign()); }
 private static final int PARTY_PERMISSION_REQUEST=702;
 private boolean partyPermissionRequested=false,partyStartPending=false;
 private void showPartyPanel() { new RamenPartyPanel(this,this::startPartyFlow,this::endParty,this::openAppSettings).show(); }
 private void startPartyFlow() {
  // Local-network permission (API 36+): request once per Start tap,
  // never in a loop. A permanent denial ("don't ask again") surfaces
  // the settings deep-link in the panel instead of re-requesting.
  if(!RamenPartyHost.permissionRequired() || RamenPartyHost.hasPermission(this)) { startPartyService(); return; }
  if(partyPermissionRequested && !shouldShowRequestPermissionRationale(android.Manifest.permission.ACCESS_LOCAL_NETWORK)) { RamenPartyHost.notePermissionDenied(); return; }
  partyPermissionRequested=true;
  partyStartPending=true;
  requestPermissions(new String[]{android.Manifest.permission.ACCESS_LOCAL_NETWORK},PARTY_PERMISSION_REQUEST);
 }
 private void startPartyService() { startForegroundService(new Intent(this,RamenPartyService.class).setAction(RamenPartyService.ACTION_START)); }
 private void endParty() { stopService(new Intent(this,RamenPartyService.class)); }
 private void openAppSettings() {
  Intent intent=new Intent(android.provider.Settings.ACTION_APPLICATION_DETAILS_SETTINGS);
  intent.setData(android.net.Uri.fromParts("package",getPackageName(),null));
  startActivity(intent);
 }
 @Override public void onRequestPermissionsResult(int request,String[] permissions,int[] results) {
  super.onRequestPermissionsResult(request,permissions,results);
  if(request!=PARTY_PERMISSION_REQUEST) return;
  boolean granted=results.length>0 && results[0]==android.content.pm.PackageManager.PERMISSION_GRANTED;
  if(granted && partyStartPending) startPartyService();
  if(!granted) RamenPartyHost.notePermissionDenied();
  partyStartPending=false;
 }
 // The GameActivity launch intent, shared by the campaign and the
 // Boss Suite: one roster path, so the suite launches with the
 // lobby roster exactly as the campaign does. The mode extras
 // (newGame/campaign vs bossSuite) are added by the callers, never
 // here, so the suite can never carry a newGame extra.
 private Intent arenaIntent() {
  Intent intent=new Intent(this,GameActivity.class);
  intent.putExtra("gfxProbe",getIntent().getBooleanExtra("gfxProbe",false));
  intent.putExtra("gfxProbeScene",getIntent().getIntExtra("gfxProbeScene",0));
  intent.putExtra("gfxGpuLoad",getIntent().getIntExtra("gfxGpuLoad",1));
  intent.putExtra("gfxMode",getIntent().getIntExtra("gfxMode",0));
  intent.putExtra("perfProfile",getIntent().getBooleanExtra("perfProfile",false));
  intent.putExtra("identities",controllers.assignments.identities.clone());
  intent.putExtra("devices",controllers.assignments.devices.clone());
  intent.putStringArrayListExtra("ambiguous",new ArrayList<>(controllers.ambiguous));
  intent.putExtra("deadZone",controllers.deadZone);
  intent.putExtra("global",controllers.feedback.global);
  intent.putExtra("globalEnabled",controllers.feedback.globallyEnabled);
  intent.putExtra("reduced",controllers.feedback.reduced);
  intent.putExtra("enabled",controllers.feedback.enabled.clone());
  intent.putExtra("intensity",controllers.feedback.intensity.clone());
  intent.putExtra("profileBindings",select.bindings());
  intent.putExtra("hostProfile",select.hostProfile());
  intent.putExtra("crewEnabled",crewEnabled);
  intent.putExtra("secondWindEnabled",secondWindEnabled);
  return intent;
 }
 private void startArena(boolean newGame) { startArena(newGame,0); }
 private void startArena(boolean newGame,int slot) {
  Intent intent=arenaIntent();
  intent.putExtra("newGame",newGame); intent.putExtra("saveSlot",slot);
  intent.putExtra("campaign",newGame || slotOccupied(slot));
  startActivityForResult(intent,701);
 }
 // Boss Suite (Batch S0, B1): identical roster extras plus
 // bossSuite=true, and NO newGame extra. The Pause-key lobby
 // shortcut keeps calling startArena and never enters the suite.
 private void startBossSuite() {
  Intent intent=arenaIntent();
  intent.putExtra("bossSuite",true);
  intent.putExtra("campaign",false);
  startActivityForResult(intent,701);
 }
 private TextView text(String value) { TextView t=new TextView(this); t.setText(value); t.setTextColor(0xfffff5df); t.setTextSize(lobbySp(16)); t.setLineSpacing(6,1.05f); t.setPadding(0,12,0,12); root.addView(t); return t; }
 private TextView textIn(LinearLayout parent,String value) { LinearLayout prev=root; root=parent; TextView t=text(value); root=prev; return t; }
 // F2 device path (C1): every lobby button is focusable in touch mode.
 // The lobby runs in touch mode on a real device after any touch
 // interaction (a new window inherits the display's touch-mode state),
 // and View.requestFocus() is a no-op in touch mode unless the view is
 // focusable in touch mode. Without this, the initial focus on Continue
 // AND every lobbyNav step's moveLobbyFocus silently fail on device,
 // while the host (key-injected input, never in touch mode) works and
 // the pause menu keeps working because it holds selection in an int,
 // not in View focus. That is the exact device divergence: five hat
 // presses, no focus, no tint, no scroll (RT_3 0.1.26, twice), while
 // the same pad moves the pause selection. The hat arrives as
 // AXIS_HAT_Y motion, which never exits touch mode (only a navigation
 // key press does, and the framework consumes that first press to
 // leave touch mode), so the motion path can never establish focus
 // without this flag. Set here, in the one button factory, so the
 // whole D-pad chain (main buttons, settings, character select,
 // diagnostics) stays reachable in both modes. The flag alone made
 // the framework spend a touch player's first tap on focus (D20, two
 // taps per button); oneTap() takes focus as the finger lifts, so the
 // same tap clicks (TouchTapPolicy).
 private static void oneTap(View view) {
  view.setOnTouchListener((v,e)->{
   if(TouchTapPolicy.focusBeforeClick(e.getActionMasked()==MotionEvent.ACTION_UP,v.isEnabled(),v.isFocused(),v.isFocusableInTouchMode(),TouchTapPolicy.inside(e.getX(),e.getY(),v.getWidth(),v.getHeight()))) v.requestFocus();
   return false; // the framework still presses, releases and clicks
  });
 }
 private android.graphics.drawable.GradientDrawable lobbyPlaque(int fillArgb,boolean focused) {
  float d=getResources().getDisplayMetrics().density;
  android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();
  bg.setColor(fillArgb);
  bg.setCornerRadius(12*d);
  bg.setStroke(Math.max(1,Math.round((focused?2f:1.25f)*d)),focused?0xFFFFD27D:0x88E8C882);
  return bg;
 }
 private Button button(String value,Runnable action) { Button b=new Button(this); b.setText(value); b.setAllCaps(false); b.setTextSize(lobbySp(20)); b.setTypeface(android.graphics.Typeface.DEFAULT_BOLD); b.setTextColor(0xfffff5df); int base=GlassTextStylePolicy.lobbyButtonArgb(lobbyHighContrast,value.equals("Continue game")); b.setTag(base); b.setBackground(lobbyPlaque(base,false)); float d=getResources().getDisplayMetrics().density; b.setPadding(Math.round(16*d),Math.round(10*d),Math.round(16*d),Math.round(10*d)); b.setMinimumHeight(Math.round(56*d)); b.setFocusable(true); b.setFocusableInTouchMode(true); oneTap(b); b.setOnFocusChangeListener((v,has)->{ int tag=(v.getTag() instanceof Integer)?(Integer)v.getTag():0xff33485f; v.setBackground(lobbyPlaque(has?GlassTextStylePolicy.lobbyFocusArgb(lobbyHighContrast):tag,has)); b.setText(MenuControls.focusedLabel(b.getText().toString(),has)); }); /* Focus reads by marker text as well as background color. */ b.setOnClickListener(v->action.run()); LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2); lp.topMargin=Math.round(5*d); lp.bottomMargin=Math.round(5*d); root.addView(b,lp); return b; }
 private void buttonIn(LinearLayout parent,String value,Runnable action) { LinearLayout prev=root; root=parent; button(value,action); root=prev; }
 // Lobby checkboxes (menus depth 4): crew/second-wind/rumble rows
 // were focusable with no focus marker, so focus read by the
 // framework highlight alone while buttons carry the > marker.
 // One helper gives every checkbox the same text marker.
 private CheckBox checkBox(String value,boolean checked) { CheckBox b=new CheckBox(this); b.setText(value); b.setTextColor(0xfffff5df); b.setTextSize(lobbySp(16)); b.setChecked(checked); b.setFocusable(true); b.setFocusableInTouchMode(true); oneTap(b); b.setOnFocusChangeListener((v,has)->b.setText(MenuControls.focusedLabel(b.getText().toString(),has))); root.addView(b); return b; }
 private void slider(int initial,java.util.function.IntConsumer change) { SeekBar s=new SeekBar(this); s.setMax(100); s.setProgress(initial); root.addView(s); s.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { public void onProgressChanged(SeekBar b,int n,boolean user){ if(user) change.accept(n); } public void onStartTrackingTouch(SeekBar b){} public void onStopTrackingTouch(SeekBar b){} }); }
 private String buildSaveSummary() {
  if(!hasSavedCampaign()) {
   return "Fresh Campaign  ·  Start at 160 Green St, Worcester Public Market";
  }
  int occupied=0,first=-1;
  for(int slot=0;slot<SAVE_SLOTS;slot++) if(slotOccupied(slot)) { occupied++; if(first<0) first=slot; }
  if(occupied>1) return "Saved Campaigns  ·  "+occupied+" of "+SAVE_SLOTS+" slots  ·  "+slotSummary(first);
  String summaryPrefs=slotPrefsName(first);
  if(getSharedPreferences(summaryPrefs,MODE_PRIVATE).getAll().isEmpty()) summaryPrefs="market-campaign";
  int day=1;
  byte[] clockBytes=readPrefsBytes(summaryPrefs,"clock");
  if(clockBytes!=null) {
   try {
    String[] lines=new String(clockBytes,java.nio.charset.StandardCharsets.UTF_8).trim().split("\\s+");
    if(lines.length>=6 && "RTCLOCK".equals(lines[0]) && "1".equals(lines[1])) day=Math.max(1,Integer.parseInt(lines[3]));
   } catch(Exception ignored) {}
  }
  int defeated=0;
  byte[] bossBytes=readPrefsBytes(summaryPrefs,"boss");
  if(bossBytes!=null) {
   try {
    String[] lines=new String(bossBytes,java.nio.charset.StandardCharsets.UTF_8).trim().split("\n");
    for(int i=1;i<lines.length;i++) {
     String[] tok=lines[i].trim().split("\\s+");
     if(tok.length>=2 && "1".equals(tok[1])) defeated++;
    }
   } catch(Exception ignored) {}
  }
  String act=defeated==0?"Act I: Lunch Rush on Green St":(defeated<=3?"Act I: Downtown Footing":(defeated<=8?"Act II: Bridges, Rails & Lakefronts":(defeated<14?"Act III: The Seven Hills Boil Over":"Finale: The Fifth Bowl")));
  return "Saved Campaign  ·  "+act+"  ·  Day "+day+"  ·  Bosses Defeated: "+defeated;
 }
 private void refresh() {
  if(controllers==null || heading==null) return;
  boolean hasSave=hasSavedCampaign();
  if(continueButton!=null) continueButton.setVisibility(LobbyRows.continueShown(hasSave)?View.VISIBLE:View.GONE);
  if(newGameButton!=null) {
   newGameButton.setText(MenuControls.focusedLabel(LobbyRows.newGameLabel(hasSave),newGameButton.hasFocus())); // menus depth 3: a label rewrite must not strip the focus marker while focused
   int base=hasSave?0xff33485f:0xff2e6b50;
   newGameButton.setTag(base);
   newGameButton.setBackground(lobbyPlaque(newGameButton.hasFocus()?GlassTextStylePolicy.lobbyFocusArgb(lobbyHighContrast):base,newGameButton.hasFocus()));
   if(!hasSave && (getCurrentFocus()==null || getCurrentFocus()==continueButton)) newGameButton.requestFocus();
  }
  if(saveBanner!=null) saveBanner.setText(buildSaveSummary());
  StringBuilder fullSlots=new StringBuilder();
  StringBuilder activeSlots=new StringBuilder();
  int joined=0;
  for(int p=0;p<Assignments.LIMIT;p++) {
   String line=LobbyRows.slotLine(p,controllers.assignments.identities[p],controllers.assignments.devices[p]);
   fullSlots.append(p==0?"":"\n").append(line);
   if(controllers.assignments.identities[p]!=null) {
    joined++;
    activeSlots.append("\n  · ").append(line);
   }
  }
  if(partyRosterText!=null) partyRosterText.setText("12-Player Roster:\n"+fullSlots.toString());
  String title=LobbyRows.partyHeading(joined,crewEnabled,secondWindEnabled);
  PadLabels.Family fam=controllers.padFamily(); int confirmKey=controllers.keyCodeFor(-1,"Confirm"), pauseKey=controllers.keyCodeFor(-1,"Pause");
  String confirmName=ButtonGlyphs.mark(confirmKey,fam==PadLabels.Family.SONY,PadLabels.label(fam,confirmKey)); // drawn as the pad's own button symbol (2026-12-14)
  String pauseName=ButtonGlyphs.mark(pauseKey,fam==PadLabels.Family.SONY,PadLabels.label(fam,pauseKey));
  heading.setText(ButtonGlyphSpan.apply(title+"  ·  Press "+confirmName+" on any controller to join (up to 12)\nD-pad: navigate  ·  "+confirmName+": select  ·  "+pauseName+": start"+activeSlots.toString()));
  UsbManager usb=getSystemService(UsbManager.class);
  StringBuilder list=new StringBuilder(LobbyRows.inventoryHeader(controllers.connected.size(),controllers.registry.size(),ControllerRegistry.CAPACITY,Assignments.LIMIT)+"\n");
  for(InputDevice d:controllers.connected.values()) {
   DeviceRecord record=controllers.registry.findByDeviceId(d.getId());
   list.append(LobbyRows.deviceLine(d.getName(),d.getId(),d.getVendorId(),d.getProductId(),record!=null,record==null?controllers.registry.rejectionReason(d.getId()):null,record!=null && record.ambiguous)).append("\n");
  }
  Map<String,UsbDevice> usbDevices=usb!=null?usb.getDeviceList():Collections.emptyMap();
  list.append("USB device count: ").append(usbDevices.size()).append("; VID/PID correlation alone does not prove transport.\nMappings (global): ").append(controllers.globalProfile()).append("\nRight stick Z/RZ or RX/RY, triggers LTRIGGER/RTRIGGER or BRAKE/GAS: inspect reported ranges below; defaults UNVERIFIED. D-pad: HAT_X/Y and/or key events.");
  inventory.setText(list);
  for(int p=0;p<Assignments.LIMIT;p++) {
   if(rows[p]==null) continue;
   int id=controllers.assignments.devices[p]; InputDevice d=id>=0?InputDevice.getDevice(id):null;
   StringBuilder s=new StringBuilder("PLAYER "+(p+1)+"\n");
   if(d==null) s.append(controllers.assignments.identities[p]==null?"Waiting...":"DISCONNECTED, identity reserved; controls disabled");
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
 private byte[] readPrefsBytes(String prefsName,String key) {
  String record=getSharedPreferences(prefsName,MODE_PRIVATE).getString(key,null);
  if(record==null) return null;
  try { return android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { return null; }
 }
 private void loadRoster() {
  if(!nativeReady) return;
  byte[] rosterBytes=readPrefsBytes("profiles","roster");
  boolean rosterPresent=getSharedPreferences("profiles",MODE_PRIVATE).contains("roster");
  if(!profileRosterLoad(rosterBytes) || (rosterPresent && rosterBytes==null)) charStatus.setText("The roster record could not be read; using an empty roster.");
  parseProfileList(profileList());
 }
 private void parseProfileList(String text) {
  List<CharacterSelect.Entry> entries=new ArrayList<>();
  List<CharacterSelect.Template> templates=new ArrayList<>();
  int skipped=0;
  if(text!=null) for(String line:text.split("\n")) {
   if(line.isEmpty()) continue;
   String[] f=line.split("\t",-1);
   if(f[0].equals("T") && f.length==4) {
    try { templates.add(new CharacterSelect.Template(Integer.parseInt(f[1]),f[2],f[3])); } catch(NumberFormatException bad) { skipped++; }
   } else if(f[0].equals("P") && f.length==4) {
    try {
     String name=HexText.decodeToString(f[2]);
     if(name==null) { skipped++; continue; }
     entries.add(new CharacterSelect.Entry(Long.parseLong(f[1]),name,Integer.parseInt(f[3])));
    } catch(NumberFormatException bad) { skipped++; }
   } else skipped++;
  }
  select.setRoster(entries,templates);
  if(skipped>0) charStatus.setText(skipped+" roster lines could not be read.");
 }
 private boolean saveRoster() {
  byte[] record=profileRosterSave();
  if(record==null) { charStatus.setText("The roster could not be serialized."); return false; }
  boolean stored=getSharedPreferences("profiles",MODE_PRIVATE).edit().putString("roster",android.util.Base64.encodeToString(record,android.util.Base64.NO_WRAP)).commit();
  if(stored) profileRosterConfirm(); else charStatus.setText("The roster could not be saved; new profiles stay pending.");
  return stored;
 }
 private void refreshCharacterSelect() {
  if(charSelect==null) return;
  charSelect.removeAllViews();
  long host=select.hostProfile();
  for(int i=0;i<CharacterSelect.SLOTS;i++) {
   final int slot=i;
   long id=select.profileAt(slot);
   CharacterSelect.Entry entry=id==0?null:select.find(id);
   String label="P"+(slot+1)+": "+(entry==null?"Empty":entry.name+" (Lv "+entry.level+")")+(entry!=null && entry.id==host?"  ·  HOST":"");
   textIn(charSelect,label);
   buttonIn(charSelect,"P"+(slot+1)+" Change",()->showProfileChooser(slot));
   if(entry!=null && entry.id!=host) buttonIn(charSelect,"P"+(slot+1)+" Make host",()->{ if(select.setHost(entry.id,CharacterSelect.HOST)) charStatus.setText(LobbyRows.hostAssigned(entry.name)); refreshCharacterSelect(); });
  }
  textIn(charSelect,"Roster ("+select.roster().size()+" profiles)");
  for(CharacterSelect.Entry entry:select.roster()) {
   int at=select.slotOf(entry.id);
   textIn(charSelect,entry.name+" (Lv "+entry.level+")"+(at>=0?", P"+(at+1):""));
   buttonIn(charSelect,"Rename "+entry.name,()->showRenameDialog(entry));
   buttonIn(charSelect,"Delete "+entry.name,()->showDeleteDialog(entry));
  }
 }
 private void showProfileChooser(int slot) {
  if(!nativeReady) { charStatus.setText("Character profiles need the native library."); return; }
  List<CharacterSelect.Entry> available=new ArrayList<>();
  for(CharacterSelect.Entry e:select.roster()) { int other=select.slotOf(e.id); if(other<0 || other==slot) available.add(e); }
  String[] names=new String[available.size()+1];
  names[0]="Empty";
  for(int i=0;i<available.size();i++) names[i+1]=available.get(i).name+" (Lv "+available.get(i).level+")";
  new AlertDialog.Builder(this).setTitle("P"+(slot+1)+" character").setItems(names,(d,w)->{
   if(w==0) { select.clear(slot,CharacterSelect.HOST); charStatus.setText(LobbyRows.profileAssigned(slot,null)); }
   else { select.select(slot,CharacterSelect.HOST,available.get(w-1).id); charStatus.setText(LobbyRows.profileAssigned(slot,available.get(w-1).name)); }
   refreshCharacterSelect();
  }).show();
 }
 private void showCreateDialog() {
  if(!nativeReady) { charStatus.setText("Character profiles need the native library."); return; }
  List<CharacterSelect.Template> templates=select.templates();
  if(templates.isEmpty()) { charStatus.setText("No character templates are available."); return; }
  String[] names=new String[templates.size()];
  for(int i=0;i<names.length;i++) names[i]=templates.get(i).name+", "+templates.get(i).blurb;
  LinearLayout form=new LinearLayout(this); form.setOrientation(LinearLayout.VERTICAL);
  final EditText nameInput=new EditText(this); nameInput.setHint("Character name"); form.addView(nameInput);
  final Spinner templateInput=new Spinner(this);
  templateInput.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,names));
  form.addView(templateInput);
  new AlertDialog.Builder(this).setTitle("Create profile").setView(form)
   .setPositiveButton("Create",(d,w)->{
    String name=nameInput.getText().toString().trim();
    int pos=templateInput.getSelectedItemPosition(); if(pos<0 || pos>=templates.size()) { charStatus.setText("Select a character template first."); return; } int templateIndex=templates.get(pos).index;
    long id=profileCreate(templateIndex,name);
    if(id==0) { charStatus.setText("That name was rejected. Names are 1-20 characters."); return; }
    if(saveRoster()) { loadRoster(); refreshCharacterSelect(); charStatus.setText("Created "+name+"."); }
   }).setNegativeButton("Cancel",null).show();
 }
 private void showRenameDialog(CharacterSelect.Entry entry) {
  if(!nativeReady) { charStatus.setText("Character profiles need the native library."); return; }
  final EditText nameInput=new EditText(this); nameInput.setText(entry.name);
  new AlertDialog.Builder(this).setTitle("Rename "+entry.name).setView(nameInput)
   .setPositiveButton("Rename",(d,w)->{
    String name=nameInput.getText().toString().trim();
    if(!profileRename(entry.id,name)) { charStatus.setText("That name was rejected. Names are 1-20 characters."); return; }
    if(saveRoster()) { loadRoster(); refreshCharacterSelect(); charStatus.setText("Renamed to "+name+". Progression is unchanged."); }
   }).setNegativeButton("Cancel",null).show();
 }
 // D18 (hardware 2026-12-11): the Continue slot dialog ignored gamepad
 // A. The dialog window never reaches dispatchKeyEvent above, so lobby
 // dialogs take the pad's Confirm and Back here (MenuControls.DialogPad
 // has the press/release rule). Keyboard and touch keep the framework
 // path: only gamepad events are handled.
 private void padDialog(AlertDialog dialog) {
  hatNavigate(dialog);
  final MenuControls.DialogPad pad=new MenuControls.DialogPad();
  dialog.setOnKeyListener((d,code,e)->{
   if(controllers==null || !Controllers.gamepad(InputDevice.getDevice(e.getDeviceId()))) return false;
   int act=pad.key(e.getDeviceId(),code,e.getAction()==KeyEvent.ACTION_DOWN,e.getRepeatCount(),code==controllers.keyCodeFor(e.getDeviceId(),"Confirm"),controllers.isBackKey(e.getDeviceId(),code));
   if(act==MenuControls.DialogPad.ACTIVATE) activateFocused(dialog);
   else if(act==MenuControls.DialogPad.BACK) dialog.cancel();
   return act!=MenuControls.DialogPad.NONE;
  });
 }
 // A list row acts only when it shows as selected; with no selection the
 // first press selects row 1, so nothing is picked unseen.
 private static void activateFocused(AlertDialog dialog) {
  android.widget.ListView list=dialog.getListView();
  if(list!=null && list.hasFocus() && list.getCount()>0) {
   int pos=list.getSelectedItemPosition();
   if(pos==android.widget.AdapterView.INVALID_POSITION) { list.setSelection(0); return; }
   list.performItemClick(list.getSelectedView(),pos,list.getItemIdAtPosition(pos));
   return;
  }
  View focus=dialog.getCurrentFocus();
  if(focus!=null) focus.performClick();
 }
 // Session 0.1.51 finding 1: an AlertDialog is its own window, so the
 // lobby's hat path (dispatchGenericMotionEvent below) never sees D-pad
 // hat motion while one is up, and the framework did not move focus for
 // it either: only the stick stepped between Cancel and Start new game.
 // The listener sits on the buttons because joystick motion goes to the
 // focused view first. A hat step moves focus and is consumed, so a
 // framework-synthesized D-pad key cannot step a second time; stick
 // motion is left alone and keeps the framework path.
 private static void hatNavigate(AlertDialog dialog) {
  final MenuNavigation horizontal=new MenuNavigation(),vertical=new MenuNavigation();
  View.OnGenericMotionListener listener=(v,e)->{
   if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK) || e.getAction()!=MotionEvent.ACTION_MOVE) return false;
   long now=SystemClock.uptimeMillis();
   int x=horizontal.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_X),0f,now);
   int y=vertical.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_Y),0f,now);
   if(x==0 && y==0) return Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_X))>.5f || Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_Y))>.5f; // a held hat stays consumed
   View next=x<0?v.focusSearch(View.FOCUS_LEFT):x>0?v.focusSearch(View.FOCUS_RIGHT):y<0?v.focusSearch(View.FOCUS_UP):v.focusSearch(View.FOCUS_DOWN);
   if(next!=null) next.requestFocus();
   return true;
  };
  for(int which:new int[]{AlertDialog.BUTTON_NEGATIVE,AlertDialog.BUTTON_POSITIVE,AlertDialog.BUTTON_NEUTRAL}) { Button b=dialog.getButton(which); if(b!=null) b.setOnGenericMotionListener(listener); }
  android.widget.ListView list=dialog.getListView();
  if(list!=null) list.setOnGenericMotionListener((v,e)->{
   if(!e.isFromSource(InputDevice.SOURCE_JOYSTICK) || e.getAction()!=MotionEvent.ACTION_MOVE) return false;
   long now=SystemClock.uptimeMillis();
   int y=vertical.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_Y),0f,now);
   if(y==0) return Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_Y))>.5f;
   int count=list.getCount();
   if(count<=0) return true;
   int pos=list.getSelectedItemPosition();
   int next=pos==android.widget.AdapterView.INVALID_POSITION?(y>0?0:count-1):Math.max(0,Math.min(count-1,pos+y));
   list.setSelection(next);
   return true;
  });
 }
 // Destructive dialogs share the new-game treatment: Cancel holds
 // initial focus and the D-pad hat steps between buttons, so a stray
 // Confirm or a hat-only pad can never land on the destructive choice
 // by default (title/lobby refinement 2026-12-09).
 private void showReleaseSlotDialog(int p) {
  AlertDialog dialog=new AlertDialog.Builder(this).setMessage("Release P"+(p+1)+"'s reserved player identity? That controller must join again as a new player.")
   .setPositiveButton("Release",(d,w)->{ controllers.feedback.stop(p); controllers.assignments.release(p); controllers.latest[p]="Waiting..."; schedule(); }).setNegativeButton("Cancel",null).create();
  dialog.show();
  padDialog(dialog);
  Button cancel=dialog.getButton(AlertDialog.BUTTON_NEGATIVE);
  if(cancel!=null) cancel.requestFocus();
 }
 private void showDeleteDialog(CharacterSelect.Entry entry) {
  if(!nativeReady) { charStatus.setText("Character profiles need the native library."); return; }
  int at=select.slotOf(entry.id);
  String message="Delete "+entry.name+"? Level, loadout, and mastery are lost. This cannot be undone."+(at>=0?" P"+(at+1)+" is playing this character.":"");
  AlertDialog dialog=new AlertDialog.Builder(this).setMessage(message)
   .setPositiveButton("Delete",(d,w)->{
    if(!profileDelete(entry.id,true)) { charStatus.setText("That profile could not be deleted."); return; }
    if(saveRoster()) { loadRoster(); refreshCharacterSelect(); charStatus.setText("Deleted "+entry.name+"."); }
   }).setNegativeButton("Cancel",null).create();
  dialog.show();
  padDialog(dialog);
  Button cancel=dialog.getButton(AlertDialog.BUTTON_NEGATIVE);
  if(cancel!=null) cancel.requestFocus();
 }
 private MigrationDriver.Store profileStore() {
  return new MigrationDriver.Store() {
   public boolean contains(String key) { return getSharedPreferences("profiles",MODE_PRIVATE).contains(key); }
   public String get(String key) {
    String value=getSharedPreferences("profiles",MODE_PRIVATE).getString(key,null);
    if(value==null) return null;
    try { return new String(android.util.Base64.decode(value,android.util.Base64.NO_WRAP),java.nio.charset.StandardCharsets.UTF_8); }
    catch(IllegalArgumentException bad) { return null; }
   }
   public boolean putBatch(Map<String,String> writes,List<String> removals) {
    // A-C1: ONE Editor commit() per batch. Never separate applies.
    android.content.SharedPreferences.Editor editor=getSharedPreferences("profiles",MODE_PRIVATE).edit();
    for(Map.Entry<String,String> w:writes.entrySet()) editor.putString(w.getKey(),android.util.Base64.encodeToString(w.getValue().getBytes(java.nio.charset.StandardCharsets.UTF_8),android.util.Base64.NO_WRAP));
    for(String key:removals) editor.remove(key);
    return editor.commit();
   }
  };
 }
 private MigrationDriver.NativeSteps nativeSteps() {
  return new MigrationDriver.NativeSteps() {
   public String propose(byte[] levels,byte[] loadouts,byte[] mastery) { return migrationPropose(levels,loadouts,mastery); }
   public String confirm(byte[] levels,byte[] loadouts,byte[] mastery,String confirmations,byte[] roster) { return migrationConfirm(levels,loadouts,mastery,confirmations,roster); }
   public String prepare(String bundle,MigrationDriver.Snapshot snapshot) { return migrationPrepare(bundle,snapshot.roster,snapshot.journal,snapshot.backup,snapshot.applied,snapshot.mask); }
   public String commit(String bundle,MigrationDriver.Snapshot snapshot) { return migrationCommit(bundle,snapshot.roster,snapshot.journal,snapshot.backup,snapshot.applied,snapshot.mask); }
   public String recover(MigrationDriver.Snapshot snapshot) { return migrationRecover(snapshot.roster,snapshot.journal,snapshot.backup,snapshot.applied,snapshot.mask); }
   public boolean verify(String bundle,String roster,String applied,boolean journalPresent) { return migrationVerify(bundle,roster,applied,journalPresent); }
  };
 }
 private void showMigrationDialog() {
  if(!nativeReady) { charStatus.setText("Migration needs the native library."); return; }
  String checkpoint=getSharedPreferences("market-campaign",MODE_PRIVATE).contains("opening")?"market-campaign":"arena-checkpoint";
  final byte[] levels=readPrefsBytes(checkpoint,"levels");
  final byte[] loadouts=readPrefsBytes(checkpoint,"loadouts");
  final byte[] mastery=readPrefsBytes(checkpoint,"mastery");
  MigrationDriver.Proposal proposal=MigrationDriver.propose(nativeSteps(),levels,loadouts,mastery);
  if(proposal==null) { charStatus.setText("No migratable legacy save was found in "+checkpoint+"."); return; }
  String[] names=new String[proposal.slots.size()];
  final boolean[] checked=new boolean[proposal.slots.size()];
  for(int i=0;i<names.length;i++) {
   MigrationDriver.SlotProposal slot=proposal.slots.get(i);
   names[i]=slot.name+", Lv "+slot.level+", "+slot.bossWins+" boss wins";
   checked[i]=true;
  }
  AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Migrate legacy save")
   .setMultiChoiceItems(names,checked,(d,w,on)->checked[w]=on)
   .setPositiveButton("Migrate checked",(d,w)->{
    MigrationDriver.Confirmation[] confirmations=new MigrationDriver.Confirmation[12];
    for(int i=0;i<12;i++) confirmations[i]=new MigrationDriver.Confirmation(i<checked.length && checked[i],-1,null);
    MigrationDriver.Result result=MigrationDriver.run(profileStore(),nativeSteps(),levels,loadouts,mastery,readPrefsBytes("profiles","roster"),confirmations);
    charStatus.setText(result.message);
    loadRoster(); refreshCharacterSelect();
   }).setNegativeButton("Cancel",null).create();
  dialog.show(); padDialog(dialog);
  Button cancel=dialog.getButton(AlertDialog.BUTTON_NEGATIVE);
  if(cancel!=null) cancel.requestFocus(); // menus depth 4: migration rewrites saves, so Cancel holds initial focus like the other destructive dialogs
 }
 private boolean focusIn(View ancestor) { View v=getCurrentFocus(); while(v!=null) { if(v==ancestor) return true; android.view.ViewParent p=v.getParent(); if(!(p instanceof View)) return false; v=(View)p; } return false; }
 // N-4: a focused reclaim button carries the "reclaim:<slot>" tag set at creation; the dispatch pre-check below arms from it without joining.
 private boolean isReclaimButton(View v) { return v instanceof Button && v.getTag() instanceof String && ((String)v.getTag()).startsWith("reclaim:"); }
 private void focusCharacterButton(int slot) { String want="P"+(slot+1)+" Change"; for(int i=0;i<charSelect.getChildCount();i++) { View child=charSelect.getChildAt(i); if(child instanceof Button && want.equals(((Button)child).getText().toString())) { child.requestFocus(); return; } } }
 // Lobby focus movement (F2): move Android focus one step in the given
 // direction, or onto Continue when nothing holds focus yet. Focus search
 // only traverses visible views, so the diagnostics rows are reachable
 // exactly when the panel is open, and hidden rows are never landed on.
 private void moveLobbyFocus(int direction) {
  if(direction==0) return;
  lastLobbyMoveAt=android.os.SystemClock.uptimeMillis();
  View focus=getCurrentFocus();
  if(focus==null) { Button primary=(continueButton!=null && continueButton.getVisibility()==View.VISIBLE)?continueButton:newGameButton; if(primary!=null) primary.requestFocus(); return; }
  View next=focus.focusSearch(direction<0?View.FOCUS_UP:View.FOCUS_DOWN);
  if(next!=null) next.requestFocus();
 }
 @Override public boolean dispatchKeyEvent(KeyEvent e) {
  if(controllers!=null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Pause") && controllers.assignments.slot(e.getDeviceId())>=0) { startArena(); return true; }
  // Character select by controller: D-pad left/right on a joined
  // controller cycles ONLY its own slot's selection (input ownership is
  // enforced by CharacterSelect). Cycling moved from up/down (Phase F)
  // to left/right because up/down now move lobby focus (Batch B/A9):
  // up/down cycling would trap focus inside the character list.
  // Reclaim and remap capture take precedence; unassigned devices fall
  // through to join handling. A focused SeekBar keeps left/right.
  if(nativeReady && controllers!=null && controllers.reclaim<0 && controllers.binding==null && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && (e.getKeyCode()==KeyEvent.KEYCODE_DPAD_LEFT || e.getKeyCode()==KeyEvent.KEYCODE_DPAD_RIGHT) && !(getCurrentFocus() instanceof SeekBar)) {
   int slot=controllers.assignments.slot(e.getDeviceId());
   if(slot>=0 && select.cycle(slot,slot,e.getKeyCode()==KeyEvent.KEYCODE_DPAD_LEFT?-1:1)) { boolean wasInList=focusIn(charSelect); CharacterSelect.Entry cycled=select.find(select.profileAt(slot)); charStatus.setText(LobbyRows.profileAssigned(slot,cycled==null?null:cycled.name)); refreshCharacterSelect(); if(wasInList) focusCharacterButton(slot); controllers.key(e); return true; }
  }
  // Lobby focus navigation (F2): D-pad up/down moves focus explicitly
  // through the shared MenuNavigation, so a hat press and its synthesized
  // D-pad key step exactly once. The framework path (super, below) never
  // moved focus for gamepad D-pad events, and the hat path never reached
  // it at all (Controllers.motion consumes joystick motion). Focus
  // movement needs no joined slot: moving focus assigns nothing, and an
  // unjoined pad can navigate to a button and join with X on it. Both
  // DOWN and UP feed the nav state: without the release the nav latches
  // the direction and the next press in the same direction never steps.
  // A duplicate or repeat step is still consumed here, so it cannot fall
  // through and move focus a second time. Reclaim and remap capture take
  // precedence, like the Confirm/Dodge block below: a D-pad press during
  // a capture must reach controllers.key, never move focus.
  if(controllers!=null && controllers.reclaim<0 && controllers.binding==null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && (e.getKeyCode()==KeyEvent.KEYCODE_DPAD_UP || e.getKeyCode()==KeyEvent.KEYCODE_DPAD_DOWN)) {
   int step=lobbyNav.key(e.getDeviceId(),e.getKeyCode()==KeyEvent.KEYCODE_DPAD_UP?-1:1,e.getAction()==KeyEvent.ACTION_DOWN,android.os.SystemClock.uptimeMillis());
   if(step!=0) moveLobbyFocus(step);
   return true;
  }
  // Lobby focus navigation (Batch B/A9): Confirm activates the focused
  // control, Dodge closes the settings panel. Reclaim and remap capture
  // take precedence; unassigned devices fall through to join handling.
  // Menus depth 3: Back closes an open drawer for any pad, joined
  // or not; focus navigation needs no joined slot, so escaping a
  // drawer must not either. The unjoined press is consumed here
  // without controllers.key, so closing a drawer never joins.
  if(controllers!=null && controllers.reclaim<0 && controllers.binding==null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && controllers.isBackKey(e.getDeviceId(),e.getKeyCode())) {
   boolean joined=controllers.assignments.slot(e.getDeviceId())>=0;
   if(diagnostics!=null && diagnostics.getVisibility()==View.VISIBLE) { if(joined) controllers.key(e); diagnostics.setVisibility(View.GONE); if(settingsButton!=null) settingsButton.requestFocus(); return true; }
   if(partyDrawer!=null && partyDrawer.getVisibility()==View.VISIBLE) { if(joined) controllers.key(e); partyDrawer.setVisibility(View.GONE); if(partyButton!=null) partyButton.requestFocus(); return true; }
   if(extrasDrawer!=null && extrasDrawer.getVisibility()==View.VISIBLE) { if(joined) controllers.key(e); extrasDrawer.setVisibility(View.GONE); if(extrasButton!=null) extrasButton.requestFocus(); return true; }
  }
  if(controllers!=null && controllers.reclaim<0 && controllers.binding==null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && controllers.assignments.slot(e.getDeviceId())>=0) {
   if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Confirm")) { View focus=getCurrentFocus(); if(focus!=null && focus.isFocusable()) { controllers.key(e); if(MenuControls.confirmAfterMove(lastLobbyMoveAt,android.os.SystemClock.uptimeMillis())) focus.performClick(); return true; } } // menus depth 4: a Confirm inside the nav window after a focus move would activate the newly focused control unread
  }
  // N-4 (G-065): an unassigned pad's Confirm on a focused reclaim button arms the reclaim WITHOUT joining, like the pause-panel pre-check in GameActivity: controllers.key(e) below would join it to a fresh slot first, and a device holding a slot can never answer the reclaim it just armed. The click arms via armReclaim (which refuses a held or never-reserved slot, so a stale click after a completed reclaim is a no-op); the press is consumed here so key() never sees it. Other buttons keep the join-then-click path: an unjoined pad joins with X on Continue.
  if(controllers!=null && controllers.reclaim<0 && controllers.binding==null && Controllers.gamepad(InputDevice.getDevice(e.getDeviceId())) && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Confirm") && controllers.assignments.slot(e.getDeviceId())<0 && isReclaimButton(getCurrentFocus())) { if(MenuControls.confirmAfterMove(lastLobbyMoveAt,android.os.SystemClock.uptimeMillis())) getCurrentFocus().performClick(); return true; }
  // Controllers.key() returns true for every gamepad event, so the
  // default dispatch (D-pad focus movement, DPAD_CENTER clicks, SeekBar
  // adjustment) must run explicitly or lobby focus never moves.
  boolean handled=controllers.key(e);
  return handled | super.dispatchKeyEvent(e);
 }
 @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
  // Lobby focus navigation (F2): the hat/stick vertical axis moves focus
  // through the same shared MenuNavigation as the D-pad keys, before
  // Controllers.motion consumes the event. Without this, hat D-pad input
  // never reaches any focus path: motion() returns true for joystick
  // sources, so the framework fallback below never runs for it. Reclaim
  // and remap capture take precedence, as for the D-pad keys.
  if(controllers!=null && controllers.reclaim<0 && controllers.binding==null && e.isFromSource(InputDevice.SOURCE_JOYSTICK)) {
   InputDevice d=InputDevice.getDevice(e.getDeviceId());
   if(d!=null && Controllers.gamepad(d)) {
    int step=lobbyNav.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_Y),e.getAxisValue(MotionEvent.AXIS_Y),android.os.SystemClock.uptimeMillis());
    if(step!=0) moveLobbyFocus(step);
   }
  }
  return controllers.motion(e) || super.dispatchGenericMotionEvent(e);
 }
 @Override protected void onSaveInstanceState(Bundle out) {
  super.onSaveInstanceState(out);
  out.putStringArray("identities",controllers.assignments.identities.clone());
  out.putIntArray("devices",controllers.assignments.devices.clone());
  out.putStringArrayList("ambiguous",new ArrayList<>(controllers.ambiguous));
  out.putBoolean("session",session);
  out.putBoolean("crewEnabled",crewEnabled);
  out.putBoolean("secondWindEnabled",secondWindEnabled);
  out.putLongArray("profileBindings",select.bindings());
  out.putLong("hostProfile",select.hostProfile());
 }
 @Override protected void onActivityResult(int request,int result,Intent data) {
  super.onActivityResult(request,result,data);
  if(request!=701 || result!=RESULT_OK || data==null) return;
  String[] identities=data.getStringArrayExtra("identities"); int[] ids=data.getIntArrayExtra("devices");
  if(identities==null || ids==null || identities.length!=Assignments.LIMIT || ids.length!=Assignments.LIMIT) return;
  for(int p=0;p<Assignments.LIMIT;p++) { controllers.assignments.identities[p]=identities[p]; InputDevice d=ids[p]>=0?InputDevice.getDevice(ids[p]):null; controllers.assignments.devices[p]=d!=null && Controllers.identity(d).equals(identities[p])?ids[p]:-1; }
  ArrayList<String> ambiguous=data.getStringArrayListExtra("ambiguous"); if(ambiguous!=null) controllers.ambiguous.addAll(ambiguous); controllers.clearInput();
  loadRoster(); refreshCharacterSelect();
 }
 @Override protected void onResume() { super.onResume(); immersiveLobby(); controllers.reloadProfiles(); controllers.start(); refresh(); }
 @Override protected void onPause() { controllers.close(); handler.removeCallbacks(render); pending=false; super.onPause(); }
 @Override protected void onDestroy() { handler.removeCallbacksAndMessages(null); super.onDestroy(); }
 @Override public void onWindowFocusChanged(boolean focus) { super.onWindowFocusChanged(focus); if(focus) immersiveLobby(); else if(controllers!=null) { controllers.feedback.stopAll(); controllers.clearInput(); } }
}
