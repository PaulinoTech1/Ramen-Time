package com.ramentime.game.controllers;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.hardware.input.InputManager;
import android.opengl.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** Native arena owner; input runs on UI thread, simulation and GL on render thread. */
public final class GameActivity extends Activity implements GLSurfaceView.Renderer {
 private final boolean[] menuUpHeld=new boolean[12],menuDownHeld=new boolean[12],menuLeftHeld=new boolean[12],menuRightHeld=new boolean[12];
 private final int[] touchMenuNav=new int[12];
 private volatile int counterPanel;
 private volatile boolean counterBackRequested;
 private native int counterPanel();
 private native boolean backToCounter();
 private native boolean focusCounterAction(int player,int shortcut);
 private native String counterMenuHint(int player);
 private volatile int counterShortcut;
 private volatile int counterShortcutActor;
 private boolean menuActive() { return inCounter || inBuilder || inChallenge || inCooking || inSoy || inFortune || (inOpening&&!walkingScene); }
 private void menuTouch(int command) {
  if(!focused) return;
  if(command>=GameHudView.PAUSE_PREVIOUS) {
   if(!MenuControls.touchPauseBarShown(paused,touchSlotAvailable(),pausePanel)) return;
   switch(command) {
    case GameHudView.PAUSE_PREVIOUS: movePauseSelection(-1); break;
    case GameHudView.PAUSE_NEXT: movePauseSelection(1); break;
    case GameHudView.PAUSE_SELECT: activatePauseSelection(); break;
    case GameHudView.PAUSE_BACK: backPause(); break;
   }
   refreshPauseHud();
   return;
  }
  if(command>=GameHudView.JOURNAL_PREVIOUS) {
   if(!paused || pausePanel!=2 || !touchSlotAvailable()) return;
   switch(command) {
    case GameHudView.JOURNAL_PREVIOUS: movePauseSelection(-1); break;
    case GameHudView.JOURNAL_NEXT: movePauseSelection(1); break;
    case GameHudView.JOURNAL_SELECT: toggleJournalQuest(); break;
    case GameHudView.JOURNAL_MAP:
     touchPlayer=true;
     publish();
     runJournalBridge(0);
     break;
    case GameHudView.JOURNAL_BACK: pausePanel=0; controllers.reclaim=-1; break;
   }
   refreshPauseHud();
   return;
  }
  if(command>=GameHudView.MAP_PREVIOUS) {
   if(paused || !mapOpen() || mapOwner()!=0 || !touchSlotAvailable()) return;
   switch(command) {
    case GameHudView.MAP_PREVIOUS: mapCycle(0,-1); break;
    case GameHudView.MAP_NEXT: mapCycle(0,1); break;
    case GameHudView.MAP_OBJECTIVE: mapDestination(12); break;
    case GameHudView.MAP_CLOSE: toggleMapFor(0); break;
   }
   refreshPauseHud();
   return;
  }
  if(!MenuControls.menuTouchAllowed(touchSlotAvailable(),paused,menuActive())) return;
  if(command==2) { counterBackRequested=true; return; }
  if(command==3 || command==4) { counterShortcutActor=MenuControls.actor(controllers.assignments.devices); counterShortcut=command; return; }
  int actor=MenuControls.actor(controllers.assignments.devices);
  if(actor==0 && MenuControls.touchFallback(controllers.assignments.devices[0])) touchPlayer=true;
  publish();
  synchronized(inputLock) { if(command==0) pending[actor*STRIDE+4]=1; else touchMenuNav[actor]=command; }
  hudDirty=true;
 }
 private boolean graphicsProbe;
 // Boss Suite (Batch S0): suite mode is derived from the Intent
 // extra, which survives activity recreation, so rotation during
 // a suite session keeps suite mode. nativeLoaded gates the
 // exit-hygiene JNI in finish() when the native library failed to
 // load. suiteExitPosted keeps the stub-exit poll to one finish().
 private boolean bossSuite;
 private boolean nativeLoaded;
 private boolean suiteExitPosted;
 // Boss Suite best times (Batch S3): identity of the last results card augmented plus its displayed text (see suiteResultsDisplay). The frame loop re-polls the suite text every 10 frames, so the prefs read, compute, and write run once per new result; rotation rebuilds the Activity and recomputes from prefs plus the record fingerprint.
 private String lastSuiteResultKey;
 private String lastSuiteResultText;
 private volatile boolean renderFallback;
 private void rendererFailed(String reason) {
  android.util.Log.e("RamenGfx","Optimized renderer failed: "+reason);
  ready=false;
  if(!renderFallback) {renderFallback=true;runOnUiThread(()->{android.widget.Toast.makeText(this,"Renderer recovery: using the original OpenGL path",android.widget.Toast.LENGTH_LONG).show();if(surface!=null){surface.onPause();surface.onResume();}});}
  else runOnUiThread(()->hud.setText("Renderer could not recover. Return to the lobby and Continue.\n"+reason));
 }
 private final RenderBudget renderBudget=new RenderBudget();
 private final FramePacing framePacing=new FramePacing(new FramePacingBackend());
 // Pacing/GPU batch: ADPF PerformanceHintManager hint session + display
 // priority for the GL thread. The Android calls live in this backend so
 // FramePacing itself stays Android-free and host-testable; every backend
 // call is guarded inside FramePacing (any throw disables pacing and the
 // game continues exactly as before). The session is created in
 // onSurfaceCreated (GL thread, every re-creation) and closed in
 // onDestroy; deliberately NOT closed in onPause, because
 // onSurfaceCreated is not guaranteed on resume and a session that stops
 // reporting simply stops boosting.
 private final class FramePacingBackend implements FramePacing.Backend {
  private android.os.PerformanceHintManager.Session session;
  public void setThreadPriority() { android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_DISPLAY); }
  public void createSession(int threadId,long targetNanos) {
   if(android.os.Build.VERSION.SDK_INT<31) return;
   android.os.PerformanceHintManager manager=getSystemService(android.os.PerformanceHintManager.class);
   if(manager==null) return;
   session=manager.createHintSession(new int[]{threadId},targetNanos);
  }
  // The SDK_INT>=31 guards below are the codebase guard idiom (cf.
  // Controllers.java, AndroidFeedback.java) and what lint needs: minSdk
  // is 29, so the Session calls are NewApi errors without them. They are
  // runtime-redundant (the session is null below API 31, since
  // createSession returns early), but they state the API floor at the
  // call site instead of relying on the null check to carry it.
  public void updateTarget(long targetNanos) { if(android.os.Build.VERSION.SDK_INT>=31 && session!=null) session.updateTargetWorkDuration(targetNanos); }
  public void report(long actualNanos) { if(android.os.Build.VERSION.SDK_INT>=31 && session!=null) session.reportActualWorkDuration(actualNanos); }
  public void closeSession() { if(android.os.Build.VERSION.SDK_INT>=31 && session!=null) { try { session.close(); } catch(RuntimeException ignored) {} finally { session=null; } } }
 }
 private boolean framePump;
 private long thermalSampleAt=-10000;
 private float lastHeadroom=Float.NaN;
 private int appliedCap=-1,hintedFps;
 private android.os.PowerManager power;
 private final android.os.PowerManager.OnThermalStatusChangedListener thermalListener=status->applyThermal(status,lastHeadroom);
 private final Choreographer.FrameCallback renderTick=new Choreographer.FrameCallback() {
  public void doFrame(long time) {
   if(!framePump || (surface==null && vulkanSurface==null)) return;
   long now=android.os.SystemClock.uptimeMillis();
   if(now-thermalSampleAt>=10000) {
    thermalSampleAt=now;
    if(power!=null) {
     lastHeadroom=android.os.Build.VERSION.SDK_INT>=30?power.getThermalHeadroom(10):Float.NaN;
     applyThermal(power.getCurrentThermalStatus(),lastHeadroom);
    }
   }
   int fps=renderBudget.fps();
   android.view.SurfaceHolder activeHolder=surface!=null?surface.getHolder():(vulkanSurface!=null?vulkanSurface.getHolder():null);
   if(android.os.Build.VERSION.SDK_INT>=30 && hintedFps!=fps && activeHolder!=null && activeHolder.getSurface().isValid()) {
    activeHolder.getSurface().setFrameRate(fps,Surface.FRAME_RATE_COMPATIBILITY_DEFAULT); hintedFps=fps;
   }
   if(renderBudget.due(time)) requestFrame();
   Choreographer.getInstance().postFrameCallback(this);
  }
 };
 private void applyThermal(int status,float headroom) {
  renderBudget.thermal(status,headroom,android.os.SystemClock.uptimeMillis());
  int cap=renderBudget.heightCap();
  if(appliedCap!=cap) { appliedCap=cap; queueRenderEvent(()->setGraphicsBudget(cap)); }
  queueRenderEvent(()->setThermalState(status,headroom)); // Upscaler milestone 1: forward the existing thermal sample to the upscaler.
  android.util.Log.i("RamenThermal","status="+status+" headroom="+headroom+" fpsCap="+renderBudget.fps()+" heightCap="+cap);
  if(telemetryEnabled && telemetryStore!=null) { try { telemetryStore.append(TelemetryRecords.thermal(++telemetryThermalSeq,status,headroom,renderBudget.fps(),cap,System.currentTimeMillis())+"\n"); } catch(RuntimeException ignored) {} }
 }
 private native void setGraphicsBudget(int height);
 private native void setGraphicsProbeScene(int scene);
 private native void setGpuLoad(int load); // GPU timeline load test multiplier, probe launches only
 private native void setGraphicsMode(int mode);
 private Controllers controllers;
 private GLSurfaceView surface;
 private android.view.SurfaceView vulkanSurface; // Vulkan wiring Batch A: non-null only on the Vulkan surface path
 private android.os.HandlerThread renderThread;
 private android.os.Handler renderHandler;
 private volatile boolean vulkanActive;
 private int vulkanFrames, appVersionCode; // RenderBackendGuard: Vulkan frames since the session record was set; this app's versionCode
 private android.widget.FrameLayout rootLayout;
 private GameHudView hud;
 private PauseScrollView hudScroll;
 private TextView pauseFooter;
 private android.graphics.drawable.GradientDrawable pauseFooterPanel; // pinned pause footer (Large UI FAIL 2): the hints live outside the ScrollView so they are always on glass while paused.
 private HorizontalScrollView actionScroll;
 private LinearLayout touchWorldBar;
 private Button touchWorldMap,touchWorldJournal;
 private Button practiceGuard,practiceSkip;
 private LinearLayout touchCombatBar;
 private enum TouchCombatAction { GUARD, CHARGE, AIM }
 private boolean touchCombatGuard,touchCombatCharge,touchCombatAim;
 private int touchGuardPointers,touchChargePointers,touchAimPointer=-1; // touch depth 4: per-pointer held counts, lifting one finger never clears another finger's hold
 private float touchAimOriginX,touchAimOriginY,touchAimX,touchAimZ;
 private boolean touchPracticeGuard,touchPracticeSkip;
 private final int[] touchPracticePointers=new int[2]; // touch depth 5: practice holds count pointers like move/interact/combat
 private volatile boolean walkingScene;
 private final Object inputLock=new Object();
  // JNI frame contract (expansion Phase D): 12 players x 13 input floats
 // (stride 13, field order unchanged) and 12 x 10 snapshot floats + 19
 // globals (globals base 120). These sizes MUST match
 // gameplay/jni_contract.h (kFrameInputSize=156, kFrameSnapshotSize=139);
 // the native guard returns silently on mismatch. Phase E routes all
 // 12 slots; publish() fills every assigned slot.
 // STRIDE 13 since DualSense build 1 (index 11 lockToggle one-shot, 12 aimHold held); kFrameInputSize=156.
 static final int STRIDE=13;
 private final float[] pending=new float[12*STRIDE], controls=new float[12*STRIDE], snapshot=new float[139];
 private final boolean[] exploreKeyHeld=new boolean[12]; // the Explore key (L2) held: aim-hold in fights
 private int presence,collectPending;
 private final boolean[] interacting=new boolean[12];
 private final boolean[] interactLatched=new boolean[12]; // rising-edge latch: a Confirm tap shorter than one GL frame still reaches one native step
 private final boolean[] chargeButton=new boolean[12], chargeHeld=new boolean[12], triggerArmed={true,true,true,true,true,true,true,true,true,true,true,true};
 private volatile boolean restartPractice;
 private volatile boolean abandonSuiteFightRequested; // Batch S1: Back to Boss Select, consumed on the GL thread in onDrawFrame.
 private boolean touchPlayer;
 private long antidoteArmedAtMs; // touch antidote two-tap arm (MenuControls.antidoteTapArms)
 private long restArmMs,lobbyArmMs,exitArmMs; private Button restButton,lobbyButton,exitButton,antidoteButton; // two-tap arms for consequential bar buttons (MenuControls.confirmTap)
 private float touchX,touchZ;
 private int touchDirectionMask; // held touch-move buttons (LEFT=1, UP=2, DOWN=4, RIGHT=8); recomputed on release so one button cannot zero another held direction
 private final int[] touchDirectionPointers=new int[4]; private int touchInteractPointers,surfaceDragPointer=-1; // touch depth 4: multi-pointer held state and the one surface-drag pointer
 private final boolean[] guardHeld=new boolean[12]; // Guard (L1) is a held input; publish() copies it into pending slot 10 per player
 private final boolean[] exploreAxisHeld=new boolean[12]; // per-player left-trigger edge state for axis-only Explore (Stage C)
 private int mapHatDir=0; // last hat-X direction while the map is open (edge-triggered cycling, Stage C)
 private volatile boolean choiceModalCached=false; // last frame's choiceModalActive(), read by the input packer (GL thread write, UI thread read)
 private volatile DualSenseTriggers triggers; // USB-C DualSense R2 resistance; null until onResume
 private int triggerSlot=-1,triggerSlotFrames=60; // GL thread only
 // Pause-screen battery line (owner request 2026-12-08): each assigned player's
 // pad as reported by InputDevice.getBatteryState() (Android 12+; DualSense over
 // Bluetooth or USB reports it). A binder call per pad, so refreshed at most
 // every 2 s. Empty when no pad reports, and on Android 11 and older.
 private String batteryLineCache=""; private long batteryLineAtMs=-1;
 private String controllerBatteryLine() {
  if(android.os.Build.VERSION.SDK_INT<31) return "";
  long now=android.os.SystemClock.uptimeMillis();
  if(batteryLineAtMs>=0 && now-batteryLineAtMs<2000) return batteryLineCache;
  batteryLineAtMs=now;
  String[] entries=new String[Assignments.LIMIT];
  for(int p=0;p<Assignments.LIMIT;p++) {
   int id=controllers.assignments.devices[p]; if(id<0) continue;
   InputDevice d=InputDevice.getDevice(id); if(d==null) continue;
   try {
    android.hardware.BatteryState b=d.getBatteryState();
    if(b==null || !b.isPresent()) continue;
    entries[p]=ControllerBatteryText.entry(p,ControllerBatteryText.padName(d.getVendorId(),d.getProductId(),d.getName()),ControllerBatteryText.percent(b.getCapacity()),b.getStatus());
   } catch(RuntimeException e) { /* a pad vanishing mid-read just drops out of the line */ }
  }
  batteryLineCache=ControllerBatteryText.line(entries);
  return batteryLineCache;
 }
 private int dualSenseSlot() { for(int p=0;p<Assignments.LIMIT;p++) { int id=controllers.assignments.devices[p]; if(id<0) continue; InputDevice d=InputDevice.getDevice(id); if(d!=null && TriggerFeelPolicy.isDualSense(d.getVendorId(),d.getProductId())) return p; } return -1; }
 private volatile boolean fightActiveCached=false; // last frame's bossFightActive(), for the join-drain edge (Phase E) and the live-fight HUD cap in showHud (volatile: written on the GL thread, read on the UI thread)
 private int settingsSelection=0; // Settings panel row: indices are PauseMenu.SETTINGS_* (0 UI Scale, 1 Render Quality, 2 Reduced motion, 3 Hold to mash, 4 Auto-cross streets, 5 High contrast, 6 Cast Gameplay, 7 Reading voice, 8 Voice style, 9 Character voices, 10 Passive telemetry, 11 RAMEN QA LAB, 12 Field Manual, 13 Longer prompts)
 private int controllersSelection=0; // Controller Options panel row (D7): one per reclaimable reserved-disconnected slot, plus the final Open-controller-lobby row
 private int uiScale=1, renderQuality=1; // Display settings (0 Small/Performance, 1 Normal/Balanced, 2 Large/Automatic); persisted in the "display" prefs
 private volatile boolean focused=true,paused=false;
 private int pauseSelection=0,pausePanel=0; // pause menu: selection 0-9; panel 0 none, 1 character, 2 quests, 3 settings, 4 controllers, 5 QA Lab
 private boolean lastHudPaused=false; private int lastHudPausePanel=0; // pause-menu scroll state: entering pause or switching panels resets the scroll to the top (PauseScrollPolicy).
 private boolean restartArmed=false; // Restart fight needs a second Confirm while armed (Batch B/A2)
 private boolean returnArmed=false; // Return to Main Menu needs a second Confirm while armed (menus depth 2, same guard as Restart)
 private final MenuNavigation menuNavigation=new MenuNavigation();
 private final MenuNavigation menuNavigationX=new MenuNavigation(); // settings left/right adjust (menus depth 4)
 private long lastPauseMoveAt=-1; // rapid nav+confirm guard (menus depth 4)
 private final android.os.Handler mainHandler=new android.os.Handler(android.os.Looper.getMainLooper()); // delayed masked-impact replay (Batch B/A6)
 private List<JournalBridgePolicy.Target> journalTargets=null; // Batch C (R2): S2 cursor list, parsed from questJournalTargets() on journal-panel entry; the sim is frozen while paused, so the list is stable while paused.
 private int journalCursor=-1; // Batch C (R2): index into journalTargets, -1 when the list is empty.
 private boolean journalTargetsLoaded=false; // Batch C (R2): the cursor list is loaded for the current journal-panel visit.
 private boolean ready;
 private volatile boolean resetRequested=true;
 private volatile byte[] restoredFight,restoredOpening;
 private volatile boolean replayOpening,inOpening=true;
 // Phase 9 ramen counter: food tray + hunger, separate RTMEAL 1 record (Bundle/prefs key "meal").
 private volatile byte[] restoredMeal,restoredStory,restoredCat,restoredWeather,restoredCooking,restoredCustomer,restoredWorld,restoredWinter,restoredFortune,restoredChats,restoredQuests,restoredHospital;
 private volatile byte[] restoredProgress;
 private volatile byte[] restoredLevels,restoredLoadouts,restoredMastery;
 private volatile byte[] restoredProfiles; // Phase C: RTPROFILE roster, separate "profiles" prefs file.
 private volatile byte[] restoredCampaign,restoredCreditLog; // Phase H: RTCAMPAIGN record (checkpoint file) + RTAPPLIED credit log ("profiles" prefs).
 private volatile byte[] restoredClock,restoredStuggle,restoredTurtle,restoredMissRamen,restoredMissInterior,restoredTotalityWall,restoredWorcesterCommon,restoredUnionStation,restoredMechanicsHall,restoredHistoricalEasterEggs,restoredHistoricalMap,restoredBlackstoneCanal,restoredBancroftTower,restoredGreenHillPark,restoredAntiquarianSociety,restoredBettysExterior,restoredBettysInterior,restoredConvergence,restoredSouthbridgeNpcs,restoredHistoricalNpcs,restoredGear,restoredBrothWalkers,restoredNpcs,restoredNpcMemory,restoredTechnocopia,restoredKaedama,restoredWave3Lore,restoredWooBoxes,restoredRamenPassport,restoredBoss,restoredDomain;
 private volatile boolean openSoyRequested,inSoy;
 private volatile boolean openBowlBuilderRequested,inBuilder,inChallenge,inCooking;
 private native void beginProgressRestore();
 private native byte[] saveProgress();
 private native boolean restoreProgress(byte[] record);
 private native boolean openSoy();
 private native void beginLevelRestore();
 private native byte[] saveLevels();
 private native boolean restoreLevels(byte[] record);
 private native void beginLoadoutRestore();
 private native byte[] saveLoadouts();
 private native boolean restoreLoadouts(byte[] record);
 private native void beginMasteryRestore();
 private native byte[] saveMastery();
 private native boolean restoreMastery(byte[] record);
 private native void beginProfileRestore();
 private native byte[] saveProfiles();
 private native boolean restoreProfiles(byte[] record);
 private native void confirmProfilesCommitted();
 private native void beginCampaignRestore();
 private native byte[] saveCampaign();
 private native boolean restoreCampaign(byte[] record);
 private native void assignFreshCampaignId(long nonce);
 // Save slots + shop checkpoints (Boss design 2026-12-09): RTSLOT 1
 // record in the slot prefs file; canSaveNow refuses mid-fight saves;
 // applyCheckpointPlacement resumes Continue at the furthest valid
 // ramen-shop checkpoint.
 private native byte[] saveSlotMeta(int slot);
 private native boolean canSaveNow();
 private native String saveRefusalReason();
 private native String checkpointLabel();
 private native void applyCheckpointPlacement(int presence);
 private int saveSlot=0;
 private boolean campaignMode=false;
 private boolean continuePlacementPending=false;
 private String lastSaveRefusal=null;
 private native byte[] saveCreditLog();
 private native boolean restoreCreditLog(byte[] record);
 private native boolean bindSlotProfile(int slot,long id);
 private native boolean setHostProfile(long id);
 private native boolean choiceModalActive(); // Session 0.1.51 finding 1: a story/chat choice modal is open (D-pad hat drives its choices)
 private native boolean bossFightActive(); // join-deferral gate signal (Phase E)
 private native void beginClockRestore();
 private native byte[] saveClock();
 private native boolean restoreClock(byte[] record);
 private native void beginStuggleRestore();
 private native byte[] saveStuggle();
 private native boolean restoreStuggle(byte[] record);
 private native void beginTurtleRestore();
 private native byte[] saveTurtle();
 private native boolean restoreTurtle(byte[] record);
 private native void beginMissRamenRestore();
 private native byte[] saveMissRamen();
 private native boolean restoreMissRamen(byte[] record);
 private native void beginMissInteriorRestore();
 private native byte[] saveMissInterior();
 private native boolean restoreMissInterior(byte[] record);
 private native void beginTotalityWallRestore();
 private native byte[] saveTotalityWall();
 private native boolean restoreTotalityWall(byte[] record);
 private native void beginWorcesterCommonRestore();
 private native byte[] saveWorcesterCommon();
 private native boolean restoreWorcesterCommon(byte[] record);
 private native void beginUnionStationRestore();
 private native byte[] saveUnionStation();
 private native boolean restoreUnionStation(byte[] record);
 private native void beginMechanicsHallRestore();
 private native byte[] saveMechanicsHall();
 private native boolean restoreMechanicsHall(byte[] record);
 private native void beginBlackstoneCanalRestore();
 private native byte[] saveBlackstoneCanal();
 private native boolean restoreBlackstoneCanal(byte[] record);
 private native void beginBancroftTowerRestore();
 private native byte[] saveBancroftTower();
 private native boolean restoreBancroftTower(byte[] record);
 private native void beginGreenHillParkRestore();
 private native byte[] saveGreenHillPark();
 private native boolean restoreGreenHillPark(byte[] record);
 private native void beginAntiquarianSocietyRestore();
 private native byte[] saveAntiquarianSociety();
 private native boolean restoreAntiquarianSociety(byte[] record);
 private native void beginHistoricalEasterEggsRestore();
 private native byte[] saveHistoricalEasterEggs();
 private native boolean restoreHistoricalEasterEggs(byte[] record);
 private native void beginHistoricalMapRestore();
 private native byte[] saveHistoricalMap();
 private native boolean restoreHistoricalMap(byte[] record);
 private native void beginBettysExteriorRestore();
 private native byte[] saveBettysExterior();
 private native boolean restoreBettysExterior(byte[] record);
 private native void beginBettysInteriorRestore();
 private native byte[] saveBettysInterior();
 private native boolean restoreBettysInterior(byte[] record);
 private native void beginSouthbridgeNpcsRestore();
 private native byte[] saveSouthbridgeNpcs();
 private native boolean restoreSouthbridgeNpcs(byte[] record);
 private native void beginHistoricalNpcsRestore();
 private native byte[] saveHistoricalNpcs();
 private native boolean restoreHistoricalNpcs(byte[] record);
 private native void beginGearRestore(); // the gear slot (pressure_suit.h), RTGEAR 1
 private native byte[] saveGear();
 private native boolean restoreGear(byte[] record);
 private native void beginConvergenceRestore();
 private native byte[] saveConvergence();
 private native boolean restoreConvergence(byte[] record);
 private native void beginBrothWalkersRestore();
 private native byte[] saveBrothWalkers();
 private native boolean restoreBrothWalkers(byte[] record);
 private native void beginNpcRestore();
 private native byte[] saveNpcs();
 private native boolean restoreNpcs(byte[] record);
 private native void beginNpcMemoryRestore();
 private native byte[] saveNpcMemory();
 private native boolean restoreNpcMemory(byte[] record);
 private native void beginTechnocopiaRestore();
 private native byte[] saveTechnocopia();
 private native boolean restoreTechnocopia(byte[] record);
 private native void beginKaedamaRestore();
 private native byte[] saveKaedama();
 private native boolean restoreKaedama(byte[] record);
 private native void beginWave3LoreRestore();
 private native byte[] saveWave3Lore();
 private native boolean restoreWave3Lore(byte[] record);
 private native void beginWooBoxesRestore();
 private native byte[] saveWooBoxes();
 private native boolean restoreWooBoxes(byte[] record);
 private native void beginRamenPassportRestore();
 private native byte[] saveRamenPassport();
 private native boolean restoreRamenPassport(byte[] record);
 private native void beginBossRestore();
 private native byte[] saveBossProgress();
 private native boolean restoreBossProgress(byte[] record);
 private native void beginDomainRestore();
 private native byte[] saveDomain();
 private native boolean restoreDomain(byte[] record);
 private native boolean openBowlBuilder();
 private native int bowlBuilderStatus();
 private native String bowlBuilderText(int players);
 private native int pressureChallengeStatus();
 private native String pressureChallengeText();
 private native int cookingStatus();
 private native String cookingText(int players);
 private native byte[] saveCooking();
 private native void beginCookingRestore();
 private native boolean restoreCooking(byte[] data);
 private native byte[] saveCustomer();
 private native void beginCustomerRestore();
 private native boolean restoreCustomer(byte[] data);
 private native int progressStatus();
 private native String progressText(int players);
 private int lastProgressRevision,lastRunResult; private int autosaveFailures; private long autosaveNextRetryMs; // Save robustness 2: failed autosave commits retry with backoff; the watermark advances only on success
 private MusicController music;
 private CuePlayer cues;
 private final CueMixer.TextCueEdges textCueEdges=new CueMixer.TextCueEdges(); // audio-depth-4: text markers cue on appearance, not on every label change
 private VoiceSpeaker voice;
 // Option 1B Tensor G5 SRAM-resident NPC Social Brain (6.30 MiB INT8, <=4 Hz governor cap).
 // Owned by GameActivity like VoiceSpeaker/MusicController; fail-closed on non-Tensor devices.
 private NpcTpuBrain npcTpuBrain;
 private final float[] npcTpuInput=new float[NpcTpuBrain.INPUT_FLOATS];
 private final float[] npcTpuProsody=new float[]{1.0f,1.0f};
 private int npcTpuPollFrames;
 private native void setNpcTpuAvailable(boolean available);
 private native int pollNpcTpuRequest(int presence,long nowMs,float[] inputOut);
 private native boolean submitNpcTpuOutput(int speakerSlot,long nowMs,float[] logitsIn,float latencyMs);
 private native void npcTpuVoiceProsody(long nowMs,float[] out2);
 private native String npcTpuStatusText();
 // Pre-rendered video cutscenes (opening fight only): a TextureView +
 // MediaPlayer overlay owned by the Activity/main thread, following
 // the MusicController ownership pattern. Native owns the phase state
 // machine (videoPending); Java owns the player and the view. videoActive
 // is the GL-thread poll state (a request is live) and drives music
 // silence + cue suppression; the remaining fields are main-thread only
 // except videoPlayingId, which onResume reads to restart after
 // backgrounding.
 private android.view.TextureView videoView;
 private View videoBackdrop; // black plate behind the video, full window; a seam shows black instead of the fight
 private int videoFrameWidth=1280,videoFrameHeight=720; // both shipped cutscenes; the player overwrites this when it reports a size
 private int videoLayoutRetries;
 private android.media.MediaPlayer videoPlayer;
 private android.view.Surface videoSurface;
 private volatile boolean videoActive;
 private volatile int videoPlayingId;
 private int videoStartedId;
 private boolean videoReported,videoPrepared,videoStartPending,videoPausedForMenu,videoArmedComputed;
 private long lastVoiceSequence=-1,lastVoiceStop=-1;
 private int voicePollFrames;
 private String lastPauseSpoken=null; // pause-menu speech dedup: the last pause speakable spoken; cleared on every resume via updateRendering
 private int lastMusicScene=-1;
 private volatile boolean npcChatRequested;
 private native void beginChatRestore();
 private native byte[] saveChats();
 private native boolean restoreChats(byte[] data);
 private native void beginQuestRestore();
 private native byte[] saveQuests();
 private native boolean restoreQuests(byte[] data);
 private native void beginHospitalRestore();
 private native byte[] saveHospital();
 private native boolean restoreHospital(byte[] data);
 private native boolean openNpcChat(int players);
 private volatile boolean inFortune;
 private native void prepareFortuneRestore();
 private native byte[] mergeFortune(byte[] bundle,byte[] preference);
 private native void beginFortuneRestore();
 private native byte[] saveFortune();
 private native boolean restoreFortune(byte[] data);
 private native boolean fortuneActive();
 private native String fortuneText();
 private volatile boolean openWinterRequested;
 private native byte[] saveWinter();
 private native void beginWinterRestore();
 private native boolean restoreWinter(byte[] data);
 private native boolean openWinter(int players);
 private volatile boolean openCatRequested,catRefused;
 private volatile boolean profiling;
 private int upscaleMode; // Upscaler milestone 1: 0 Off, 1 GPU, 2 GPU+ML; debug only, never saved.
 private Button upscaleButton;
 private int profileCallbacks;
 private native void configureProfile(boolean enabled,boolean reset);
 private native void recordProfileFrame(long interval,long memory);
 private native String profileText();
 private native String profileJson();
 private native void configureTelemetry(boolean enabled); // Passive telemetry (P4): additive JNI, no frame-contract change.
 private native String telemetryDrain();
 private native String qaRunReplayOnce(String text); // RAMEN QA LAB (P5): additive JNI, scratch-state checks only; no frame-contract change.
 private native String qaCodecRoundTrip();
 private native void qaArmRenderProbe();
 private native String qaRenderProbeResult();
 private native int qaProbeScene();
 private String profileLabel(String label) { return profiling?label+profileText():label; }
 private volatile boolean exploreRequested,exploreRefused,inWorld;
 private native boolean beginExploration(int players);
 private native String exploreRefusalText();
 private native String counterRefusalText();
 private native String catRefusalText();
 private native String worldText(int players);
 private native boolean retreatAvailable();
 private native int chatCue();
 private native String voiceEvent(); // Voice milestone (C4): packed "<sequence>\n<stopSequence>\n<text>"
 private native String playerName(int slot);
 private native byte[] saveWorld();
 private native void beginWorldRestore();
 private native boolean restoreWorld(byte[] data);
 private native byte[] saveWeather();
 private native void beginWeatherRestore();
 private native boolean restoreWeather(byte[] data);
 private native String weatherText();
 private native byte[] saveCat();
 private native void beginCatRestore();
 private native boolean restoreCat(byte[] data);
 private native boolean openCat();
 private native byte[] saveStory();
 private native void beginStoryRestore();
 private native boolean restoreStory(byte[] data);
 private volatile boolean openCounterRequested,counterRefused,inCounter;
 private volatile long counterRefusedAtMs;
 private volatile boolean restRequested,restRefused;
 private native String restaurantText(int players);
 private native byte[] saveMeal();
 private native boolean restoreMeal(byte[] data);
 private native boolean openCounter();
 private native boolean restUntilMorning();
 private native void restartFight(int players);
 private native void restartRegionalFight(int players); // Batch S0, A7: additive; restartFight keeps its signature.
 private native void restartSuiteFight(int players); // Batch S1: additive; restarts the live suite fight through the guard-free helper.
 private native void abandonSuiteFight(); // Batch S1: additive; abandons the live suite fight back to the select screen.
 private native void enterBossSuite(); // Batch S1: idempotent suite entry (priming + preset install); the session reset is newCampaign/exitBossSuite.
 private native void clearBossSuiteStub(); // Batch S0 fix round (G1): campaign-entry clear of the native stub flag only; never resets the session, so the restore overlay and lobby bindings survive.
 private native void exitBossSuite(); // Batch S0 exit hygiene: resets the native session to defaults.
 private native boolean bossSuiteExitRequested(); // Batch S0 stub: the host Back edge asked to leave the suite.
 private native String bossSuiteText(); // Batch S1: the select list or results card, built native-side from kBossDefs.
 private native String openingText();
 private native boolean practiceRoosterActive();
 private native boolean openingPracticeActive();
 private native boolean touchCombatActive();
 private native String cinematicText();
 private native String tutorialCue();
 private android.widget.LinearLayout tutorialButtons;
 private String lastTutorialCue; private int lastTutorialPad,lastTutorialUiScale; private boolean lastTutorialHighContrast; // D9: the last tutorial-button inputs, compared field by field instead of a per-frame key string
 private native String placeText();
 private native boolean useAntidote(int player);
 private Button qtePrompt,worldPause,textToggle;
 private TextView gateBanner; private String gateBannerShown=""; // locked-gate announcement (GateLockBanner)
 private TextView xpPopup; // XP pop-up (Boss 2026-12-13): celebratory card lifted from the [[XP_POPUP]] marker block
 private String lastXpPopup="";
 private boolean xpDismissPending;
 private final Set<Long> xpDismissKeys=new HashSet<>();
 private native void dismissXpPopups();
 private String lastQteGlyphKey=""; // QTE glyph identity on the cue; the drawable is rebuilt only when it changes
 private PromptLabels.Glyph lastQteGlyph; // accessibility depth 5: live cue glyph/status, so applyUiScale can resize the cue mid-QTE
 private String lastCueStatus="";
 private final InputManager.InputDeviceListener touchpadDevices=new InputManager.InputDeviceListener() {
  @Override public void onInputDeviceAdded(int id) { updateTouchpadCapture(); }
  @Override public void onInputDeviceChanged(int id) { updateTouchpadCapture(); }
  @Override public void onInputDeviceRemoved(int id) { updateTouchpadCapture(); }
 };
 private long lastTouchpadMs=-1; // controller touchpad click debounce (TextHidePolicy.touchpadClickCounts)
 private boolean textHidden; // TextHidePolicy: Create (or the touch toggle) hides the passive text panel; not saved
 private boolean textToggleOffered; // last showHud offer verdict; the input path gates controller focus on it
 private boolean textToggleFocused; // controller focus sits on the toggle (D-pad focuses, Confirm activates); cleared when the offer ends or the toggle fires
 private String lastQte=""; private boolean lastQtePaused;
 // UI writes these under inputLock. A tap survives until a frame actually steps.
 private String touchCueKey="";
 private PromptLabels.TouchGesture touchCueGesture;
 private boolean touchCueHeld,touchCuePressed,touchCueCancelled;
 private int touchCuePointers; // touch depth 5: QTE hold counts pointers, one lift never clears another finger
 private volatile boolean genoSceneShown;
 private native int fightMaxHealth();
 private native int pickupDelta(int player); // Batch B/A8: the latest pickup's actual delta while fresh, else 0
 private native boolean domainActive(); // Stage B: Limitless Ajitama is live on the snapshot arena (pickups suppressed, throws limitless); additive JNI, the 156/139 frame contract is untouched.
 private native int eggCap(); // Stage B: the snapshot arena's egg cap (24 combat, 8 regional); additive JNI, the 156/139 frame contract is untouched.
 private native int videoRequest(); // Video cutscene: the pending video id (0 none, 1 Depths of Darkness, 2 Void); additive JNI, the 156/139 frame contract is untouched. Polled on the GL thread after frame().
 private native void videoEnded(int videoId,int reason); // Video cutscene: completion (0) / error (1); GL thread via queueEvent only; additive JNI, the 156/139 frame contract is untouched.
 private native void setVideoArmed(boolean armed); // Video cutscene: arm the video phase; direct on the GL thread (surface creation) or via queueEvent (resume); additive JNI, the 156/139 frame contract is untouched.
 private native void setSoloOptions(boolean crew,boolean secondWind); // PLAY-SOLO-1 (Phase 3): additive JNI, 156/139 frame contract untouched.
 private native int takeHungerGrowls(); // Hunger indicator: consume-on-read, after-fight bits 0..11 | reminder bits 12..23; poll once per frame on the GL thread
 private native int companionMask();
 private native int activeBossArenaCue();
 private native int tutorialHitCue();
 private native boolean staggerCueActive();
 private native void startTargetChallenge();
 private native String cycleBossModifier();
 private native void startFieldManual(int presence);
 private boolean soloCrewEnabled=true,soloSecondWindEnabled=false;
 private native int knownPauseFeatures();
 private native String characterText();
 private native String questJournalText();
 private native String questJournalTargets(); // Batch C (R2): S2 query, one "index,lifecycle,area,visited" line per visible journal entry; additive JNI, the 156/139 frame contract is untouched.
 private native boolean setActiveQuest(int quest); // Batch C (R2): pick the active quest; additive JNI, the 156/139 frame contract is untouched.
 private native boolean toggleActiveQuest(int quest); // G-1 Ruling 1 (Boss, 2026-11-18): Confirm-toggle; Confirm on the already-picked entry clears the pick. Separate JNI, never inside setActiveQuest, so the Map bridge cannot clear the pick it just set. Additive JNI, the 156/139 frame contract is untouched.
 private native void clearActiveQuest(); // Batch C (R2): clear the pick on Continue/restore; additive JNI, the 156/139 frame contract is untouched.
 private native boolean mapToggle(int player);
 private native int mapOwner();
 private native boolean mapCycle(int player,int direction);
 private native boolean mapOpen();
 private native String mapText();
 private native void mapDestination(int area);
 private native void setReducedMotion(boolean reduced);
 private native void setAccessibilityOptions(boolean reducedMotion,boolean autoCross,boolean holdToMash,boolean longerPrompts);
 private native boolean regionalActive();
 private native boolean openingArenaActive();
 private native String regionalBossName();
 private native void setRenderQuality(int quality);
 private native void setUpscaleMode(int mode);
 private native String upscaleText();
 private native void setThermalState(int status,float headroom);
 private native byte[] saveOpening();
 private native boolean restoreOpening(byte[] data);
 private native void startOpening(boolean afterOrder);
 private native void skipArrival();
 private long skipArrivalDownMs=0;
 private native void newCampaign();
 private String checkpointName="arena-checkpoint";
 private native byte[] saveArena();
 private native boolean restoreArena(byte[] data);
 private long last;
 private double accumulator;
 private int frames;
 private final FrameTiming frameTiming=new FrameTiming();
 private boolean telemetryEnabled=false; private TelemetryStore telemetryStore; private long telemetryTimingSeq,telemetryThermalSeq; // P4: opt-in, off by default; record sequences are per-kind.
 private final QaLabRunner qaLabRunner=new QaLabRunner(); private TelemetryStore qaLabStore; private long qaLabSeq; private int qaLabSelection=0; // P5: the Lab runs only on an explicit tap; no toggle, no prefs, no auto-run. The store is created lazily on the first check run, so opening the panel creates no files.
 private volatile boolean hudDirty=true;
 private String renderer="",lastCounterContent="",lastWorldContent="";
 // The world branch resets the HUD scroll when what is on screen changes.
 // While the map replaces the guide, that is the map text, not the guide
 // (whose clock line ticks): keying on the guide snapped a touch-scrolled
 // map back to the top every game minute (emulator touch pass 2026-12-09).
 private String shownMapText,lastWorldScrollKey="";
 private native boolean initialize();
 private native void resize(int w,int h);
 private native void resetArena();
 private native void frame(float[] input,int players,int collectMask,int steps,float[] output);
 private native boolean vulkanBackendSelected(); // Vulkan wiring Batch A: debug.ramen.vulkan_backend, asked once before surface creation
 private native boolean vulkanBackendActive();
 private native boolean vulkanSurfaceCreated(android.view.Surface surface);
 private native void vulkanSurfaceDestroyed();
 @Override public void onCreate(Bundle saved) {
  super.onCreate(saved);
  if(android.os.Build.VERSION.SDK_INT>=33) {
   getOnBackInvokedDispatcher().registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT,this::handleBackPress);
  }
  try { System.loadLibrary("ramentime"); nativeLoaded=true; }
  catch(UnsatisfiedLinkError e) { TextView error=new TextView(this); error.setText("Native arena library is missing. Build the game APK with -IncludeNative. Diagnostics remain available via Back."); setContentView(error); return; }
  graphicsProbe=getIntent().getBooleanExtra("gfxProbe",false); bossSuite=getIntent().getBooleanExtra("bossSuite",false); power=(android.os.PowerManager)getSystemService(POWER_SERVICE);
  soloCrewEnabled=getIntent().getBooleanExtra("crewEnabled",!graphicsProbe);
  soloSecondWindEnabled=getIntent().getBooleanExtra("secondWindEnabled",false);
  campaignMode=getIntent().getBooleanExtra("campaign",false);
  saveSlot=Math.max(0,Math.min(3,getIntent().getIntExtra("saveSlot",0)));
  checkpointName=campaignMode?"market-campaign-slot"+saveSlot:"arena-checkpoint";
  // Legacy migration (Boss-approved format extension): a pre-slot
  // campaign lives in "market-campaign". On first slot-0 entry its
  // records copy byte-identically into the slot file; the legacy file
  // is left untouched, and the RTSLOT record is written on first save.
  if(campaignMode && saveSlot==0 && !getIntent().getBooleanExtra("newGame",false)) { // never migrate into a slot the player just confirmed overwriting
   android.content.SharedPreferences slotPrefs=getSharedPreferences(checkpointName,MODE_PRIVATE);
   android.content.SharedPreferences legacyPrefs=getSharedPreferences("market-campaign",MODE_PRIVATE);
   if(slotPrefs.getAll().isEmpty() && !legacyPrefs.getAll().isEmpty()) {
    android.content.SharedPreferences.Editor migrate=slotPrefs.edit();
    for(java.util.Map.Entry<String,?> entry:legacyPrefs.getAll().entrySet()) {
     if(entry.getValue() instanceof String) migrate.putString(entry.getKey(),(String)entry.getValue());
     else if(entry.getValue() instanceof Boolean) migrate.putBoolean(entry.getKey(),(Boolean)entry.getValue());
    }
    if(!migrate.commit()) { TextView error=new TextView(this); error.setText("Saved campaign could not be migrated to its slot. Return to controllers and retry; your save is untouched."); setContentView(error); return; } // fail closed: playing on would save over the slot and orphan the legacy campaign
   }
  }
  boolean fresh=!bossSuite && !graphicsProbe && saved==null && getIntent().getBooleanExtra("newGame",false);
  continuePlacementPending=campaignMode && !fresh && !bossSuite && !graphicsProbe; // BOSS SUITE NO-CLEAR GUARD (B6 Layer 1): suite entry must NEVER run the newGame prefs clear below; the !bossSuite term makes that structural, even for an Intent that carries both extras.
  if(fresh) {
   // Slot 1 overwrite erases the legacy pre-slot file too: leaving
   // it would resurrect the erased campaign on the next Continue
   // (migration copies it back into the empty slot). Order matters
   // (save depth pass 2): clear the slot first, legacy second. If
   // the slot clear fails, the legacy campaign is still intact for
   // Continue; the old legacy-first order destroyed it and then
   // reported failure with the slot campaign still standing. If the
   // legacy clear fails after the slot cleared, the error stops
   // play and a retry re-clears both before anything can migrate.
   if(!getSharedPreferences(checkpointName,MODE_PRIVATE).edit().clear().commit()) { TextView error=new TextView(this); error.setText("New Game save could not be initialized. Return to controllers and retry."); setContentView(error); return; }
   if(saveSlot==0 && !getSharedPreferences("market-campaign",MODE_PRIVATE).edit().clear().commit()) { TextView error=new TextView(this); error.setText("New Game save could not be initialized. Return to controllers and retry."); setContentView(error); return; }
   newCampaign();
  }
  if(bossSuite && saved==null) newCampaign(); // Suite entry runs a fresh session WITHOUT clearing prefs: the campaign file is never opened for writing, and the checkpoint below reads from the always-empty prefs. The profiles reads below still run (read-only): the lobby character bindings resolve through the restored roster record.
  setSoloOptions(soloCrewEnabled && !graphicsProbe,soloSecondWindEnabled && !graphicsProbe);
  restoreSpilledRecords(saved);
  android.content.SharedPreferences checkpoint=getSharedPreferences(fresh||bossSuite?"new-game-empty":checkpointName,MODE_PRIVATE);
  restoredProgress=saved!=null?saved.getByteArray("progress"):null;
  if(restoredProgress==null) { try { String record=checkpoint.getString("progress",null); if(record!=null) restoredProgress=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredProgress=null; noteRejected("Save record could not be read (progress); using defaults"); } }
  restoredLevels=saved!=null?saved.getByteArray("levels"):null;
  if(restoredLevels==null) { try { String record=checkpoint.getString("levels",null); if(record!=null) restoredLevels=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredLevels=null; noteRejected("Save record could not be read (levels); using defaults"); } }
  restoredLoadouts=saved!=null?saved.getByteArray("loadouts"):null;
  if(restoredLoadouts==null) { try { String record=checkpoint.getString("loadouts",null); if(record!=null) restoredLoadouts=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredLoadouts=null; noteRejected("Save record could not be read (loadouts); using defaults"); } }
  restoredMastery=saved!=null?saved.getByteArray("mastery"):null;
  if(restoredMastery==null) { try { String record=checkpoint.getString("mastery",null); if(record!=null) restoredMastery=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredMastery=null; noteRejected("Save record could not be read (mastery); using defaults"); } }
  restoredProfiles=saved!=null?saved.getByteArray("profiles"):null;
  if(restoredProfiles==null) { try { String record=getSharedPreferences("profiles",MODE_PRIVATE).getString("roster",null); if(record!=null) restoredProfiles=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredProfiles=null; noteRejected("Save record could not be read (roster); using defaults"); } }
  restoredCampaign=saved!=null?saved.getByteArray("campaign"):null;
  if(restoredCampaign==null) { try { String record=checkpoint.getString("campaign",null); if(record!=null) restoredCampaign=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredCampaign=null; noteRejected("Save record could not be read (campaign); using defaults"); } }
  restoredCreditLog=saved!=null?saved.getByteArray("creditApplied"):null;
  if(restoredCreditLog==null) { try { String record=getSharedPreferences("profiles",MODE_PRIVATE).getString("creditApplied",null); if(record!=null) restoredCreditLog=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredCreditLog=null; noteRejected("Save record could not be read (creditApplied); using defaults"); } }
  restoredClock=saved!=null?saved.getByteArray("clock"):null;
  if(restoredClock==null) { try { String record=checkpoint.getString("clock",null); if(record!=null) restoredClock=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredClock=null; noteRejected("Save record could not be read (clock); using defaults"); } }
  restoredStuggle=saved!=null?saved.getByteArray("stuggle"):null;
  if(restoredStuggle==null) { try { String record=checkpoint.getString("stuggle",null); if(record!=null) restoredStuggle=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredStuggle=null; noteRejected("Save record could not be read (stuggle); using defaults"); } }
  restoredTurtle=saved!=null?saved.getByteArray("turtle"):null;
  if(restoredTurtle==null) { try { String record=checkpoint.getString("turtle",null); if(record!=null) restoredTurtle=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredTurtle=null; noteRejected("Save record could not be read (turtle); using defaults"); } }
  restoredMissRamen=saved!=null?saved.getByteArray("missRamen"):null;
  if(restoredMissRamen==null) { try { String record=checkpoint.getString("missRamen",null); if(record!=null) restoredMissRamen=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredMissRamen=null; noteRejected("Save record could not be read (missRamen); using defaults"); } }
  restoredMissInterior=saved!=null?saved.getByteArray("missInterior"):null;
  if(restoredMissInterior==null) { try { String record=checkpoint.getString("missInterior",null); if(record!=null) restoredMissInterior=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredMissInterior=null; noteRejected("Save record could not be read (missInterior); using defaults"); } }
  restoredTotalityWall=saved!=null?saved.getByteArray("totalityWall"):null;
  if(restoredTotalityWall==null) { try { String record=checkpoint.getString("totalityWall",null); if(record!=null) restoredTotalityWall=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredTotalityWall=null; noteRejected("Save record could not be read (totalityWall); using defaults"); } }
  restoredWorcesterCommon=saved!=null?saved.getByteArray("worcesterCommon"):null;
  restoredUnionStation=saved!=null?saved.getByteArray("unionStation"):null;
  if(restoredUnionStation==null) { try { String record=checkpoint.getString("unionStation",null); if(record!=null) restoredUnionStation=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredUnionStation=null; noteRejected("Save record could not be read (unionStation); using defaults"); } }
  restoredMechanicsHall=saved!=null?saved.getByteArray("mechanicsHall"):null;
  if(restoredMechanicsHall==null) { try { String record=checkpoint.getString("mechanicsHall",null); if(record!=null) restoredMechanicsHall=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredMechanicsHall=null; noteRejected("Save record could not be read (mechanicsHall); using defaults"); } }
  restoredBlackstoneCanal=saved!=null?saved.getByteArray("blackstoneCanal"):null;
  if(restoredBlackstoneCanal==null) { try { String record=checkpoint.getString("blackstoneCanal",null); if(record!=null) restoredBlackstoneCanal=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBlackstoneCanal=null; noteRejected("Save record could not be read (blackstoneCanal); using defaults"); } }
  restoredBancroftTower=saved!=null?saved.getByteArray("bancroftTower"):null;
  if(restoredBancroftTower==null) { try { String record=checkpoint.getString("bancroftTower",null); if(record!=null) restoredBancroftTower=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBancroftTower=null; noteRejected("Save record could not be read (bancroftTower); using defaults"); } }
  restoredGreenHillPark=saved!=null?saved.getByteArray("greenHillPark"):null;
  if(restoredGreenHillPark==null) { try { String record=checkpoint.getString("greenHillPark",null); if(record!=null) restoredGreenHillPark=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredGreenHillPark=null; noteRejected("Save record could not be read (greenHillPark); using defaults"); } }
  restoredAntiquarianSociety=saved!=null?saved.getByteArray("antiquarianSociety"):null;
  if(restoredAntiquarianSociety==null) { try { String record=checkpoint.getString("antiquarianSociety",null); if(record!=null) restoredAntiquarianSociety=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredAntiquarianSociety=null; noteRejected("Save record could not be read (antiquarianSociety); using defaults"); } }
  if(restoredWorcesterCommon==null) { try { String record=checkpoint.getString("worcesterCommon",null); if(record!=null) restoredWorcesterCommon=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredWorcesterCommon=null; noteRejected("Save record could not be read (worcesterCommon); using defaults"); } }
  restoredHistoricalEasterEggs=saved!=null?saved.getByteArray("historicalEasterEggs"):null;
  if(restoredHistoricalEasterEggs==null) { try { String record=checkpoint.getString("historicalEasterEggs",null); if(record!=null) restoredHistoricalEasterEggs=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredHistoricalEasterEggs=null; noteRejected("Save record could not be read (historicalEasterEggs); using defaults"); } }
  restoredHistoricalMap=saved!=null?saved.getByteArray("historicalMap"):null;
  if(restoredHistoricalMap==null) { try { String record=checkpoint.getString("historicalMap",null); if(record!=null) restoredHistoricalMap=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredHistoricalMap=null; noteRejected("Save record could not be read (historicalMap); using defaults"); } }
  restoredBettysExterior=saved!=null?saved.getByteArray("bettysExterior"):null;
  if(restoredBettysExterior==null) { try { String record=checkpoint.getString("bettysExterior",null); if(record!=null) restoredBettysExterior=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBettysExterior=null; noteRejected("Save record could not be read (bettysExterior); using defaults"); } }
  restoredBettysInterior=saved!=null?saved.getByteArray("bettysInterior"):null;
  if(restoredBettysInterior==null) { try { String record=checkpoint.getString("bettysInterior",null); if(record!=null) restoredBettysInterior=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBettysInterior=null; noteRejected("Save record could not be read (bettysInterior); using defaults"); } }
  restoredSouthbridgeNpcs=saved!=null?saved.getByteArray("southbridgeNpcs"):null;
  if(restoredSouthbridgeNpcs==null) { try { String record=checkpoint.getString("southbridgeNpcs",null); if(record!=null) restoredSouthbridgeNpcs=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredSouthbridgeNpcs=null; noteRejected("Save record could not be read (southbridgeNpcs); using defaults"); } }
  restoredHistoricalNpcs=saved!=null?saved.getByteArray("historicalNpcs"):null;
  if(restoredHistoricalNpcs==null) { try { String record=checkpoint.getString("historicalNpcs",null); if(record!=null) restoredHistoricalNpcs=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredHistoricalNpcs=null; noteRejected("Save record could not be read (historicalNpcs); using defaults"); } }
  restoredGear=saved!=null?saved.getByteArray("gear"):null;
  if(restoredGear==null) { try { String record=checkpoint.getString("gear",null); if(record!=null) restoredGear=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredGear=null; noteRejected("Save record could not be read (gear); using defaults"); } }
  restoredConvergence=saved!=null?saved.getByteArray("convergence"):null;
  if(restoredConvergence==null) { try { String record=checkpoint.getString("convergence",null); if(record!=null) restoredConvergence=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredConvergence=null; noteRejected("Save record could not be read (convergence); using defaults"); } }
  restoredBrothWalkers=saved!=null?saved.getByteArray("brothWalkers"):null;
  if(restoredBrothWalkers==null) { try { String record=checkpoint.getString("brothWalkers",null); if(record!=null) restoredBrothWalkers=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBrothWalkers=null; noteRejected("Save record could not be read (brothWalkers); using defaults"); } }
  restoredNpcs=saved!=null?saved.getByteArray("npcs"):null;
  if(restoredNpcs==null) { try { String record=checkpoint.getString("npcs",null); if(record!=null) restoredNpcs=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredNpcs=null; noteRejected("Save record could not be read (npcs); using defaults"); } }
  restoredNpcMemory=saved!=null?saved.getByteArray("npcMemory"):null;
  if(restoredNpcMemory==null) { try { String record=checkpoint.getString("npcMemory",null); if(record!=null) restoredNpcMemory=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredNpcMemory=null; noteRejected("Save record could not be read (npcMemory); using defaults"); } }
  restoredTechnocopia=saved!=null?saved.getByteArray("technocopia"):null;
  if(restoredTechnocopia==null) { try { String record=checkpoint.getString("technocopia",null); if(record!=null) restoredTechnocopia=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredTechnocopia=null; noteRejected("Save record could not be read (technocopia); using defaults"); } }
  restoredKaedama=saved!=null?saved.getByteArray("kaedama"):null;
  if(restoredKaedama==null) { try { String record=checkpoint.getString("kaedama",null); if(record!=null) restoredKaedama=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredKaedama=null; noteRejected("Save record could not be read (kaedama); using defaults"); } }
  restoredWave3Lore=saved!=null?saved.getByteArray("wave3Lore"):null;
  if(restoredWave3Lore==null) { try { String record=checkpoint.getString("wave3Lore",null); if(record!=null) restoredWave3Lore=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredWave3Lore=null; noteRejected("Save record could not be read (wave3Lore); using defaults"); } }
  restoredWooBoxes=saved!=null?saved.getByteArray("wooBoxes"):null;
  if(restoredWooBoxes==null) { try { String record=checkpoint.getString("wooBoxes",null); if(record!=null) restoredWooBoxes=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredWooBoxes=null; noteRejected("Save record could not be read (wooBoxes); using defaults"); } }
  restoredRamenPassport=saved!=null?saved.getByteArray("ramenPassport"):null;
  if(restoredRamenPassport==null) { try { String record=checkpoint.getString("ramenPassport",null); if(record!=null) restoredRamenPassport=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredRamenPassport=null; noteRejected("Save record could not be read (ramenPassport); using defaults"); } }
  restoredBoss=saved!=null?saved.getByteArray("boss"):null;
  if(restoredBoss==null) { try { String record=checkpoint.getString("boss",null); if(record!=null) restoredBoss=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredBoss=null; noteRejected("Save record could not be read (boss); using defaults"); } }
  restoredDomain=saved!=null?saved.getByteArray("domain"):null;
  if(restoredDomain==null) { try { String record=checkpoint.getString("domain",null); if(record!=null) restoredDomain=android.util.Base64.decode(record,android.util.Base64.NO_WRAP); } catch(IllegalArgumentException bad) { restoredDomain=null; noteRejected("Save record could not be read (domain); using defaults"); } }
  restoredFight=saved!=null?saved.getByteArray("fight"):null;
  if(restoredFight==null) {
   try { String text=checkpoint.getString("fight",null); if(text!=null) restoredFight=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredFight=null; noteRejected("Save record could not be read (fight); using defaults"); }
  }
  restoredOpening=saved!=null?saved.getByteArray("opening"):null;
  if(restoredOpening==null) {
   try { String text=checkpoint.getString("opening",null); if(text!=null) restoredOpening=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredOpening=null; noteRejected("Save record could not be read (opening); using defaults"); }
  }
  restoredMeal=saved!=null?saved.getByteArray("meal"):null;
  if(restoredMeal==null) {
   try { String text=checkpoint.getString("meal",null); if(text!=null) restoredMeal=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredMeal=null; noteRejected("Save record could not be read (meal); using defaults"); }
  }
  restoredStory=saved!=null?saved.getByteArray("story"):null;
  if(restoredStory==null) {
   try { String text=checkpoint.getString("story",null); if(text!=null) restoredStory=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredStory=null; noteRejected("Save record could not be read (story); using defaults"); }
  }
  restoredCat=saved!=null?saved.getByteArray("cat"):null;
  if(restoredCat==null) {
   try { String text=checkpoint.getString("cat",null); if(text!=null) restoredCat=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredCat=null; noteRejected("Save record could not be read (cat); using defaults"); }
  }
  restoredWeather=saved!=null?saved.getByteArray("weather"):null;
  if(restoredWeather==null) {
   try { String text=checkpoint.getString("weather",null); if(text!=null) restoredWeather=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredWeather=null; noteRejected("Save record could not be read (weather); using defaults"); }
  }
  restoredCooking=saved!=null?saved.getByteArray("cooking"):null;
  if(restoredCooking==null) {
   try { String text=checkpoint.getString("cooking",null); if(text!=null) restoredCooking=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredCooking=null; noteRejected("Save record could not be read (cooking); using defaults"); }
  }
  restoredCustomer=saved!=null?saved.getByteArray("customer"):null;
  if(restoredCustomer==null) {
   try { String text=checkpoint.getString("customer",null); if(text!=null) restoredCustomer=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredCustomer=null; noteRejected("Save record could not be read (customer); using defaults"); }
  }
  restoredWorld=saved!=null?saved.getByteArray("world"):null;
  if(restoredWorld==null) {
   try { String text=checkpoint.getString("world",null); if(text!=null) restoredWorld=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredWorld=null; noteRejected("Save record could not be read (world); using defaults"); }
  }
  restoredWinter=saved!=null?saved.getByteArray("winter"):null;
  if(restoredWinter==null) {
   try { String text=checkpoint.getString("winter",null); if(text!=null) restoredWinter=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredWinter=null; noteRejected("Save record could not be read (winter); using defaults"); }
  }
  restoredFortune=saved!=null?saved.getByteArray("fortune"):null;
  byte[] preferenceFortune=null;
  try { String text=checkpoint.getString("fortune",null); if(text!=null) preferenceFortune=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
  catch(IllegalArgumentException bad) { preferenceFortune=null; noteRejected("Save record could not be read (fortune); using defaults"); }
  restoredFortune=mergeFortune(restoredFortune,preferenceFortune); // validated monotonic high-water ledger
  restoredChats=saved!=null?saved.getByteArray("chats"):null;
  if(restoredChats==null) {
   try { String text=checkpoint.getString("chats",null); if(text!=null) restoredChats=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredChats=null; noteRejected("Save record could not be read (chats); using defaults"); }
   try { String text=checkpoint.getString("quests",null); if(text!=null) restoredQuests=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredQuests=null; noteRejected("Save record could not be read (quests); using defaults"); }
   try { String text=checkpoint.getString("hospital",null); if(text!=null) restoredHospital=android.util.Base64.decode(text,android.util.Base64.NO_WRAP); }
   catch(IllegalArgumentException bad) { restoredHospital=null; noteRejected("Save record could not be read (hospital); using defaults"); }
  }
  if(restoredFight!=null) Arrays.fill(triggerArmed,false);
  paused=graphicsProbe || (saved!=null?saved.getBoolean("paused"):checkpoint.getBoolean("paused",false));
  touchPlayer=saved!=null?saved.getBoolean("touchPlayer"):checkpoint.getBoolean("touchPlayer",false);
  try { music=new MusicController(this); music.scene(false); }
  catch(RuntimeException error) { music=null; android.util.Log.w("RamenMusic","Music initialization unavailable; continuing silently"); }
  try { cues=new CuePlayer(this); }
  catch(RuntimeException error) { cues=null; }
  try { voice=new VoiceSpeaker(this); }
  catch(RuntimeException error) { voice=null; }
  try {
   npcTpuBrain=NpcTpuBrain.createDefault(this,new NpcTpuBrain.Listener() {
    @Override public void onReadyChanged(boolean isReady) {
     if(nativeLoaded) setNpcTpuAvailable(isReady);
    }
    @Override public void onInferenceComplete(int speakerSlot,float[] logits552,float latencyMs) {
     if(nativeLoaded) submitNpcTpuOutput(speakerSlot,android.os.SystemClock.uptimeMillis(),logits552,latencyMs);
    }
   });
  } catch(RuntimeException error) {
   npcTpuBrain=null;
   if(nativeLoaded) setNpcTpuAvailable(false);
  }
  controllers=new Controllers(this,this::publish);
  Bundle source=saved!=null?saved:getIntent().getExtras();
  if(source!=null) {
   String[] identities=source.getStringArray("identities"); int[] ids=source.getIntArray("devices");
   if(identities!=null && ids!=null && identities.length==Assignments.LIMIT && ids.length==Assignments.LIMIT) for(int i=0;i<Assignments.LIMIT;i++) {
    controllers.assignments.identities[i]=identities[i]; InputDevice d=ids[i]>=0?InputDevice.getDevice(ids[i]):null;
    controllers.assignments.devices[i]=d!=null && Controllers.identity(d).equals(identities[i])?ids[i]:-1;
   }
   ArrayList<String> ambiguous=source.getStringArrayList("ambiguous"); if(ambiguous!=null) controllers.ambiguous.addAll(ambiguous);
   controllers.deadZone=source.getFloat("deadZone",.2f);
   controllers.feedback.global=source.getFloat("global",.5f); controllers.feedback.globallyEnabled=source.getBoolean("globalEnabled",true); controllers.feedback.reduced=source.getBoolean("reduced");
   boolean[] enabled=source.getBooleanArray("enabled"); float[] intensity=source.getFloatArray("intensity");
   if(enabled!=null && enabled.length==Assignments.LIMIT) System.arraycopy(enabled,0,controllers.feedback.enabled,0,Assignments.LIMIT);
   if(intensity!=null && intensity.length==Assignments.LIMIT) System.arraycopy(intensity,0,controllers.feedback.intensity,0,Assignments.LIMIT);
  }
  // G-068: a New Game starts with no party. Release reserved slots whose
  // device is gone (stale identities from earlier virtual pads), so the new
  // game opening fight does not inherit DISCONNECTED presence. Runs after
  // the roster restore above, so a device id that no longer resolves reads
  // devices[i]==-1 here and is released. Continue (fresh=false) and the Boss
  // Suite keep reservations for reclaim; a rotation (saved!=null) is not
  // fresh either, so a pad that drops mid-game keeps its reservation. The
  // stripped roster rides back to the lobby through setResult (see below).
  if(fresh) controllers.assignments.releaseReserved();
  videoArmedComputed=videoAssetsAvailable(); // both res/raw/ videos openable: arm the video phase (re-asserted on surface creation + resume)
  if(chooseVulkanBackend()) { // GLES default; Vulkan when opted in (debug.ramen.vulkan_backend=1): chosen once, before surface creation; GLES keeps the GLSurfaceView path
   vulkanSurface=new android.view.SurfaceView(this);
   vulkanSurface.getHolder().addCallback(new android.view.SurfaceHolder.Callback() {
    public void surfaceCreated(android.view.SurfaceHolder holder) { startVulkanRenderThread(holder.getSurface()); }
    public void surfaceChanged(android.view.SurfaceHolder holder,int format,int w,int h) { queueRenderEvent(()->resize(w,h)); }
    public void surfaceDestroyed(android.view.SurfaceHolder holder) { stopVulkanRenderThread(); }
   });
  } else { surface=new GLSurfaceView(this); surface.setEGLContextClientVersion(3); surface.setRenderer(this); surface.setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY); }
  loadDisplaySettings(); initTelemetry();
  hud=new GameHudView(this);
  hud.pauseAction(this::togglePause);
  hud.menuAction(this::menuTouch);
  FrameLayout layout=new FrameLayout(this) {
   @Override public boolean dispatchCapturedPointerEvent(MotionEvent event) {
    if(fromPadTouchpad(event)) {
     if(event.getActionMasked()==MotionEvent.ACTION_DOWN) toggleTextHidden(true);
     return true;
    }
    return super.dispatchCapturedPointerEvent(event);
   }
  };
  layout.setFocusableInTouchMode(true);
  layout.setClipToPadding(false);
  rootLayout=layout; layout.addView(vulkanSurface!=null?vulkanSurface:surface); hudScroll=new PauseScrollView(this); hudScroll.setBackground(null); hudScroll.setOverScrollMode(View.OVER_SCROLL_NEVER); hudScroll.addView(hud); FrameLayout.LayoutParams hudLayout=new FrameLayout.LayoutParams(-1,-2); layout.addView(hudScroll,hudLayout); pauseFooter=new TextView(this); pauseFooter.setTextSize(14); pauseFooter.setTextColor(GlassTextStylePolicy.CREAM_ARGB); float footerDensity=getResources().getDisplayMetrics().density; pauseFooter.setPadding(Math.round(14*footerDensity),Math.round(8*footerDensity),Math.round(14*footerDensity),Math.round(10*footerDensity)); android.graphics.drawable.GradientDrawable footerPanel=new android.graphics.drawable.GradientDrawable(); pauseFooterPanel=footerPanel; footerPanel.setColor(GlassTextStylePolicy.panelArgb(highContrastUi)); footerPanel.setCornerRadii(new float[]{0,0,0,0,GlassTextStylePolicy.PANEL_CORNER_DP*footerDensity,GlassTextStylePolicy.PANEL_CORNER_DP*footerDensity,GlassTextStylePolicy.PANEL_CORNER_DP*footerDensity,GlassTextStylePolicy.PANEL_CORNER_DP*footerDensity}); pauseFooter.setBackground(footerPanel); pauseFooter.setElevation(GlassTextStylePolicy.PANEL_ELEVATION_DP*footerDensity); pauseFooter.setVisibility(View.GONE); layout.addView(pauseFooter); layout.setOnApplyWindowInsetsListener((v,insets)->{
   if(android.os.Build.VERSION.SDK_INT>=30) { // the camera cutout is always avoided, bars shown or hidden (SafeAreaPolicy)
    android.graphics.Insets bars=insets.getInsets(WindowInsets.Type.systemBars()),cut=insets.getInsets(WindowInsets.Type.displayCutout());
    int[] pad=SafeAreaPolicy.padding(new int[]{bars.left,bars.top,bars.right,bars.bottom},new int[]{cut.left,cut.top,cut.right,cut.bottom});
    v.setPadding(pad[0],pad[1],pad[2],pad[3]);
    arenaCutoutLeft=Math.max(0,cut.left-bars.left);
    arenaCutoutRight=Math.max(0,cut.right-bars.right);
    applyArenaViewport();
    if(android.os.Build.VERSION.SDK_INT>=31 && actionScroll!=null && actionScroll.getChildCount()>0) { // touch bar ends clear the rounded screen corners
     android.view.RoundedCorner bl=insets.getRoundedCorner(android.view.RoundedCorner.POSITION_BOTTOM_LEFT),br=insets.getRoundedCorner(android.view.RoundedCorner.POSITION_BOTTOM_RIGHT);
     View bar=actionScroll.getChildAt(0);
     bar.setPadding(SafeAreaPolicy.cornerInset(bl==null?0:bl.getRadius(),pad[0]),bar.getPaddingTop(),SafeAreaPolicy.cornerInset(br==null?0:br.getRadius(),pad[2]),bar.getPaddingBottom());
    }
   } else v.setPadding(insets.getSystemWindowInsetLeft(),insets.getSystemWindowInsetTop(),insets.getSystemWindowInsetRight(),insets.getSystemWindowInsetBottom());
   applyVideoFrame();
   return insets;
  });
  LinearLayout actions=new LinearLayout(this);
  String[] moveLabels={"LEFT","UP","DOWN","RIGHT"};
  for(int direction=0;direction<4;direction++) { final int d=direction; Button move=new Button(this); move.setText(moveLabels[d]); move.setFocusable(false);
   move.setOnTouchListener((v,e)->{ int action=e.getActionMasked(); boolean down=action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN,up=action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_CANCEL;
    if(!up && (!touchSlotAvailable() || paused || !focused)) return false; // release always clears: a pad joining mid-hold must not strand a direction; down reads the one fallback derivation, never devices[0] alone (touch depth 4)
    if(down) { touchPlayer=true; if(v.getParent()!=null) v.getParent().requestDisallowInterceptTouchEvent(true); touchDirectionPointers[d]=MenuControls.touchPointerCount(touchDirectionPointers[d],true,false,false); touchDirectionMask=MenuControls.touchHeldMask(touchDirectionPointers); }
    else if(up) { touchDirectionPointers[d]=MenuControls.touchPointerCount(touchDirectionPointers[d],false,true,action==MotionEvent.ACTION_CANCEL); touchDirectionMask=MenuControls.touchHeldMask(touchDirectionPointers); if(touchDirectionMask==0 && v.getParent()!=null) v.getParent().requestDisallowInterceptTouchEvent(false); }
    else return true;
    touchX=MenuControls.touchAxisX(touchDirectionMask); touchZ=MenuControls.touchAxisZ(touchDirectionMask); publish();
    return true; }); actions.addView(move);
  }
  practiceGuard=practiceHoldButton("GUARD",false); actions.addView(practiceGuard);
  practiceSkip=practiceHoldButton("Skip tutorial",true);
  Button restart=new Button(this); restart.setText("RESTART FIGHT"); restart.setFocusable(false); restart.setOnClickListener(v->showRestartDialog()); actions.addView(restart);
  Button collect=new Button(this); collect.setText("PICK UP EGGS"); collect.setFocusable(false); collect.setOnClickListener(v->{ if(!paused && focused && touchSlotAvailable()) { touchPlayer=true; synchronized(inputLock) { collectPending|=1; } publish(); } }); actions.addView(collect);
  Button interact=new Button(this); interact.setText("INTERACT"); interact.setFocusable(false); interact.setOnTouchListener((v,e)->{ int a=e.getActionMasked(); boolean down=a==MotionEvent.ACTION_DOWN || a==MotionEvent.ACTION_POINTER_DOWN,up=a==MotionEvent.ACTION_UP || a==MotionEvent.ACTION_POINTER_UP || a==MotionEvent.ACTION_CANCEL; if(!up && (!touchSlotAvailable() || paused || !focused)) return false; if(!down && !up) return true; if(down) touchPlayer=true; touchInteractPointers=MenuControls.touchPointerCount(touchInteractPointers,down,up,a==MotionEvent.ACTION_CANCEL); synchronized(inputLock) { interacting[0]=touchInteractPointers>0; if(down) interactLatched[0]=true; } publish(); if(up && touchInteractPointers==0) v.performClick(); return true; }); actions.addView(interact);
  Button dodge=new Button(this); dodge.setText("DODGE / BACK"); dodge.setFocusable(false); dodge.setOnClickListener(v->{ if(!paused && focused && touchSlotAvailable()) { touchPlayer=true; synchronized(inputLock) { if(touchPlayer) { if(inCounter && counterPanel>=2 && counterPanel<=4) counterBackRequested=true; else pending[6]=1; } } hudDirty=true; publish(); } }); actions.addView(dodge);
  // Ramen Counter sits right after the core actions so it is never cut off at the end of the scrolling bar (Boss 2026-11-15).
  Button counter=new Button(this); counter.setText("RAMEN COUNTER"); counter.setFocusable(false); counter.setOnClickListener(v->{ if(!paused && focused) { openCounterRequested=true; hudDirty=true; } }); actions.addView(counter);
  Button skip=new Button(this); skip.setText("SKIP ARRIVAL"); skip.setFocusable(false); skip.setOnClickListener(null); skip.setOnTouchListener((v,e)->{ if(e.getAction()==android.view.MotionEvent.ACTION_DOWN){ if(!touchSlotAvailable()) return true; skipArrivalDownMs=android.os.SystemClock.uptimeMillis(); return true; } if(e.getAction()==android.view.MotionEvent.ACTION_UP || e.getAction()==android.view.MotionEvent.ACTION_CANCEL){ if(e.getAction()==android.view.MotionEvent.ACTION_UP && !paused && focused && touchSlotAvailable() && skipArrivalDownMs>0 && android.os.SystemClock.uptimeMillis()-skipArrivalDownMs>=1000L){ queueRenderEvent(()->skipArrival()); requestFrame(); } skipArrivalDownMs=0; return true; } return false; }); actions.addView(skip);
  Button market=new Button(this); market.setText("MARKET OPENING"); market.setFocusable(false); market.setOnClickListener(v->replayOpening()); actions.addView(market);
  Button rest=new Button(this); restButton=rest; rest.setText("REST UNTIL MORNING"); rest.setFocusable(false); rest.setOnClickListener(v->{ if(paused || !focused) return; long now=android.os.SystemClock.uptimeMillis(); if(MenuControls.confirmTap(restArmMs,now)) { restArmMs=0; rest.setText("Rest until morning"); restRequested=true; } else { restArmMs=now; rest.setText("Tap again: rest"); } hudDirty=true; }); actions.addView(rest);
  Button sauces=new Button(this); sauces.setText("SOY SAUCES"); sauces.setFocusable(false); sauces.setOnClickListener(v->{ if(!paused&&focused) { openSoyRequested=true; hudDirty=true; } }); actions.addView(sauces);
  Button builder=new Button(this); builder.setText("BOWL BUILDER"); builder.setFocusable(false); builder.setOnClickListener(v->{ if(!paused&&focused) { openBowlBuilderRequested=true; hudDirty=true; } }); actions.addView(builder);
  Button cat=new Button(this); cat.setText("MARKET CAT"); cat.setFocusable(false); cat.setOnClickListener(v->{ if(!paused && focused) { openCatRequested=true; hudDirty=true; } }); actions.addView(cat);
  Button explore=new Button(this); explore.setText("EXPLORE DISTRICT"); explore.setFocusable(false); explore.setOnClickListener(v->{ if(!paused && focused) { exploreRequested=true; hudDirty=true; } }); actions.addView(explore);
  Button winter=new Button(this); winter.setText("CANAL MOMENT"); winter.setFocusable(false); winter.setOnClickListener(v->{ if(!paused && focused) { openWinterRequested=true; hudDirty=true; } }); actions.addView(winter);
  Button chat=new Button(this); chat.setText("NPC CHAT"); chat.setFocusable(false); chat.setOnClickListener(v->{ if(!paused && focused) { npcChatRequested=true; hudDirty=true; } }); actions.addView(chat);
  Button musicButton=new Button(this); musicButton.setText(music==null?"MUSIC UNAVAILABLE":music.muted()?"MUSIC+VOICE OFF":"MUSIC+VOICE ON"); musicButton.setFocusable(false);
  musicButton.setOnClickListener(v->{ if(music==null) return; music.toggleMute(); if(voice!=null) voice.setMuted(music.muted()); musicButton.setText(music==null?"MUSIC UNAVAILABLE":music.muted()?"MUSIC+VOICE OFF":"MUSIC+VOICE ON"); });
  musicButton.setOnLongClickListener(v->{ new android.app.AlertDialog.Builder(this).setTitle("Music credits (CC0)").setMessage(MusicController.CREDITS).setPositiveButton("OK",null).show(); return true; }); actions.addView(musicButton);
  Button profile=new Button(this); profile.setText("PROFILE OFF"); profile.setFocusable(false);
  profile.setOnClickListener(v->{ profiling=!profiling; profile.setText(profiling?"PROFILE ON (hold: reset)":"PROFILE OFF"); final boolean enabled=profiling; queueRenderEvent(()->{ configureProfile(enabled,true); profileCallbacks=0; hudDirty=true; }); requestFrame(); });
  profile.setOnLongClickListener(v->{ final boolean enabled=profiling; queueRenderEvent(()->{ configureProfile(enabled,true); profileCallbacks=0; hudDirty=true; }); requestFrame(); return true; }); actions.addView(profile);
  upscaleButton=new Button(this); upscaleButton.setText("UPSCALE OFF"); upscaleButton.setFocusable(false);
  upscaleButton.setOnClickListener(v->{ upscaleMode=(upscaleMode+1)%3; upscaleButton.setText(upscaleMode==0?"UPSCALE OFF":upscaleMode==1?"UPSCALE GPU":"UPSCALE GPU+ML"); final int mode=upscaleMode; queueRenderEvent(()->{ setUpscaleMode(mode); hudDirty=true; }); requestFrame(); }); actions.addView(upscaleButton);
  Button pause=new Button(this); pause.setText("PAUSE / RESUME"); pause.setFocusable(false); pause.setOnClickListener(v->togglePause()); actions.addView(pause);
  Button resume=new Button(this); resume.setText("MENU: RESUME"); resume.setFocusable(false); resume.setOnClickListener(v->{ if(paused) togglePause(); }); actions.addView(resume);
  Button character=new Button(this); character.setText("MENU: CHARACTER"); character.setFocusable(false); character.setOnClickListener(v->{ if(paused && PauseMenu.touchAllowed(visiblePauseFeatures(),1)) { pausePanel=1; controllers.reclaim=-1; refreshPauseHud(); } }); actions.addView(character);
  Button menuBuilder=new Button(this); menuBuilder.setText("MENU: BOWL BUILDER"); menuBuilder.setFocusable(false); menuBuilder.setOnClickListener(v->{ if(paused && PauseMenu.visible(visiblePauseFeatures(),2)) { openBowlBuilderRequested=true; togglePause(); } }); actions.addView(menuBuilder);
  Button quests=new Button(this); quests.setText("MENU: QUESTS"); quests.setFocusable(false); quests.setOnClickListener(v->{ if(paused && PauseMenu.visible(visiblePauseFeatures(),3)) { openJournal(); refreshPauseHud(); } }); actions.addView(quests);
  Button settings=new Button(this); settings.setText("MENU: SETTINGS"); settings.setFocusable(false); settings.setOnClickListener(v->{ if(paused && PauseMenu.touchAllowed(visiblePauseFeatures(),5)) { pausePanel=3; controllers.reclaim=-1; refreshPauseHud(); } }); actions.addView(settings);
  Button qaLab=new Button(this); qaLab.setText("MENU: QA LAB"); qaLab.setFocusable(false); qaLab.setOnClickListener(v->{ if(paused && PauseMenu.touchAllowed(visiblePauseFeatures(),PauseMenu.QA_LAB_TOUCH)) { pausePanel=5; qaLabSelection=0; controllers.reclaim=-1; refreshPauseHud(); } }); actions.addView(qaLab);
  Button menuControllers=new Button(this); menuControllers.setText("MENU: CONTROLLERS"); menuControllers.setFocusable(false); menuControllers.setOnClickListener(v->{ if(paused && PauseMenu.touchAllowed(visiblePauseFeatures(),6)) startActivity(new android.content.Intent(this,ControllerActivity.class)); }); actions.addView(menuControllers);
  Button exit=new Button(this); exitButton=exit; exit.setText("MENU: EXIT TO MAIN MENU"); exit.setFocusable(false); exit.setOnClickListener(v->{ if(!paused || !focused) return; long now=android.os.SystemClock.uptimeMillis(); if(MenuControls.confirmTap(exitArmMs,now)) { exitArmMs=0; finish(); } else { exitArmMs=now; exit.setText("Menu: Exit to Main Menu? Tap again"); refreshPauseHud(); } }); actions.addView(exit); // touch depth 3: expiring arm, never the controller returnArmed (a stale touch arm finished the activity on a tap hours later)
  Button lobby=new Button(this); lobbyButton=lobby; lobby.setText("CONTROLLERS"); lobby.setFocusable(false); lobby.setOnClickListener(v->{ long now=android.os.SystemClock.uptimeMillis(); if(MenuControls.confirmTap(lobbyArmMs,now)) finish(); else { lobbyArmMs=now; lobby.setText("Tap again: controllers"); } }); actions.addView(lobby);
  for(int i=0;i<actions.getChildCount();i++) if(actions.getChildAt(i) instanceof Button) {
   Button action=(Button)actions.getChildAt(i); String actionName=action.getText().toString(); int discovery=0;
   if(actionName.equals("BOWL BUILDER") || actionName.equals("MENU: BOWL BUILDER") || actionName.equals("SOY SAUCES") || actionName.equals("REST UNTIL MORNING")) discovery=1<<2;
   else if(actionName.equals("MENU: QUESTS")) discovery=1<<3;
   else if(actionName.equals("NPC CHAT")) discovery=1<<4;
   else if(actionName.equals("MARKET CAT")) discovery=1<<8;
   else if(actionName.equals("CANAL MOMENT")) discovery=1<<9;
   else if(actionName.equals("RAMEN COUNTER") || actionName.equals("EXPLORE DISTRICT")) discovery=1<<10;
   if(discovery!=0) { action.setTag(discovery); action.setVisibility(View.GONE); }
   action.setAllCaps(false); action.setTextSize(12); action.setMinHeight(Math.round(48*getResources().getDisplayMetrics().density)); action.setMinWidth(Math.round(48*getResources().getDisplayMetrics().density));
   action.setText(HudText.title(action.getText().toString())); action.setTextColor(GlassTextStylePolicy.CREAM_ARGB);
   action.setBackground(ramenPlaque(GlassTextStylePolicy.BUTTON_ARGB)); action.setElevation(Math.round(GlassTextStylePolicy.BUTTON_ELEVATION_DP*getResources().getDisplayMetrics().density));
   { float d=getResources().getDisplayMetrics().density; int padH=Math.round(12*d); action.setPadding(padH,Math.round(6*d),padH,Math.round(6*d)); LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-2,-2); lp.setMargins(Math.round(3*d),Math.round(4*d),Math.round(3*d),Math.round(6*d)); action.setLayoutParams(lp); }
  }
  FrameLayout.LayoutParams actionLayout=new FrameLayout.LayoutParams(-2,-2,Gravity.BOTTOM|Gravity.CENTER_HORIZONTAL); actionScroll=new HorizontalScrollView(this); actionScroll.addView(actions); layout.addView(actionScroll,actionLayout);
  FrameLayout.LayoutParams skipPosition=new FrameLayout.LayoutParams(-2,-2,Gravity.BOTTOM|Gravity.END);
  skipPosition.setMargins(0,0,Math.round(12*getResources().getDisplayMetrics().density),Math.round(56*getResources().getDisplayMetrics().density));
  layout.addView(practiceSkip,skipPosition);
  worldPause=new Button(this);worldPause.setText("Pause");worldPause.setAllCaps(false);worldPause.setTextSize(12);worldPause.setFocusable(false);worldPause.setTextColor(GlassTextStylePolicy.CREAM_ARGB);worldPause.setBackground(ramenPlaque(GlassTextStylePolicy.BUTTON_ARGB));worldPause.setElevation(Math.round(GlassTextStylePolicy.BUTTON_ELEVATION_DP*getResources().getDisplayMetrics().density));worldPause.setOnClickListener(v->togglePause());
  FrameLayout.LayoutParams pausePlace=new FrameLayout.LayoutParams(Math.round(80*getResources().getDisplayMetrics().density),Math.round(48*getResources().getDisplayMetrics().density),Gravity.TOP|Gravity.RIGHT);layout.addView(worldPause,pausePlace);
  // TextHidePolicy (Boss device finding 2026-11-16): a touch toggle beside Pause; controller players use Create.
  textToggle=new Button(this);textToggle.setAllCaps(false);textToggle.setTextSize(12);textToggle.setText(TextHidePolicy.toggleLabel(false));textToggle.setFocusable(false);textToggle.setTextColor(GlassTextStylePolicy.CREAM_ARGB);textToggle.setBackground(ramenPlaque(GlassTextStylePolicy.BUTTON_ARGB));textToggle.setElevation(Math.round(GlassTextStylePolicy.BUTTON_ELEVATION_DP*getResources().getDisplayMetrics().density));textToggle.setOnClickListener(v->toggleTextHidden());
  FrameLayout.LayoutParams togglePlace=new FrameLayout.LayoutParams(Math.round(104*getResources().getDisplayMetrics().density),Math.round(48*getResources().getDisplayMetrics().density),Gravity.TOP|Gravity.RIGHT);togglePlace.rightMargin=Math.round(84*getResources().getDisplayMetrics().density);layout.addView(textToggle,togglePlace);
  touchWorldBar=new LinearLayout(this);
  touchWorldMap=touchControlButton("World Map");
  touchWorldMap.setOnClickListener(v->{ if(focused && !paused && touchSlotAvailable()) toggleMapFor(0); });
  touchWorldJournal=touchControlButton("Journal");
  touchWorldJournal.setOnClickListener(v->{
   if(!focused || paused || inOpening || menuActive() || fightActiveCached || mapOpen() || !touchSlotAvailable()
       || !PauseMenu.visible(visiblePauseFeatures(),3)) return;
   openJournal();
   togglePause();
  });
  touchWorldBar.addView(touchWorldMap);
  touchWorldBar.addView(touchWorldJournal);
  touchWorldBar.setVisibility(View.GONE);
  FrameLayout.LayoutParams worldBarPlace=new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.RIGHT);
  worldBarPlace.topMargin=Math.round(52*getResources().getDisplayMetrics().density);
  layout.addView(touchWorldBar,worldBarPlace);
  touchCombatBar=new LinearLayout(this);
  for(TouchCombatAction action:TouchCombatAction.values()) touchCombatBar.addView(touchCombatButton(action));
  Button lock=touchControlButton("Lock-on");
  lock.setOnClickListener(v->{
   if(!touchCombatInputAllowed()) return;
   touchPlayer=true;
   synchronized(inputLock) { pending[11]=1; }
   publish();
  });
  touchCombatBar.addView(lock);
  touchCombatBar.setVisibility(View.GONE);
  FrameLayout.LayoutParams combatBarPlace=new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.RIGHT);
  combatBarPlace.topMargin=Math.round(52*getResources().getDisplayMetrics().density);
  layout.addView(touchCombatBar,combatBarPlace);
  tutorialButtons=new android.widget.LinearLayout(this);
  tutorialButtons.setGravity(Gravity.CENTER);
  tutorialButtons.setVisibility(View.GONE);
  FrameLayout.LayoutParams tutorialLayout=new FrameLayout.LayoutParams(-2,-2,Gravity.END|Gravity.CENTER_VERTICAL);
  tutorialLayout.rightMargin=Math.round(24*getResources().getDisplayMetrics().density);
  layout.addView(tutorialButtons,tutorialLayout);
  qtePrompt=new Button(this);qtePrompt.setAllCaps(false);qtePrompt.setTextSize(30);qtePrompt.setTextColor(GlassTextStylePolicy.QTE_TEXT_ARGB);qtePrompt.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GlassTextStylePolicy.QTE_ARGB));qtePrompt.setElevation(Math.round(GlassTextStylePolicy.QTE_ELEVATION_DP*getResources().getDisplayMetrics().density));qtePrompt.setVisibility(View.GONE);
  FrameLayout.LayoutParams qteLayout=new FrameLayout.LayoutParams(Math.round(350*getResources().getDisplayMetrics().density),Math.round(180*getResources().getDisplayMetrics().density),Gravity.CENTER);layout.addView(qtePrompt,qteLayout);
  // Locked-gate announcement (Boss play-test 2026-12-13): a red-rimmed GATE LOCKED card beside the HUD card, placed and filled by showHud.
  { float d=getResources().getDisplayMetrics().density; gateBanner=new TextView(this); gateBanner.setFocusable(false); gateBanner.setClickable(false);
   android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable(); bg.setCornerRadius(14*d); bg.setColor(0xF0220C0A); bg.setStroke(Math.max(2,Math.round(2.5f*d)),0xFFE5533C); gateBanner.setBackground(bg);
   int pad=Math.round(14*d); gateBanner.setPadding(pad,pad,pad,pad); gateBanner.setTextColor(GlassTextStylePolicy.CREAM_ARGB); gateBanner.setTextSize(15); gateBanner.setElevation(Math.round(GlassTextStylePolicy.QTE_ELEVATION_DP*d));
   gateBanner.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE); gateBanner.setVisibility(View.GONE);
   layout.addView(gateBanner,new FrameLayout.LayoutParams(Math.round(380*d),ViewGroup.LayoutParams.WRAP_CONTENT,Gravity.TOP|Gravity.RIGHT)); }
  // XP pop-up card: framed, star-burst text from native, pop-in scale
  // for slot-machine energy. Passive: never clickable, never blocks
  // input, dismisses on its own when the native card expires.
  xpPopup=new TextView(this);xpPopup.setGravity(Gravity.CENTER);xpPopup.setTextSize(22);xpPopup.setTextColor(0xFFFFE9A8);xpPopup.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);xpPopup.setPadding(Math.round(24*getResources().getDisplayMetrics().density),Math.round(14*getResources().getDisplayMetrics().density),Math.round(24*getResources().getDisplayMetrics().density),Math.round(14*getResources().getDisplayMetrics().density));xpPopup.setElevation(Math.round(12*getResources().getDisplayMetrics().density));xpPopup.setVisibility(View.GONE);xpPopup.setFocusable(false);xpPopup.setOnClickListener(v->dismissVisibleXpPopup());
  { android.graphics.drawable.GradientDrawable xpBg=new android.graphics.drawable.GradientDrawable();xpBg.setColor(0xE61A1408);xpBg.setCornerRadius(18*getResources().getDisplayMetrics().density);xpBg.setStroke(Math.max(2,Math.round(3*getResources().getDisplayMetrics().density)),0xFFFFC94C);xpPopup.setBackground(xpBg); }
  FrameLayout.LayoutParams xpLayout=new FrameLayout.LayoutParams(-2,-2,Gravity.CENTER_HORIZONTAL|Gravity.TOP);xpLayout.topMargin=Math.round(64*getResources().getDisplayMetrics().density);layout.addView(xpPopup,xpLayout);
  qtePrompt.setOnTouchListener((v,e)->{
   int action=e.getActionMasked();
   boolean down=action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN;
   boolean up=action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_CANCEL;
   if(down) {
    if(paused || !focused || qtePrompt.getVisibility()!=View.VISIBLE || !touchSlotAvailable()) return true;
    synchronized(inputLock) {
     if(touchCueGesture==null) return true;
     touchPlayer=true;
     touchCuePointers=MenuControls.touchPointerCount(touchCuePointers,true,false,false);
     touchCueHeld=touchCuePointers>0;
     touchCuePressed=true;
    }
    publish();
   } else if(up) {
    synchronized(inputLock) {
     if(action==MotionEvent.ACTION_CANCEL) {
      touchCueCancelled=touchCueCancelled || touchCueHeld || touchCuePressed;
      touchCuePressed=false;
     }
     touchCuePointers=MenuControls.touchPointerCount(touchCuePointers,false,true,action==MotionEvent.ACTION_CANCEL);
     touchCueHeld=touchCuePointers>0;
    }
    if(action==MotionEvent.ACTION_UP && touchCuePointers==0) v.performClick();
   }
   return true;
  });
  Button antidote=new Button(this);antidoteButton=antidote;antidote.setText("Use Antidote");antidote.setFocusable(false);antidote.setAllCaps(false);antidote.setTextSize(12);antidote.setMinHeight(Math.round(48*getResources().getDisplayMetrics().density));antidote.setMinWidth(Math.round(48*getResources().getDisplayMetrics().density));antidote.setText(HudText.title("Use Antidote"));antidote.setTextColor(GlassTextStylePolicy.CREAM_ARGB);antidote.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GlassTextStylePolicy.BUTTON_ARGB));antidote.setElevation(Math.round(GlassTextStylePolicy.BUTTON_ELEVATION_DP*getResources().getDisplayMetrics().density));antidote.setOnClickListener(v->{if(paused || !focused || !touchSlotAvailable())return;long now=android.os.SystemClock.uptimeMillis();if(MenuControls.antidoteTapArms(antidoteArmedAtMs,now)){antidoteArmedAtMs=now;antidote.setText("Tap again: Use Antidote");return;}antidoteArmedAtMs=0;antidote.setText("Use Antidote");queueRenderEvent(()->{useAntidote(MenuControls.actor(controllers.assignments.devices));hudDirty=true;});});actions.addView(antidote);
  // Video cutscene: added LAST so it sits above the HUD, the action
  // bar, and the QTE cue. GONE when idle. The plate is black and
  // full-bleed (it cancels the camera-cutout padding); the TextureView
  // is the video's aspect, sized to cover the window, so 16:9 on this
  // phone crops top and bottom instead of leaving the fight visible
  // in the side gaps (VideoFramePolicy). Touches are consumed silently
  // (no tap-to-skip: skip is a fresh L2 edge only, through the single
  // native scan path; action buttons never skip).
  float videoElevation=Math.round(16*getResources().getDisplayMetrics().density);
  videoBackdrop=new View(this); videoBackdrop.setBackgroundColor(0xFF000000); videoBackdrop.setVisibility(View.GONE); videoBackdrop.setFocusable(false); videoBackdrop.setElevation(videoElevation);
  videoBackdrop.setOnTouchListener((v,e)->true);
  layout.addView(videoBackdrop,new FrameLayout.LayoutParams(-1,-1,Gravity.TOP|Gravity.LEFT));
  videoView=new android.view.TextureView(this); videoView.setVisibility(View.GONE); videoView.setFocusable(false); videoView.setElevation(videoElevation);
  videoView.setOnTouchListener((v,e)->true);
  videoView.setSurfaceTextureListener(new android.view.TextureView.SurfaceTextureListener() {
   public void onSurfaceTextureAvailable(android.graphics.SurfaceTexture texture,int width,int height) { if(videoStartedId!=0 && videoPlayer==null && videoStartPending) videoStartPlayer(videoStartedId); }
   public void onSurfaceTextureSizeChanged(android.graphics.SurfaceTexture texture,int width,int height) { if(width>0 && height>0) texture.setDefaultBufferSize(width,height); applyVideoMatrix(); }
   public boolean onSurfaceTextureDestroyed(android.graphics.SurfaceTexture texture) { android.view.Surface doomed=videoSurface; videoSurface=null; if(doomed!=null) { try { doomed.release(); } catch(RuntimeException ignored) {} } return true; }
   public void onSurfaceTextureUpdated(android.graphics.SurfaceTexture texture) {}
  });
  layout.addView(videoView,new FrameLayout.LayoutParams(-1,-1,Gravity.TOP|Gravity.LEFT));
  layout.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob)->{ if(l!=ol || t!=ot || r!=or || b!=ob) applyVideoFrame(); });
  getWindow().setFormat(android.graphics.PixelFormat.OPAQUE);
  setContentView(layout);
  if(android.os.Build.VERSION.SDK_INT>=33) {
   getOnBackInvokedDispatcher().registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT,this::handleBackPress);
  }
  installSurfaceTouchListener(surface!=null?surface:vulkanSurface);
  publish();
 }
 private int arenaCutoutLeft,arenaCutoutRight;
 private boolean arenaViewportExtended,openingViewportCached;
 private void applyArenaViewport() {
  View renderer=vulkanSurface!=null?vulkanSurface:surface;
  if(renderer==null || !(renderer.getLayoutParams() instanceof FrameLayout.LayoutParams)) return;
  FrameLayout.LayoutParams params=(FrameLayout.LayoutParams)renderer.getLayoutParams();
  int left=arenaViewportExtended?-arenaCutoutLeft:0,right=arenaViewportExtended?-arenaCutoutRight:0;
  if(params.leftMargin==left && params.rightMargin==right) return;
  params.leftMargin=left;
  params.rightMargin=right;
  renderer.setLayoutParams(params);
 }
 private void immersiveGame() { // desktop windows keep their system bars (D2); phone fullscreen hides them
  if(android.os.Build.VERSION.SDK_INT<30) return;
  WindowInsetsController c=getWindow().getInsetsController(); if(c==null) return;
  if(isInMultiWindowMode()) { c.show(WindowInsets.Type.systemBars()); return; }
  c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); c.hide(WindowInsets.Type.systemBars());
 }
 private boolean textHiddenByTouchpad;
 private void toggleTextHidden() { toggleTextHidden(false); }
 private void toggleTextHidden(boolean touchpad) {
  textHidden=!textHidden; textHiddenByTouchpad=textHidden && touchpad;
  textToggleFocused=false; hudDirty=true;
  if(hud!=null) showHud(lastHudSource); // re-apply now; the frame loop refreshes the content next
 }
 // The toggle button's presentation from the offer/focus state (TextHidePolicy): visibility, the
 // focus-marker label, and a tint change as the redundant cue. Called by showHud every frame and
 // by the input path when focus moves, so the two never disagree.
 private void refreshTextToggle() {
  if(textToggle==null) return;
  if(!textToggleOffered) textToggleFocused=false;
  textToggle.setVisibility(textToggleOffered && MenuControls.touchChromeShown(touchSlotAvailable(),textToggleFocused)?View.VISIBLE:View.GONE); // controller play: shown only while D-pad focus sits on it
  textToggle.setText(TextHidePolicy.focusLabel(textHidden,textToggleFocused));
  textToggle.setBackground(ramenPlaque(textToggleFocused?GlassTextStylePolicy.buttonFocusArgb(highContrastUi):GlassTextStylePolicy.buttonArgb(highContrastUi)));
 }
 private boolean createBoundToAction(int deviceId) {
  for(String action:MappingProfile.ACTIONS) if(controllers.keyCodeFor(deviceId,action)==KeyEvent.KEYCODE_BUTTON_SELECT) return true;
  return false;
 }
 private CharSequence lastHudSource="";
 private String lastWorldPostedLabel="",lastWorldCueContent="",lastQuestCueLine="",lastCounterLabel="",lastOpeningLabel="",lastFightLabel="";
 private boolean lastWorldCuesAudible=false;
 private android.graphics.drawable.GradientDrawable liquidGlassDialogueBg=null;
 private boolean highContrastUi=false;
 private boolean reducedMotionUi=false;
 private boolean autoCrossStreets=true;
 private boolean holdToMash=false;
 private String lastDialogueSpeaker="";
 private int lastDialoguePriority=0;
 private String lastDialogueText="";
 private long lastDialogueShownMs=0L;
 private long activeDialogueUntilMs=0L;
 private int lastBossCueCode=-1;
 private int lastPartyJoinedMask=-1,lastPartyDisconnectedMask,lastLowHpMask; // audio-depth-2 party/low-HP cue edges; -1 seeds silently
 private boolean saveFailureWarned; // one toast+cue per autosave failure streak
 private int lastTutorialHitCue=-1;
 private long hitAccentUntilMs=0L;
 private int hitAccentColor=LiquidGlassDialoguePolicy.DIALOGUE_RIM_ARGB;
 private boolean lastStaggerCue=false;
 private int lastActionBarKnown=-1;
 private boolean lastActionBarAssigned=false,lastActionBarInWorld=false,lastActionBarPaused=false,lastActionBarGeno=false,lastActionBarRetreat=false;
 private float lastActionBarOpeningStage=-1f;
 private Button practiceHoldButton(String label,boolean skip) {
  Button button=new Button(this);
  button.setText(label);
  button.setFocusable(false);
  button.setVisibility(View.GONE);
  button.setOnTouchListener((v,e)->{
   int action=e.getActionMasked();
   boolean down=action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN;
   boolean up=action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_CANCEL;
   if(!down && !up) return true;
   int slot=skip?1:0;
   if(down && !(focused && !paused && v.getVisibility()==View.VISIBLE && touchSlotAvailable())) return true;
   synchronized(inputLock) {
    touchPracticePointers[slot]=MenuControls.touchPointerCount(touchPracticePointers[slot],down,up,action==MotionEvent.ACTION_CANCEL);
   }
   boolean held=touchPracticePointers[slot]>0 && focused && !paused && v.getVisibility()==View.VISIBLE
       && touchSlotAvailable();
   if(held) touchPlayer=true;
   v.getParent().requestDisallowInterceptTouchEvent(held);
   synchronized(inputLock) {
    if(skip) touchPracticeSkip=held; else touchPracticeGuard=held;
   }
   publish();
   return true;
  });
  return button;
 }
 private boolean touchOnly() { return touchSlotAvailable(); } // pause headers name touch controls when the touch fallback is live
 private boolean touchSlotAvailable() {
  // One derivation (touch depth 2 supersedes the touch-audit slot
  // rule): bars, hints, and prompt names all read touchFallbackActive.
  return MenuControls.touchFallbackActive(controllers.assignments.devices,controllers.assignments.identities,touchPlayer);
 }
 private void clearTouchCue() {
  touchCueHeld=touchCuePressed=touchCueCancelled=false; touchCuePointers=0;
 }
 // Called under inputLock after copying pending, so unrelated publish() calls
 // cannot erase a held cue and a tap never leaks to exploration or another prompt.
 private void applyTouchCue(String nativeCue,int steps,int mask) {
  int cueLength=touchCueKey.length();
  boolean sameCue=nativeCue.startsWith(touchCueKey)
      && (nativeCue.length()==cueLength || nativeCue.charAt(cueLength)=='\n');
  if(touchCueGesture==null || !sameCue || !touchSlotAvailable() || (mask&1)==0) {
   clearTouchCue();
   return;
  }
  if(steps==0) return;
  if(touchCueCancelled) {
   controls[0]=controls[6]=controls[7]=controls[9]=0;
   controls[8]=1;
   touchCueCancelled=false;
   return;
  }
  if(touchCueHeld || (touchCuePressed && touchCueGesture!=PromptLabels.TouchGesture.CHARGE)) {
   controls[0]=controls[6]=controls[7]=controls[9]=0;
   controls[touchCueGesture.input]=touchCueGesture.value;
  }
  touchCuePressed=false;
 }
 private android.graphics.drawable.GradientDrawable ramenPlaque(int fillArgb) {
  float d=getResources().getDisplayMetrics().density;
  android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();
  bg.setColor(fillArgb);
  bg.setCornerRadius(10*d);
  bg.setStroke(Math.max(1,Math.round(d)),0x88E8C882);
  return bg;
 }
 private Button touchControlButton(String label) {
  float d=getResources().getDisplayMetrics().density;
  Button button=new Button(this);
  button.setText(label);
  button.setAllCaps(false);
  button.setTextSize(12);
  button.setMinHeight(Math.round(48*d));
  button.setMinWidth(Math.round(48*d));
  button.setPadding(Math.round(10*d),Math.round(6*d),Math.round(10*d),Math.round(6*d));
  button.setFocusable(false);
  button.setTextColor(GlassTextStylePolicy.CREAM_ARGB);
  button.setBackground(ramenPlaque(GlassTextStylePolicy.BUTTON_ARGB));
  button.setElevation(Math.round(GlassTextStylePolicy.BUTTON_ELEVATION_DP*d));
  LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-2,-2);
  lp.setMargins(Math.round(3*d),Math.round(2*d),Math.round(3*d),Math.round(2*d));
  button.setLayoutParams(lp);
  return button;
 }
 private boolean touchCombatInputAllowed() {
  return focused && !paused && !videoActive && touchSlotAvailable()
      && touchCombatBar.getVisibility()==View.VISIBLE && qtePrompt.getVisibility()!=View.VISIBLE;
 }
 private Button touchCombatButton(TouchCombatAction control) {
  String label=control==TouchCombatAction.GUARD?"Guard":control==TouchCombatAction.CHARGE?"Charge":"Aim";
  Button button=touchControlButton(label);
  button.setContentDescription(control==TouchCombatAction.AIM?"Aim, hold and drag":
      control==TouchCombatAction.CHARGE?"Charge, hold then release to throw":"Guard, hold to brace");
  button.setOnTouchListener((v,event)->{
   int action=event.getActionMasked();
   boolean down=action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN;
   boolean up=action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_CANCEL;
   if(!down && !up && !(control==TouchCombatAction.AIM && action==MotionEvent.ACTION_MOVE)) return true;
   if(down && !touchCombatInputAllowed()) return true;
   if(down) touchPlayer=true;
   synchronized(inputLock) {
    if(control==TouchCombatAction.GUARD) { touchGuardPointers=MenuControls.touchPointerCount(touchGuardPointers,down,up,action==MotionEvent.ACTION_CANCEL); touchCombatGuard=touchGuardPointers>0; }
    else if(control==TouchCombatAction.CHARGE) {
     touchChargePointers=MenuControls.touchPointerCount(touchChargePointers,down,up,action==MotionEvent.ACTION_CANCEL);
     if(touchCombatCharge && touchChargePointers==0 && (action==MotionEvent.ACTION_CANCEL || !touchCombatInputAllowed())) pending[8]=1;
     touchCombatCharge=touchChargePointers>0;
    } else if(down && touchAimPointer<0 && MenuControls.touchPointerIndexValid(event.getActionIndex(),event.getPointerCount())) {
     // Origin is the aiming finger's own press point, not pointer 0
     // when a second finger starts the aim (touch depth 5).
     touchCombatAim=true; touchAimPointer=event.getPointerId(event.getActionIndex());
     touchAimOriginX=event.getRawX(event.getActionIndex());
     touchAimOriginY=event.getRawY(event.getActionIndex());
     touchAimX=touchAimZ=0;
    } else if((up && MenuControls.touchPointerIndexValid(event.getActionIndex(),event.getPointerCount()) && event.getPointerId(event.getActionIndex())==touchAimPointer) || !touchCombatInputAllowed()) {
     touchCombatAim=false; touchAimPointer=-1;
     touchAimX=touchAimZ=0;
    } else if(touchCombatAim && action==MotionEvent.ACTION_MOVE) {
     float reach=32*getResources().getDisplayMetrics().density;
     int aimIndex=event.findPointerIndex(touchAimPointer);
     if(aimIndex>=0) { touchAimX=MenuControls.touchAimAxis(event.getRawX(aimIndex)-touchAimOriginX,reach);
     touchAimZ=MenuControls.touchAimAxis(event.getRawY(aimIndex)-touchAimOriginY,reach); }
    }
   }
   publish();
   return true;
  });
  return button;
 }
 private void clearTouchCombatInput() {
  if(touchCombatCharge || touchCombatGuard) pending[8]=1;
  touchCombatGuard=touchCombatCharge=touchCombatAim=false; touchGuardPointers=touchChargePointers=0; touchAimPointer=-1;
  touchAimX=touchAimZ=0;
 }
 private final java.util.function.Function<String,String> glyphLabels=this::glyphName; // D9: one label function for the HUD card, not a new method reference per HUD refresh
 private void showHud(CharSequence text) {
  // XP pop-up: lift the native marker block out of the passive panel
  // into its own card. Text-hide hides it too; pause hides it; the
  // native queue owns timing, count-up, and expiry (tick-based).
  { String raw=text.toString();int xpStart=raw.indexOf("[[XP_POPUP]]\n");int xpEnd=xpStart>=0?raw.indexOf("[[/XP_POPUP]]\n",xpStart):-1;
   String xpCard="";
   if(xpStart>=0 && xpEnd>=xpStart+13) { xpCard=raw.substring(xpStart+13,xpEnd).trim();text=raw.substring(0,xpStart)+raw.substring(xpEnd+14); }
   boolean xpShow=!xpCard.isEmpty() && !paused && !textHidden && !xpDismissPending;
   if(xpPopup!=null) {
    if(xpShow) {
     boolean xpNew=lastXpPopup.isEmpty();
     boolean xpLevelNew=xpCard.contains("LEVEL UP!") && !lastXpPopup.contains("LEVEL UP!");
     if(!xpCard.equals(lastXpPopup)) xpPopup.setText(xpCard+"\n"+(touchFallback()?"Tap to dismiss":"Press "+hudControlName("Confirm")+" to dismiss"));
     xpPopup.setTextSize(xpCard.contains("LEVEL UP!")?26:22);
     xpPopup.setVisibility(View.VISIBLE);
     if((xpNew || xpLevelNew) && focused && !videoActive && cues!=null) { if(xpLevelNew && !inWorld) cues.playLevelUp(); else if(xpNew && !xpLevelNew) cues.playPickup(); }
     if(!reducedMotionUi && (xpNew || xpLevelNew)) { xpPopup.setScaleX(0.6f);xpPopup.setScaleY(0.6f);xpPopup.animate().scaleX(1.15f).scaleY(1.15f).setDuration(180).withEndAction(()->xpPopup.animate().scaleX(1f).scaleY(1f).setDuration(140).start()).start(); }
     else if(!reducedMotionUi && xpCard.contains("\u2606") && !xpCard.equals(lastXpPopup)) { xpPopup.setScaleX(1.06f);xpPopup.setScaleY(1.06f);xpPopup.animate().scaleX(1f).scaleY(1f).setDuration(120).start(); }
    } else xpPopup.setVisibility(View.GONE);
   }
   lastXpPopup=xpShow?xpCard:"";
  }
  lastHudSource=text;
  boolean touchMode=MenuControls.touchFallbackActive(controllers.assignments.devices,controllers.assignments.identities,touchPlayer);
  // Touch chrome (Boss play-test 2026-12-13): a joined controller on P1 hides every touch button, the corner Pause and the card's Pause/Resume included.
  if(worldPause!=null)worldPause.setVisibility(inWorld && !paused && MenuControls.touchChromeShown(touchMode,false)?View.VISIBLE:View.GONE);
  hud.pauseButton(MenuControls.touchChromeShown(touchMode,false));
  // Locked gate: the [LOCKED GATE] lines leave the card for the GATE LOCKED banner (GateLockBanner); placement and visibility are set below.
  String gateReasons=inWorld && !paused?GateLockBanner.reasons(text.toString()):"";
  if(!gateReasons.isEmpty()) text=GateLockBanner.withoutLockLines(text.toString());
  long armNow=android.os.SystemClock.uptimeMillis();
  if(restArmMs>0 && !MenuControls.confirmTap(restArmMs,armNow) && armNow>restArmMs) { restArmMs=0; if(restButton!=null) restButton.setText("Rest until morning"); }
  if(lobbyArmMs>0 && !MenuControls.confirmTap(lobbyArmMs,armNow) && armNow>lobbyArmMs) { lobbyArmMs=0; if(lobbyButton!=null) lobbyButton.setText("Controllers"); }
  if(exitArmMs>0 && !MenuControls.confirmTap(exitArmMs,armNow) && armNow>exitArmMs) { exitArmMs=0; if(exitButton!=null) exitButton.setText("Menu: Exit to Main Menu"); }
  if(antidoteArmedAtMs>0 && MenuControls.antidoteTapArms(antidoteArmedAtMs,armNow)) { antidoteArmedAtMs=0; if(antidoteButton!=null) antidoteButton.setText("Use Antidote"); }
  if(!touchMode && (touchDirectionMask!=0 || touchX!=0 || touchZ!=0 || touchInteractPointers!=0)) { boolean clearInteract=MenuControls.clearTouchInteract(touchMode,touchInteractPointers); touchDirectionMask=0; java.util.Arrays.fill(touchDirectionPointers,0); touchInteractPointers=0; surfaceDragPointer=-1; touchX=touchZ=0; if(clearInteract) interacting[0]=false; publish(); } // a pad taking P1 over never inherits a held touch direction or INTERACT; P1's own held controller Confirm (also interacting[0]) is left alone
  boolean touchPractice=touchMode && !paused && practiceRoosterActive();
  boolean touchOpeningPractice=touchMode && !paused && openingPracticeActive();
  boolean showPracticeSkip=touchPractice || touchOpeningPractice;
  boolean touchCombat=touchSlotAvailable() && focused && !paused && !videoActive
      && qtePrompt.getVisibility()!=View.VISIBLE
      && touchCombatActive();
  touchCombatBar.setVisibility(touchCombat?View.VISIBLE:View.GONE);
  if(!touchCombat) {
   boolean released;
   synchronized(inputLock) {
    released=touchCombatGuard || touchCombatCharge || touchCombatAim;
    clearTouchCombatInput();
   }
   if(released) publish();
  }
  if(touchOpeningPractice) text=text.toString().replace("Hold {Guard} + {Explore} to skip the tutorial.","Hold Skip tutorial to leave practice.");
  if(touchPractice) {
   text=text.toString().replace("Guard ({Guard})","the on-screen Guard button")
       .replace("Hold {Guard} + {Explore} to skip warm-up","Hold Skip Warm-up to skip")
       .replace("Skipping warm-up... keep holding {Guard} + {Explore}","Skipping warm-up... keep holding Skip Warm-up");
  }
  boolean combat=!inOpening && !inCounter && !inSoy && !inBuilder && !inChallenge && !inCooking && !inWorld && !inFortune && !paused;
  boolean liveFight=combat && fightActiveCached; // Fight-text fix: only a live fight gets the capped, unsupplemented HUD; result screens keep the full text.
  hudScroll.setVisibility(!paused && inWorld && text.length()==0?View.GONE:View.VISIBLE);
  String pauseFooterText=null; // pinned footer (Large UI FAIL 2): the hints live outside the ScrollView so they are always on glass; null unless paused.
  if(paused) {
   String pauseWeather=weatherText();int detail=pauseWeather.indexOf('|');int forecastEnd=detail>=0?pauseWeather.indexOf('|',detail+1):-1;if(forecastEnd>=0)pauseWeather=pauseWeather.substring(0,forecastEnd).trim();else if(detail>=0)pauseWeather=pauseWeather.substring(0,detail).trim();pauseWeather=HudText.title(pauseWeather.replace("WORCESTER WEATHER: ","Weather: "));
   String menu=pauseMenuText(); int heading=menu.indexOf('\n');
   // Footer hints are chrome, not scrollable content: they ride the pinned footer view below the ScrollView (PauseScrollPolicy.footerPinned), never the scrolling body, so they stay on glass even when the menu content is taller than the viewport. The panel-2 quest line rides with them; save notices stay in the scrolling body (single-surface rule: they live on the pause menu only).
   pauseFooterText=touchMode?"Up / Down: choose | Select: choose it | Back: back\nWorld Map button: world map | Dodge / Back in the world: scooter (2x speed)"
    :pausePanel==1?"D-pad: scroll\n"+glyphName("Dodge")+": back"
    :pausePanel==3?"D-pad: choose. "+"Press "+glyphName("Confirm")+" to change\n"+glyphName("Dodge")+": back"
    :"D-pad: choose. "+"Press "+glyphName("Confirm")+" to select\n"+glyphName("Dodge")+": back\nMap button: world map | Dodge in the world: scooter (2x speed)";
   if(pausePanel==2) pauseFooterText=touchMode
       ?"Up / Down: choose a quest | Set / clear: toggle guidance | Show on map: open route"
       :pauseFooterText+"\nD-pad: choose quest | "+glyphName("Confirm")
        +": set/clear active | "+glyphName("Map")+": open map";
   String batteries=controllerBatteryLine();
   text="Paused\n"+placeText()+"\n"+pauseWeather+(batteries.isEmpty()?"":"\n"+batteries)+"\n\n"+(heading>=0?menu.substring(heading+1):menu);
   // Single-surface rule (text-bombardment milestone): save notices live on the pause menu only, never appended to a gameplay surface.
   if(restoreNotices!=null) text=text+"\nSave notices:\n"+restoreNotices;
   // Dialogue-only speech (Boss play-test 2026-11-16): the pause menu is never spoken; speakPauseMenu stays for a future opt-in.
  }
  if(qtePrompt!=null && paused)qtePrompt.setVisibility(View.GONE);
  // Single-surface rule: the map replaces the exploration guide when open and never stacks under another surface; touch hints ride only the plain guide.
  boolean mapIsOpen=mapOpen();
  boolean showTouchWorld=touchSlotAvailable() && focused && !paused && !inOpening && !mapIsOpen
      && !fightActiveCached && !touchCombat && !menuActive() && !choiceModalCached && !videoActive && !genoSceneShown;
  int known=visiblePauseFeatures();
  boolean mapKnown=PauseMenu.visible(known,4);
  boolean journalKnown=PauseMenu.visible(known,3);
  touchWorldMap.setVisibility(mapKnown?View.VISIBLE:View.GONE);
  touchWorldJournal.setVisibility(journalKnown?View.VISIBLE:View.GONE);
  touchWorldBar.setVisibility(showTouchWorld && (mapKnown || journalKnown)?View.VISIBLE:View.GONE);
  boolean touchJournal=touchMode && paused && pausePanel==2 && journalKnown;
  if(touchJournal) ensureJournalTargets();
  boolean pickableQuest=touchJournal && JournalBridgePolicy.cursorPickable(journalTargets,journalCursor);
  hud.navigationControls(!paused && mapIsOpen && mapOwner()==0 && touchSlotAvailable(),touchJournal,
      pickableQuest,pickableQuest && mapKnown);
  hud.pauseControls(MenuControls.touchPauseBarShown(paused,touchSlotAvailable(),pausePanel));
  shownMapText=null;
  if(HudFocus.mapReplacesBranch(paused,liveFight,inWorld,mapIsOpen)) {hudScroll.setVisibility(View.VISIBLE);text=mapText();shownMapText=text.toString();}
  // TextHidePolicy: there is always a way to clear the text; choices (pause, map, menus, conversations) always show.
  boolean textMenuOpen=inCounter || inSoy || inBuilder || inChallenge || inCooking || inFortune || TextHidePolicy.suiteMenuOpen(bossSuite,fightActiveCached);
  // Remediation (51998551 partial Sheet 4): hidden text is fully hidden. While the toggle hides the panel, no touch/locked text is appended into the HUD, the published HUD text is cleared, and the HUD subtree leaves the accessibility tree; pause/map/menu states force visible above, so they restore publication and accessibility.
  boolean hudHidden=TextHidePolicy.hidden(textHidden,paused,mapIsOpen,textMenuOpen,text.toString())
    || TextHidePolicy.touchpadHides(textHiddenByTouchpad,paused,mapIsOpen);
  if(hudHidden) hudScroll.setVisibility(View.GONE);
  else if(text.length()>0) {
   long nowMs=android.os.SystemClock.uptimeMillis();
   float d=getResources().getDisplayMetrics().density;
   if(liquidGlassDialogueBg==null) {
    liquidGlassDialogueBg=new android.graphics.drawable.GradientDrawable();
    liquidGlassDialogueBg.setCornerRadius(LiquidGlassDialoguePolicy.DIALOGUE_CORNER_DP*d);
   }
   // Complete-Game Phase 6 (D5/D6 fix): Three Distinct HUD Presentation Modes
   // 1) Combat Mode (liveFight): compact obsidian tactical card + warm bronze/stagger-gold rim
   // 2) Counter / Builder / Pause / Menu Hub Mode: warm Kuru Kuru Izakaya slate card + golden parchment border
   // 3) Story, Tutorial & Exploration Dialogue Mode: translucent Liquid-Glass card + speaker shimmer / persistent player-slot hit accent
   boolean hubSurface=paused || inCounter || inBuilder || inCooking || inChallenge || inSoy;
   boolean staggerNow=liveFight && staggerCueActive();
   if(liveFight) {
    liquidGlassDialogueBg.setColor(highContrastUi?0xEE0E121A:0xE0120E0C);
    liquidGlassDialogueBg.setStroke(Math.max(1,Math.round(1.75f*d)),staggerNow?0xFFFFD24C:0xCCA86A28);
   } else if(hubSurface) {
    liquidGlassDialogueBg.setColor(highContrastUi?0xF4121620:0xEA171C28);
    liquidGlassDialogueBg.setStroke(Math.max(1,Math.round(1.5f*d)),0xCCE8C87A);
   } else {
    String rawStr=text.toString();
    int prio=inOpening?LiquidGlassDialoguePolicy.PRIORITY_STORY_NPC:(bossSuite?LiquidGlassDialoguePolicy.PRIORITY_BOSS_DIALOGUE:LiquidGlassDialoguePolicy.PRIORITY_AMBIENT_BANTER);
    if(LiquidGlassDialoguePolicy.shouldDisplay(prio,rawStr,nowMs,lastDialoguePriority,lastDialogueText,activeDialogueUntilMs,lastDialogueText,lastDialogueShownMs)) {
     lastDialoguePriority=prio; lastDialogueText=rawStr; lastDialogueShownMs=nowMs; activeDialogueUntilMs=nowMs+2200L;
    }
    String speaker=VoicePolicy.extractSpeaker(rawStr);
    boolean speakerChanged=speaker!=null && !speaker.isEmpty() && !speaker.equals(lastDialogueSpeaker);
    if(speaker!=null && !speaker.isEmpty()) lastDialogueSpeaker=speaker;
    int hitCue=tutorialHitCue();
    if(hitCue>=0) {
     int pSlot=(hitCue>>1)&0xF;
     boolean charged=(hitCue&1)!=0;
     if(hitCue!=lastTutorialHitCue && focused && !paused && !videoActive) {
      if(cues!=null) cues.playTargetHit(charged);
      if(LiquidGlassDialoguePolicy.speakerPulseDurationMs(reducedMotionUi)>0) {
       hitAccentColor=LiquidGlassDialoguePolicy.targetHitAccentArgb(pSlot);
       hitAccentUntilMs=nowMs+900L;
      }
     }
    }
    if(focused && !paused && !videoActive) lastTutorialHitCue=hitCue; // audio-depth-6: inaudible hit edge held, not consumed
    liquidGlassDialogueBg.setColor(LiquidGlassDialoguePolicy.activeFillArgb(highContrastUi));
    if(nowMs<hitAccentUntilMs && LiquidGlassDialoguePolicy.speakerPulseDurationMs(reducedMotionUi)>0) {
     liquidGlassDialogueBg.setStroke(Math.max(2,Math.round(2.0f*d)),hitAccentColor);
    } else {
     int rim=(speakerChanged && LiquidGlassDialoguePolicy.speakerPulseDurationMs(reducedMotionUi)>0)?LiquidGlassDialoguePolicy.SPEAKER_TEXT_ARGB:LiquidGlassDialoguePolicy.DIALOGUE_RIM_ARGB;
     liquidGlassDialogueBg.setStroke(Math.max(1,Math.round(LiquidGlassDialoguePolicy.DIALOGUE_STROKE_DP*d)),rim);
    }
   }
   if(staggerNow && !lastStaggerCue && focused && !paused && !videoActive && cues!=null) cues.playStaggerChime();
   if(focused && !paused && !videoActive) lastStaggerCue=staggerNow; // audio-depth-6: held while inaudible
   if(hud.getBackground()!=liquidGlassDialogueBg) hud.setBackground(liquidGlassDialogueBg);
  }
  int bossCue=activeBossArenaCue();
  if(bossCue>=0 && bossCue!=lastBossCueCode) {
   int bIdx=bossCue>>1;
   boolean telegraph=(bossCue&1)!=0;
   if(telegraph || (lastBossCueCode>>1)!=bIdx) {
    if(focused && !paused && !videoActive && cues!=null) cues.playBossSignatureCue(bIdx);
   }
  }
  if(focused && !paused && !videoActive) lastBossCueCode=bossCue; // audio-depth-6: telegraph edge held while inaudible
  // Audio-depth-2: join/leave/disconnect cues from the assignment
  // masks. Paused still cues (joins and drops matter in pause);
  // the notice, lobby rows, and DISCONNECTED token are the twins.
  { int joinedMask=0,disconnectedMask=0;
   for(int p=0;p<Assignments.LIMIT;p++) if(controllers.assignments.identities[p]!=null) { if(controllers.assignments.devices[p]>=0) joinedMask|=1<<p; else disconnectedMask|=1<<p; }
   CueMixer.Kind partyCue=CueMixer.partyCue(lastPartyJoinedMask,lastPartyDisconnectedMask,joinedMask,disconnectedMask);
   // Audio-depth-6: masks advance only when the cue can sound
   // (paused still sounds); a join/drop while unfocused or under
   // video cues its net change on return instead of vanishing.
   if(focused && !videoActive) { lastPartyJoinedMask=joinedMask; lastPartyDisconnectedMask=disconnectedMask; }
   if(partyCue!=null && focused && !videoActive && cues!=null) { if(partyCue==CueMixer.Kind.PLAYER_DISCONNECT) cues.playPlayerDisconnect(); else if(partyCue==CueMixer.Kind.PLAYER_JOIN) cues.playPlayerJoin(); else cues.playPlayerLeave(); } }
  hud.setAccessibilityHidden(hudHidden);
  textToggleOffered=hudHidden || TextHidePolicy.offered(textHidden,paused,mapIsOpen,textMenuOpen,text.toString());
  refreshTextToggle();
  hud.controlLabels(glyphLabels);
  if(!hudHidden && touchCombat && liveFight) text=text+"\nTouch: tap the right side to throw. Drag Aim to face your target.";
  if(!hudHidden && HudFocus.touchHintsAllowed(paused,liveFight,touchMode,inWorld,mapIsOpen,text.toString())) { text=text+"\nTouch: tap the right side to throw eggs."; if(lockedSummary!=null) text=text+"\n"+lockedSummary; }
  hud.bossMaximum(fightMaxHealth()); boolean hudChanged=!hud.getText().toString().contentEquals(hudHidden?"":text); if(hudChanged) { hud.setText(hudHidden?"":text); if(liveFight) hudScroll.scrollTo(0,0); }
  // Pause-menu scroll (Boss device finding 2026-11-15: the HUD got in the way when paused and not all options were visible): entering pause or switching panels resets the scroll to the top, the scrollbar never fades while paused, and the selected row scrolls into view on selection moves within a panel. On a reset frame the reset wins and no reveal runs (N-3, G-065): revealing on open scrolled panels down past their head. A pending reveal from an earlier frame is cancelled on reset for the same reason. Unpaused behavior is unchanged.
  boolean pauseScrollReset=PauseScrollPolicy.resetScroll(lastHudPaused,paused,lastHudPausePanel,pausePanel); lastHudPaused=paused; lastHudPausePanel=pausePanel;
  if(pauseScrollReset) { hudScroll.scrollTo(0,0); hud.cancelReveal(); }
  hudScroll.setScrollbarFadingEnabled(PauseScrollPolicy.scrollbarFading(paused));
  // Scrollbar never visible during pause (Large UI FAIL 1): setScrollbarFadingEnabled(false) only stops FUTURE fades, so a bar that already faded out before pause stays OFF until something awakens it. Waking it on every paused frame makes it visible, and with the fade duration at zero it stays visible (PauseScrollPolicy.scrollbarAwaken). The wake goes through PauseScrollView: View.awakenScrollBars() is protected API and cannot be called from GameActivity.
  if(PauseScrollPolicy.scrollbarAwaken(paused)) hudScroll.wakeScrollbar();
  // Pinned footer (Large UI FAIL 2): text and visibility follow the pause state; the height is measured below so the scroll area can give up exactly its strip.
  if(pauseFooter!=null) {
   boolean showFooter=PauseScrollPolicy.footerPinned(paused);
   if(showFooter && pauseFooterText!=null && !pauseFooter.getText().toString().contentEquals(ButtonGlyphs.plain(pauseFooterText))) pauseFooter.setText(ButtonGlyphSpan.apply(pauseFooterText));
   pauseFooter.setVisibility(showFooter?View.VISIBLE:View.GONE);
  }
  if(PauseScrollPolicy.shouldReveal(paused,hudChanged,pauseScrollReset) || PauseScrollPolicy.shouldRevealMenu(hud.hasSelection(),hudChanged)) hud.revealSelection(hudScroll);
  float density=getResources().getDisplayMetrics().density;
  int margin=Math.round(12*density),screenWidth=getResources().getDisplayMetrics().widthPixels,screenHeight=getResources().getDisplayMetrics().heightPixels;
  // Paused width (Large UI FAIL 3): the old 360dp cap wasted the landscape window and wrapped the Next paragraph to most of the card, pushing the menu list below the fold. The paused card caps at 640dp (PauseScrollPolicy.pausedWidthPx); unpaused keeps 420dp.
  // Fight-HUD widening (Boss directive 2026-11-26): a live fight spreads to the 640dp FightHudPolicy cap so fight text wraps less and the block intrudes less into the playable space; result screens and every non-fight surface keep 420dp.
  // 12-player visual fix (device finding 2026-11-24): a live fight used the 360dp combat width, at which the worst-case twelve-player party line wraps to five lines (228 chars) and its fifth line — carrying P12's egg count — falls below the 40% cap with the scroll pinned to the top. Combat now uses the same 420dp as the rest of the unpaused HUD, so the worst case wraps to four lines (161dp) and stays inside the cap.
  float fontScale=getResources().getConfiguration().fontScale;
  int width=paused?PauseScrollPolicy.pausedWidthPx(screenWidth,density,margin):liveFight?FightHudPolicy.combatWidthPx(screenWidth,density,margin,fontScale):hud.hasSelection()?PauseScrollPolicy.menuWidthPx(screenWidth,density,margin,fontScale):Math.min(screenWidth-margin*2,Math.round(420*density));
  int gravity=combat?Gravity.TOP|Gravity.CENTER_HORIZONTAL:Gravity.TOP|Gravity.LEFT;
  // Fight-text fix: a live fight caps the HUD block at 40% of the screen height (FightHudPolicy), measured against the composed content so short content keeps its wrap height and tall content scrolls instead of covering the arena. Result screens and menus keep the old heights; showHud re-clamps every update.
  boolean assigned=!touchMode;
  int height;
  // Pinned footer (Large UI FAIL 2): the scroll area gives up exactly the footer's measured height, so the card's total footprint is unchanged and the footer sits directly below the scroll area, above the touch action bar.
  int footerPx=0;
  if(paused && pauseFooter!=null && pauseFooter.getVisibility()==View.VISIBLE) { pauseFooter.measure(View.MeasureSpec.makeMeasureSpec(width,View.MeasureSpec.EXACTLY),View.MeasureSpec.makeMeasureSpec(0,View.MeasureSpec.UNSPECIFIED)); footerPx=pauseFooter.getMeasuredHeight(); }
  if(liveFight) { hud.measure(View.MeasureSpec.makeMeasureSpec(width,View.MeasureSpec.EXACTLY),View.MeasureSpec.makeMeasureSpec(0,View.MeasureSpec.UNSPECIFIED)); height=FightHudPolicy.clampHeight(hud.getMeasuredHeight(),FightHudPolicy.combatCapPx(screenHeight)); }
  else if(paused) height=PauseScrollPolicy.pausedContentHeightPx(PauseScrollPolicy.pausedHeightPx(screenHeight,density,margin,!assigned),footerPx,density); // Pause-menu scroll: full height minus margins when the action bar is hidden (controller play); the old 88dp reserve when it is visible (touch play); minus the pinned footer strip.
  else if(combat) height=android.view.ViewGroup.LayoutParams.WRAP_CONTENT;
  else {
   int maxUnpaused=Math.max(Math.round(100*density),screenHeight-(assigned?margin*2:Math.round(88*density)));
   hud.measure(View.MeasureSpec.makeMeasureSpec(width,View.MeasureSpec.EXACTLY),View.MeasureSpec.makeMeasureSpec(0,View.MeasureSpec.UNSPECIFIED));
   height=FightHudPolicy.clampHeight(hud.getMeasuredHeight(),maxUnpaused);
  }
  FrameLayout.LayoutParams params=(FrameLayout.LayoutParams)hudScroll.getLayoutParams();
  int bottomReserve=PauseScrollPolicy.hudBottomMarginPx(paused,!assigned,density,margin); // D12: the touch bar no longer covers the Boss Suite loadout's Start fight line
  if(params.height!=height || params.width!=width || params.gravity!=gravity || params.bottomMargin!=bottomReserve) {
   params.width=width; params.height=height; params.gravity=gravity; params.setMargins(margin,margin,margin,bottomReserve); hudScroll.setLayoutParams(params);
  }
  if(gateBanner!=null) {
   boolean showGate=GateLockBanner.shown(gateReasons,inWorld,paused,mapIsOpen,hudHidden);
   if(showGate) {
    if(!gateReasons.equals(gateBannerShown)) {
     android.text.SpannableStringBuilder banner=new android.text.SpannableStringBuilder(GateLockBanner.TITLE);
     banner.setSpan(new android.text.style.ForegroundColorSpan(0xFFFF7A5C),0,banner.length(),android.text.Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
     banner.setSpan(new android.text.style.StyleSpan(android.graphics.Typeface.BOLD),0,banner.length(),android.text.Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
     banner.setSpan(new android.text.style.RelativeSizeSpan(1.6f),0,banner.length(),android.text.Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
     banner.append('\n').append(gateReasons);
     gateBanner.setText(banner); gateBannerShown=gateReasons;
    }
    // Beside the HUD card, right-aligned; touch play drops it under the corner buttons and the World Map / Journal row.
    int free=screenWidth-(margin+width+margin)-margin;
    int bannerWidth=Math.max(Math.round(260*density),Math.min(Math.round(440*density),free));
    int bannerTop=touchMode?Math.round(136*density):margin;
    FrameLayout.LayoutParams gp=(FrameLayout.LayoutParams)gateBanner.getLayoutParams();
    if(gp.width!=bannerWidth || gp.topMargin!=bannerTop || gp.rightMargin!=margin) { gp.width=bannerWidth; gp.setMargins(0,bannerTop,margin,0); gateBanner.setLayoutParams(gp); }
   } else gateBannerShown="";
   gateBanner.setVisibility(showGate?View.VISIBLE:View.GONE);
  }
  if(paused && pauseFooter!=null) {
   FrameLayout.LayoutParams footerParams=(FrameLayout.LayoutParams)pauseFooter.getLayoutParams();
   if(footerParams.width!=width || footerParams.height!=ViewGroup.LayoutParams.WRAP_CONTENT || footerParams.gravity!=gravity || footerParams.topMargin!=margin+height || footerParams.leftMargin!=margin || footerParams.rightMargin!=margin) {
    footerParams.width=width; footerParams.height=ViewGroup.LayoutParams.WRAP_CONTENT; footerParams.gravity=gravity; footerParams.setMargins(margin,margin+height,margin,margin); pauseFooter.setLayoutParams(footerParams);
   }
  }
  actionScroll.setVisibility(!assigned && (!mapIsOpen || paused)?View.VISIBLE:View.GONE);
  boolean retreatNow=inWorld && retreatAvailable();
  if(!assigned || known!=lastActionBarKnown || assigned!=lastActionBarAssigned || inWorld!=lastActionBarInWorld || paused!=lastActionBarPaused || genoSceneShown!=lastActionBarGeno || retreatNow!=lastActionBarRetreat || snapshot[126]!=lastActionBarOpeningStage) {
   lastActionBarKnown=known; lastActionBarAssigned=assigned; lastActionBarInWorld=inWorld; lastActionBarPaused=paused; lastActionBarGeno=genoSceneShown; lastActionBarRetreat=retreatNow; lastActionBarOpeningStage=snapshot[126];
   LinearLayout actions=(LinearLayout)actionScroll.getChildAt(0);
   java.util.Map<Integer,StringBuilder> lockedByBit=assigned?null:new java.util.LinkedHashMap<>();
   for(int i=0;i<actions.getChildCount();i++) {
    View action=actions.getChildAt(i); action.setVisibility(View.VISIBLE);
    boolean lockedButton=action.getTag() instanceof Integer && (known&(Integer)action.getTag())==0;
    if(action instanceof Button) {
     String label=((Button)action).getText().toString();
     action.setEnabled((!genoSceneShown || label.toLowerCase(java.util.Locale.ROOT).contains("pause") || label.equalsIgnoreCase("Interact")) && !lockedButton);
     ((Button)action).setTextColor(lockedButton?GlassTextStylePolicy.LOCKED_TEXT_ARGB:GlassTextStylePolicy.CREAM_ARGB);
     ((Button)action).setBackground(ramenPlaque(lockedButton?GlassTextStylePolicy.buttonLockedArgb(highContrastUi):GlassTextStylePolicy.buttonArgb(highContrastUi)));
    }
    if(action instanceof Button && ((Button)action).getText().toString().equalsIgnoreCase("restart fight") && !restartable()) action.setVisibility(View.GONE);
    if(inWorld && action instanceof Button) {String t=((Button)action).getText().toString().toLowerCase(java.util.Locale.ROOT);if(t.equals("pick up eggs")||t.equals("return to market")){((Button)action).setText(retreatNow?"RETURN TO MARKET":"PICK UP EGGS");t=((Button)action).getText().toString().toLowerCase(java.util.Locale.ROOT);}boolean navigation=t.equals("left")||t.equals("right")||t.equals("up")||t.equals("down")||t.equals("interact")||t.equals("npc chat")||t.equals("ramen counter")||t.equals("pick up eggs")||t.equals("return to market")||t.equals("dodge / back")||(paused&&t.startsWith("menu:"));action.setVisibility(navigation?View.VISIBLE:View.GONE);}
    if(action instanceof Button && ((Button)action).getText().toString().equalsIgnoreCase("skip arrival") && snapshot[126]!=1) action.setVisibility(View.GONE);
    if(!assigned && lockedButton && action.getVisibility()==View.VISIBLE && action instanceof Button) { int tag=(Integer)action.getTag(); StringBuilder names=lockedByBit.get(tag); if(names==null) lockedByBit.put(tag,names=new StringBuilder()); if(names.length()>0) names.append(", "); names.append(((Button)action).getText().toString()); }
   }
   if(!assigned) {
    StringBuilder summary=new StringBuilder();
    for(java.util.Map.Entry<Integer,StringBuilder> e:lockedByBit.entrySet()) { if(summary.length()>0) summary.append('\n'); summary.append("Locked: ").append(e.getValue()).append(" (").append(lockedReason(e.getKey())).append(')'); }
    lockedSummary=summary.length()==0?null:summary.toString();
   } else lockedSummary=null;
  }
  practiceGuard.setVisibility(touchPractice?View.VISIBLE:View.GONE);
  String skipLabel=touchOpeningPractice?"Hold to skip tutorial":"Hold to skip warm-up";
  if(!skipLabel.contentEquals(practiceSkip.getText())) practiceSkip.setText(skipLabel);
  practiceSkip.setVisibility(showPracticeSkip?View.VISIBLE:View.GONE);
  if(!showPracticeSkip) {
   boolean released;
   synchronized(inputLock) {
    released=touchPracticeGuard || touchPracticeSkip;
    touchPracticeGuard=touchPracticeSkip=false; touchPracticePointers[0]=touchPracticePointers[1]=0;
   }
   if(released) publish();
  }
  int touchActor=MenuControls.actor(controllers.assignments.devices);
  hud.menuControls(touchMode&&!paused&&menuActive(),counterPanel>=2&&counterPanel<=4,"Touch: P"+(touchActor+1)+" "+playerName(touchActor));
  hud.counterControls(touchMode&&!paused&&inCounter&&!inCooking&&!inChallenge&&counterPanel==1,!paused&&inCounter&&!inCooking&&!inChallenge?counterMenuHint(touchActor):"");
 }
 private static final Float NO_AXIS=0f; // D9: getOrDefault(axis,0f) boxed a new Float per call (about 100 per stick event: publish runs twice per event over 12 slots); one shared zero reads the same
 private void publish() {
  if(controllers==null) return;
  synchronized(inputLock) {
   presence=0;
   for(int p=0;p<12;p++) {
    if(controllers.assignments.identities[p]!=null) presence|=1<<p;
    int id=controllers.assignments.devices[p]; Map<Integer,Float> axes=controllers.axes.getOrDefault(id,Collections.emptyMap());
    boolean inMenuAxis=menuActive() || choiceModalCached || (bossSuite && !fightActiveCached);
    pending[p*STRIDE]=inMenuAxis?MenuControls.horizontal(axes.getOrDefault(MotionEvent.AXIS_X,NO_AXIS),axes.getOrDefault(MotionEvent.AXIS_HAT_X,NO_AXIS),menuLeftHeld[p],menuRightHeld[p]):axes.getOrDefault(MotionEvent.AXIS_X,NO_AXIS);
    pending[p*STRIDE+1]=inMenuAxis?MenuControls.vertical(axes.getOrDefault(MotionEvent.AXIS_Y,NO_AXIS),axes.getOrDefault(MotionEvent.AXIS_HAT_Y,NO_AXIS),menuUpHeld[p],menuDownHeld[p]):axes.getOrDefault(MotionEvent.AXIS_Y,NO_AXIS);
    pending[p*STRIDE+2]=axes.getOrDefault(MotionEvent.AXIS_Z,NO_AXIS); pending[p*STRIDE+3]=axes.getOrDefault(MotionEvent.AXIS_RZ,NO_AXIS);
    pending[p*STRIDE+5]=id>=0?1:0;
    pending[p*STRIDE+9]=(interacting[p]||interactLatched[p])?1:0;
    pending[p*STRIDE+7]=chargeHeld[p] && triggerArmed[p]?1:0;
    pending[p*STRIDE+10]=guardHeld[p]?1:0; // Guard is a held input, like charge; never cleared as a one-shot
    pending[p*STRIDE+12]=aimHeld(p)?1:0; // L2 held: aim mode in fights (the native side ignores it elsewhere)
    if(id<0 && !(p==0 && touchPlayer)) { collectPending&=~(1<<p); pending[p*STRIDE+4]=pending[p*STRIDE+6]=pending[p*STRIDE+7]=pending[p*STRIDE+9]=pending[p*STRIDE+10]=pending[p*STRIDE+11]=pending[p*STRIDE+12]=0; exploreKeyHeld[p]=false; chargeHeld[p]=chargeButton[p]=interacting[p]=guardHeld[p]=false; pending[p*STRIDE+9]=0; if(controllers.assignments.identities[p]!=null) { triggerArmed[p]=false; pending[p*STRIDE+8]=1; } }
   }
   if(touchPlayer && controllers.assignments.devices[0]<0) {
    presence|=1; pending[0]=touchX; pending[1]=touchZ; pending[5]=1;
    if(touchPracticeGuard || touchPracticeSkip || touchCombatGuard) pending[10]=1;
    if(touchPracticeSkip || touchCombatAim) pending[12]=1;
    if(touchCombatCharge) pending[7]=1;
    if(touchCombatAim) { pending[2]=touchAimX; pending[3]=touchAimZ; }
   }
  }
 }
 // L2 aim-hold: the left trigger past half travel, or the Explore key held (a remapped or digital L2).
 private boolean aimHeld(int p) {
  if(exploreKeyHeld[p]) return true;
  int id=controllers.assignments.devices[p]; if(id<0) return false;
  Map<Integer,Float> a=controllers.axes.getOrDefault(id,Collections.emptyMap());
  return a.getOrDefault(MotionEvent.AXIS_LTRIGGER,NO_AXIS)>=.5f || a.getOrDefault(MotionEvent.AXIS_BRAKE,NO_AXIS)>=.5f;
 }
 // A live boss fight (opening Golden Chicken, rematch, or regional): L2 aims here instead of exploring.
 // Uses the GL thread's cached Session::bossFightActive (a live opening/rematch fight or any regional
 // fight): the post-fight results screen is NOT a fight, so L2 explores there as its HUD says (review finding).
 private boolean inFight() { return fightActiveCached; }
 private float triggerValue(int p) {
  int id=controllers.assignments.devices[p]; InputDevice d=id>=0?InputDevice.getDevice(id):null;
  if(d==null) return 0;
  float digital=chargeButton[p]?1f:0f;
  if(controllers.keyCodeFor(id,"Charge")!=KeyEvent.KEYCODE_BUTTON_R2) return digital;
  Map<Integer,Float> a=controllers.axes.getOrDefault(id,Collections.emptyMap());
  if(d.getMotionRange(MotionEvent.AXIS_RTRIGGER,InputDevice.SOURCE_JOYSTICK)!=null) return Math.max(digital,a.getOrDefault(MotionEvent.AXIS_RTRIGGER,NO_AXIS));
  if(d.getMotionRange(MotionEvent.AXIS_GAS,InputDevice.SOURCE_JOYSTICK)!=null) return Math.max(digital,a.getOrDefault(MotionEvent.AXIS_GAS,NO_AXIS));
  return digital;
 }
 private void cancelControls() {
  touchX=touchZ=0; touchDirectionMask=0; java.util.Arrays.fill(touchDirectionPointers,0); touchInteractPointers=0; surfaceDragPointer=-1;
  Arrays.fill(menuUpHeld,false); Arrays.fill(menuDownHeld,false); Arrays.fill(menuLeftHeld,false); Arrays.fill(menuRightHeld,false); Arrays.fill(touchMenuNav,0);
  Arrays.fill(interacting,false); Arrays.fill(chargeHeld,false); Arrays.fill(chargeButton,false); Arrays.fill(triggerArmed,false); Arrays.fill(guardHeld,false);
  Arrays.fill(exploreKeyHeld,false);
  synchronized(inputLock) { touchPracticeGuard=touchPracticeSkip=false; clearTouchCombatInput(); clearTouchCue(); collectPending=0; for(int p=0;p<12;p++) { pending[p*STRIDE+4]=pending[p*STRIDE+6]=pending[p*STRIDE+7]=pending[p*STRIDE+9]=pending[p*STRIDE+10]=pending[p*STRIDE+11]=pending[p*STRIDE+12]=0; pending[p*STRIDE+8]=1; } }
  controllers.feedback.stopAll(); controllers.clearInput();
 }
 private void updateRendering() {
  if(!paused) lastPauseSpoken=null; // re-pausing re-speaks the selection; every resume path funnels through here
  if(!paused && controllers!=null) controllers.reclaim=-1; // D7: an armed pause-menu reclaim never survives unpausing: a stale arm would suppress join-on-any-button for every unassigned controller until answered.
  if(surface==null && vulkanSurface==null) return; // Vulkan wiring Batch A fix: the pump must start on the Vulkan path too (surface stays null there); queueRenderEvent/requestFrame already route by backend
  boolean running=focused&&!paused; hudDirty=true; if(music!=null) music.active(running);
  if(PerfCapturePolicy.logWindows(focused,paused,graphicsProbe)) queueRenderEvent(()->{ last=0; accumulator=0; }); // same as running outside the probe; a refocused probe must not time its unfocused gap (T2)
  framePump=focused && (!paused || graphicsProbe);
  Choreographer.getInstance().removeFrameCallback(renderTick); renderBudget.resetClock();
  if(framePump) Choreographer.getInstance().postFrameCallback(renderTick);
  requestFrame();
 }
 private void togglePause() { paused=!paused; if(!paused) { journalTargets=null; journalCursor=-1; journalTargetsLoaded=false; } restartArmed=false; returnArmed=false; menuNavigation.reset(); menuNavigationX.reset(); lastPauseMoveAt=-1; cancelControls(); if(paused && voice!=null) voice.stop(); if(paused) videoPauseForMenu(); else videoResumeFromMenu(); updateRendering(); }
 private int visiblePauseFeatures() {
  int features=bossSuite?PauseMenu.suiteMask(fightActiveCached)
    :(resetRequested?PauseMenu.BASELINE:knownPauseFeatures()) | (restartable()?PauseMenu.RESTART_BIT:0);
  return features | PauseMenu.TOGGLE_TEXT_BIT;
 }
 private boolean restartable() { return !(bossSuite && !fightActiveCached) && PauseMenu.restartable(inOpening,inCounter,inSoy,inBuilder,inChallenge,inCooking,inWorld,inFortune); } // Batch S0, A7: Restart fight is offered while any fight is paused, opening or regional; the predicate lives in PauseMenu so the Java checks pin it. Batch S1: never offered on the suite select/results screens (no fight is live there).
 private void refreshPauseHud() { hudDirty=true; requestFrame(); }
 private void toggleMapFor(int player) {
  if(player==0 && touchSlotAvailable() && !mapOpen()) {
   touchPlayer=true;
   publish();
  }
  if(mapToggle(player)) {
   mapHatDir=0;
   mapDestination(12);
   refreshPauseHud();
  }
 }
 private void openJournal() {
  pausePanel=2;
  journalTargetsLoaded=false;
  controllers.reclaim=-1;
 }
 private void toggleJournalQuest() {
  ensureJournalTargets();
  if(JournalBridgePolicy.cursorPickable(journalTargets,journalCursor))
   toggleActiveQuest(JournalBridgePolicy.cursorQuest(journalTargets,journalCursor));
 }
 // Batch C (R2): the S2 journal cursor list, loaded once per journal-panel visit (the sim is frozen while paused, so the list is stable while paused) and re-queried on every panel entry. The cursor resets to the first entry on entry and on unpause (see togglePause).
 private void ensureJournalTargets() {
  if(journalTargetsLoaded) { journalCursor=JournalBridgePolicy.clampCursor(journalCursor,journalTargets==null?0:journalTargets.size()); return; }
  journalTargets=JournalBridgePolicy.parseTargets(questJournalTargets());
  journalCursor=JournalBridgePolicy.resetCursor(journalTargets.size());
  journalTargetsLoaded=true;
 }
 // Batch C (R2): the journal-to-map bridge. The caller chain guarantees paused, journal panel, fresh ACTION_DOWN, and a bound Map key; this method enforces the assigned-slot and cursor-pickability gates, sets the pick, opens the map with the pressing player as owner (skipping the toggle when the map is already open), clears any manual destination a force-close preserved so the effective default recomputes from the live pick, then unpauses. A failed pick or a refused mapToggle aborts without unpausing; a pick set before a refused toggle stays set (the guidance line now shows the quest). No manual destination is ever set here, so the plotted area can never go stale when the pick invalidates.
 private void runJournalBridge(int p) {
  if(p<0) return;
  ensureJournalTargets();
  if(!JournalBridgePolicy.cursorPickable(journalTargets,journalCursor)) return;
  if(!setActiveQuest(JournalBridgePolicy.cursorQuest(journalTargets,journalCursor))) return;
  if(!mapOpen() && !mapToggle(p)) return;
  mapDestination(12);
  togglePause();
  refreshPauseHud();
 }
 // Voice milestone (C4) Batch 3: the pause menu speaks through the same single voice as the native surfaces. showHud is the choke point: every pause state change funnels through it, and the speakable is derived from the composed menu text, so speech and display cannot drift. The last-spoken dedup mirrors the native VoiceQueue (identical text is a no-op); the mute and the voice toggle gate here exactly as in the native poll.
 private void speakPauseMenu(String menu) {
  if(voice==null) return;
  String speakable=VoicePolicy.clean(VoicePolicy.pauseSpeakable(menu,pausePanel));
  if(speakable.isEmpty() || speakable.equals(lastPauseSpoken)) return;
  lastPauseSpoken=speakable;
  voice.setMuted(music!=null && music.muted());
  voice.speakNarrator(speakable);
 }
 private void movePauseSelection(int direction) {
  if(direction==0) return;
  lastPauseMoveAt=android.os.SystemClock.uptimeMillis();
  if(cues!=null) cues.playMenuMove(); // menu navigation was silent; the selection text and TTS carry the same news
  restartArmed=false; returnArmed=false;
  if(pausePanel==0) pauseSelection=PauseMenu.move(pauseSelection,direction,visiblePauseFeatures());
  else if(pausePanel==3) settingsSelection=PauseMenu.settingsMove(settingsSelection,direction);
  else if(pausePanel==4) { int rows=controllerReclaimSlots().length+1; controllersSelection=PauseMenu.wrapCursor(controllersSelection,direction,rows); }
  else if(pausePanel==5) qaLabSelection=PauseMenu.wrapCursor(qaLabSelection,direction,4);
  else if(pausePanel==2) { ensureJournalTargets(); journalCursor=JournalBridgePolicy.moveCursor(journalCursor,direction,journalTargets==null?0:journalTargets.size()); }
  else hudScroll.smoothScrollBy(0,Math.round(direction*64*getResources().getDisplayMetrics().density));
  refreshPauseHud();
 }
 private String pauseMenuText() { // the pause menu: entries with > on the selection, plus the open panel
  int known=visiblePauseFeatures(); pauseSelection=PauseMenu.normalize(pauseSelection,known);
  if(pausePanel==2 && !PauseMenu.visible(known,3)) pausePanel=0;
  if(pausePanel!=2) journalTargetsLoaded=false;
  StringBuilder m=new StringBuilder(touchOnly()?"PAUSE MENU (Up / Down: move | Select: choose | Back: back)\n":"PAUSE MENU (D-pad: move | Press "+glyphName("Confirm")+": select | "+glyphName("Dodge")+": back)\n");
  if(pausePanel==0) for(int i=0;i<PauseMenu.ENTRIES.length;i++) { if(PauseMenu.visible(known,i)) m.append(i==pauseSelection?"> ":"  ").append(i==PauseMenu.TOGGLE_TEXT?TextHidePolicy.toggleLabel(textHidden):PauseMenu.entryLabel(i,i==PauseMenu.RESTART?restartArmed:returnArmed,glyphName("Confirm"))).append('\n'); }
  else if(pausePanel==1) m.append(characterText());
  else if(pausePanel==2) { ensureJournalTargets(); m.append(JournalBridgePolicy.markJournalCursor(questJournalText(),journalCursor)); }
  else if(pausePanel==3) m.append(settingsText());
  else if(pausePanel==4) m.append(controllerPanelText());
  else if(pausePanel==5) m.append(qaLabText());
  return m.toString();
 }
 // Touch pause bar and controller Confirm/Back share one activation path,
 // so a touch Select carries exactly the controller confirms (restart
 // two-press arm included) and Back never strands a panel.
 private void activatePauseSelection() {
  if(pausePanel==0) activatePauseEntry();
  else if(pausePanel==3) adjustSettings(1,true);
  else if(pausePanel==4) activateControllerPanel();
  else if(pausePanel==5) activateQaLabRow();
  else if(pausePanel==2) toggleJournalQuest();
  else { pausePanel=0; controllers.reclaim=-1; }
 }
 // Settings adjust (menus depth 4): Confirm and D-pad right step
 // forward, D-pad left steps cycle rows backward; toggle rows
 // flip either way, action rows launch on Confirm only, and the
 // informational Cast row never acts (PauseMenu.settingsAdjustKind).
 private void adjustSettings(int direction,boolean fromConfirm) {
  int kind=PauseMenu.settingsAdjustKind(settingsSelection);
  if(!PauseMenu.settingsAdjustActs(kind,direction,fromConfirm)) return; // menus depth 5: ACTION rows launch on Confirm only, never D-pad right
  if(settingsSelection==0) cycleUiScale(direction); else if(settingsSelection==1) cycleRenderQuality(direction); else if(settingsSelection==2) toggleReducedMotion(); else if(settingsSelection==3) toggleHoldToMash(); else if(settingsSelection==4) toggleAutoCrossStreets(); else if(settingsSelection==5) toggleHighContrastUi(); else if(settingsSelection==7 && voice!=null) voice.toggleEnabled(); else if(settingsSelection==8 && voice!=null) { voice.cycleVoice(direction); hudDirty=true; } else if(settingsSelection==9 && voice!=null) { voice.toggleCharacterVoices(); hudDirty=true; } else if(settingsSelection==10) toggleTelemetry(); else if(settingsSelection==11) { pausePanel=5; qaLabSelection=0; hudDirty=true; } else if(settingsSelection==13) { controllers.longerPrompts=!controllers.longerPrompts; controllers.saveSettings(); setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts); hudDirty=true; } else if(settingsSelection==12) { final int pres; synchronized(inputLock) { pres=Math.max(1,presence); } queueRenderEvent(()->startFieldManual(pres)); togglePause(); }
 }
 private void backPause() {
  int target=PauseMenu.back(pausePanel,qaLabRunner.isRunning());
  if(target==5) qaLabRunner.cancel();
  else if(target==PauseMenu.BACK_RESUME) togglePause();
  else { pausePanel=target; controllers.reclaim=-1; }
 }
 private void handleBackPress() {
  if(paused) { if(cues!=null) cues.playMenuCancel(); backPause(); }
  else togglePause();
 }
 @SuppressWarnings("deprecation")
 @android.annotation.SuppressLint("GestureBackNavigation")
 @Override public void onBackPressed() { handleBackPress(); }
 private void activatePauseEntry() { // the selected menu entry acts; the World Map entry is omitted until the map exists (M12)
  pauseSelection=PauseMenu.normalize(pauseSelection,visiblePauseFeatures());
  switch(pauseSelection) {
   case 0: togglePause(); break;
   case 1: pausePanel=1; hudDirty=true; break;
   case 2: openBowlBuilderRequested=true; togglePause(); break;
   case 3: openJournal(); break;
   case 4: if(mapToggle(0)) { mapDestination(12); togglePause(); } break;
   case 5: pausePanel=3; settingsSelection=0; hudDirty=true; break;
   case 6: pausePanel=4; controllersSelection=0; hudDirty=true; break; // D7: Controller Options is now an in-game panel (reclaim + lobby row); the lobby stays one row away.
   case 7: if(returnArmed) { returnArmed=false; finish(); } else returnArmed=true; break; // two-press arm (menus depth 2); in suite mode finish() runs the exitBossSuite hygiene: Return to Main Menu is Exit Suite there (S1).
   case 8: if(restartArmed) { restartArmed=false; restartPractice(); } else restartArmed=true; break; // Ruling F8: the two-press arm applies in suite mode as well as campaign mode.
   case 9: if(bossSuite) { abandonSuiteFightRequested=true; togglePause(); } break; // S1: Back to Boss Select abandons the live suite fight; the frame loop consumes the flag on the GL thread.
   case PauseMenu.TOGGLE_TEXT: toggleTextHidden(); togglePause(); break;
  }
  refreshPauseHud();
 }
 // D7: the Controller Options panel (pausePanel 4) makes reclaim usable
 // in game. Rows: one per reclaimable slot (a reserved identity whose
 // device disconnected), plus a final row that opens the controller
 // lobby. Slot status is derived live from assignments each render, so
 // a completed or rejected reclaim shows immediately with the notice.
 private int[] controllerReclaimSlots() {
  int count=0; for(int p=0;p<Assignments.LIMIT;p++) if(controllers.assignments.identities[p]!=null && controllers.assignments.devices[p]<0) count++;
  int[] slots=new int[count]; int at=0; for(int p=0;p<Assignments.LIMIT;p++) if(controllers.assignments.identities[p]!=null && controllers.assignments.devices[p]<0) slots[at++]=p;
  return slots;
 }
 private String controllerPanelText() {
  int[] slots=controllerReclaimSlots(); int rows=slots.length+1;
  if(controllersSelection>=rows) controllersSelection=rows-1; if(controllersSelection<0) controllersSelection=0;
  StringBuilder m=new StringBuilder(touchOnly()?"CONTROLLER OPTIONS (Up / Down: move | Select: choose | Back: back)\n":"CONTROLLER OPTIONS (D-pad: move | Press "+glyphName("Confirm")+": select | "+glyphName("Dodge")+": back)\n");
  for(String action:MappingProfile.ACTIONS) m.append(action).append(": ").append(glyphKey(controllers.keyCodeFor(-1,action))).append('\n');
  m.append("Rebind from the controller lobby (main menu).\n");
  if(slots.length==0) m.append("   No disconnected reserved slots.\n");
  for(int r=0;r<slots.length;r++) m.append(r==controllersSelection?">> ":"   ").append("P").append(slots[r]+1).append(" RECLAIM: then press ").append(glyphName("Confirm")).append(" on matching controller\n");
  m.append(slots.length==controllersSelection?">> ":"   ").append("Open controller lobby\n");
  m.append(controllers.notice).append('\n');
  return m.toString();
 }
 private void activateControllerPanel() {
  int[] slots=controllerReclaimSlots(); controllersSelection=PauseMenu.clampCursor(controllersSelection,slots.length+1);
  if(controllersSelection<slots.length) { controllers.armReclaim(slots[controllersSelection]); }
  else startActivity(new android.content.Intent(this,ControllerActivity.class));
  refreshPauseHud();
 }
 private void toggleReducedMotion() { controllers.reducedMotion=!controllers.reducedMotion; reducedMotionUi=controllers.reducedMotion; controllers.saveSettings(); setReducedMotion(controllers.reducedMotion); setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts); hudDirty=true; }
 // Accessibility rows (menus refinement 2026-12-09): these options
 // already lived in the display prefs and the native session; the
 // rows make them reachable. Each toggle persists immediately and
 // re-applies to the live session, like Reduced motion.
 private void toggleHoldToMash() { holdToMash=!holdToMash; saveDisplaySettings(); setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts); hudDirty=true; }
 private void toggleAutoCrossStreets() { autoCrossStreets=!autoCrossStreets; saveDisplaySettings(); setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts); hudDirty=true; }
 private void toggleHighContrastUi() { highContrastUi=!highContrastUi; saveDisplaySettings(); applyUiScale(); hudDirty=true; } // menus depth 3: applyUiScale carries setHighContrast to the HUD card; without it the row read ON while panels stayed unchanged until a UI Scale cycle
 // Display settings (Operation Big Screen D8/D11): UI scale and render
 // quality live in a "display" prefs file, not the fight checkpoint.
 // UI Scale changes the HUD text size (Small 14sp, Normal 16sp, Large
 // 20sp); Render Quality selects the internal render resolution
 // (Performance 720p, Balanced 1080p, Automatic = Balanced until
 // DM-15 device measurements drive a dynamic choice).
 private void loadDisplaySettings() {
  android.content.SharedPreferences p=getSharedPreferences("display",MODE_PRIVATE);
  uiScale=Math.max(0,Math.min(2,p.getInt("uiScale",1)));
  renderQuality=Math.max(0,Math.min(2,p.getInt("renderQuality",1)));
  highContrastUi=p.getBoolean("highContrastUi",false);
  autoCrossStreets=p.getBoolean("autoCrossStreets",true);
  holdToMash=p.getBoolean("holdToMash",false);
 }
 private void saveDisplaySettings() { getSharedPreferences("display",MODE_PRIVATE).edit().putInt("uiScale",uiScale).putInt("renderQuality",renderQuality).putBoolean("highContrastUi",highContrastUi).putBoolean("autoCrossStreets",autoCrossStreets).putBoolean("holdToMash",holdToMash).apply(); }
 // Passive telemetry (P4): opt-in, off by default, app-specific
 // storage only, nothing leaves the device. The opt-in persists in
 // its own prefs file; a New Game wipe never touches it.
 private void initTelemetry() {
  try {
   telemetryEnabled=getSharedPreferences(TelemetryPolicy.PREFS,MODE_PRIVATE).getBoolean(TelemetryPolicy.KEY_ENABLED,TelemetryPolicy.DEFAULT_ENABLED);
   telemetryStore=new TelemetryStore(new java.io.File(getFilesDir(),TelemetryPolicy.DIR_NAME),TelemetryPolicy.MAX_FILES,TelemetryPolicy.MAX_BYTES_PER_FILE);
  } catch(RuntimeException error) { telemetryEnabled=false; telemetryStore=null; }
  if(telemetryEnabled) { configureTelemetry(true); telemetrySessionHeader(); }
 }
 @SuppressWarnings("deprecation") // getPackageInfo(String,int) works on all API levels; the flags overload needs API 33.
 private void telemetrySessionHeader() {
  if(telemetryStore==null) return;
  String versionName="unknown"; int versionCode=0;
  try { android.content.pm.PackageInfo info=getPackageManager().getPackageInfo(getPackageName(),0); versionName=info.versionName; versionCode=info.versionCode; } catch(Exception ignored) {}
  String abi=android.os.Build.SUPPORTED_ABIS.length>0?android.os.Build.SUPPORTED_ABIS[0]:"unknown";
  telemetryStore.append(TelemetryRecords.sessionHeader(getPackageName(),versionName,versionCode,android.os.Build.MODEL,android.os.Build.VERSION.SDK_INT,abi,System.currentTimeMillis())+"\n");
 }
 private void toggleTelemetry() {
  telemetryEnabled=!telemetryEnabled;
  getSharedPreferences(TelemetryPolicy.PREFS,MODE_PRIVATE).edit().putBoolean(TelemetryPolicy.KEY_ENABLED,telemetryEnabled).apply();
  if(telemetryEnabled) { configureTelemetry(true); telemetrySessionHeader(); }
  else { telemetryDrainToStore(); configureTelemetry(false); }
  hudDirty=true;
 }
 private void telemetryDrainToStore() {
  if(telemetryStore==null) return;
  try { String batch=telemetryDrain(); if(batch!=null && !batch.isEmpty()) telemetryStore.append(batch); } catch(RuntimeException ignored) {}
 }
 private void telemetryWindow(int bossState,int players) {
  if(!telemetryEnabled || telemetryStore==null) return;
  telemetryDrainToStore();
  try { telemetryStore.append(TelemetryRecords.timingWindow(++telemetryTimingSeq,600,frameTiming.intervalPercentile(.5),frameTiming.intervalPercentile(.95),frameTiming.intervalPercentile(.99),frameTiming.intervalPercentile(1),frameTiming.submissionPercentile(.5),frameTiming.submissionPercentile(.95),frameTiming.submissionPercentile(.99),bossState,players,System.currentTimeMillis())+"\n"); } catch(RuntimeException ignored) {}
 }
 private float uiScaleTextSize() { return uiScale==0?14f:uiScale==2?20f:16f; }
 private void applyUiScale() { runOnUiThread(()->{ if(hud!=null) { hud.setTextSize(uiScaleTextSize()); hud.setHighContrast(highContrastUi); } if(pauseFooter!=null) pauseFooter.setTextSize(14f*uiScaleTextSize()/16f); if(pauseFooterPanel!=null) pauseFooterPanel.setColor(GlassTextStylePolicy.panelArgb(highContrastUi)); float touchSize=12f*PromptLabels.uiScaleFactor(uiScale); if(textToggle!=null) textToggle.setTextSize(touchSize); if(worldPause!=null) { worldPause.setTextSize(touchSize); worldPause.setBackground(ramenPlaque(GlassTextStylePolicy.buttonArgb(highContrastUi))); } if(qtePrompt!=null) { qtePrompt.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GlassTextStylePolicy.qteArgb(highContrastUi))); qtePrompt.setTextSize(PromptLabels.cueTextSizeSp(lastCueStatus,uiScale)); if(qtePrompt.getLayoutParams() instanceof FrameLayout.LayoutParams) { FrameLayout.LayoutParams promptLayout=(FrameLayout.LayoutParams)qtePrompt.getLayoutParams(); float density=getResources().getDisplayMetrics().density; float cueScale=PromptLabels.uiScaleFactor(uiScale); promptLayout.width=Math.round(350*density*cueScale); promptLayout.height=Math.round(180*density*cueScale); qtePrompt.setLayoutParams(promptLayout); } setQteGlyph(lastQteGlyph); } scaleTouchBar(actionScroll!=null&&actionScroll.getChildCount()>0?(android.view.ViewGroup)actionScroll.getChildAt(0):null,touchSize); scaleTouchBar(touchWorldBar,touchSize); scaleTouchBar(touchCombatBar,touchSize); refreshTextToggle(); }); } // accessibility depth 4: every GameActivity touch surface follows UI Scale and high contrast, not only the HUD card
 // One derivation for touch-bar buttons: text size from UI Scale, fill
 // from high contrast. Locked action buttons keep their locked fill
 // (and locked text) so scaling never un-greys a locked button; the
 // Locked summary line still names the reason in text.
 private void scaleTouchBar(android.view.ViewGroup bar,float touchSize) {
  if(bar==null) return;
  for(int i=0;i<bar.getChildCount();i++) {
   android.view.View child=bar.getChildAt(i);
   if(child instanceof Button) {
    Button button=(Button)child;
    boolean locked=button.getTag() instanceof Integer && (lastActionBarKnown&(Integer)button.getTag())==0;
    button.setTextSize(touchSize);
    button.setBackground(ramenPlaque(locked?GlassTextStylePolicy.buttonLockedArgb(highContrastUi):GlassTextStylePolicy.buttonArgb(highContrastUi)));
   }
  }
 }
 private void cycleUiScale(int direction) { uiScale=PauseMenu.cycleValue(uiScale,direction,3); saveDisplaySettings(); applyUiScale(); hudDirty=true; }
 private void cycleRenderQuality(int direction) { renderQuality=PauseMenu.cycleValue(renderQuality,direction,3); saveDisplaySettings(); setRenderQuality(renderQuality); hudDirty=true; }
 private String settingsText() {
  StringBuilder s=new StringBuilder(touchOnly()?"SETTINGS (Up / Down: move | Select: change | Back: back)\n":"SETTINGS (D-pad up/down: move | Left/Right or Press "+glyphName("Confirm")+": change | "+glyphName("Dodge")+": back)\n");
  s.append(settingsSelection==0?">> ":"   ").append("UI Scale: ").append(uiScale==0?"Small":uiScale==2?"Large":"Normal").append('\n');
  s.append(settingsSelection==1?">> ":"   ").append("Render Quality: ").append(renderQuality==0?"Performance":renderQuality==2?"Automatic":"Balanced").append('\n');
  s.append(settingsSelection==2?">> ":"   ").append("Reduced motion: ").append(controllers.reducedMotion?"ON":"OFF").append('\n');
  s.append(settingsSelection==3?">> ":"   ").append("Hold to mash (QTE): ").append(holdToMash?"ON":"OFF").append('\n');
  s.append(settingsSelection==4?">> ":"   ").append("Auto-cross open streets: ").append(autoCrossStreets?"ON":"OFF").append('\n');
  s.append(settingsSelection==5?">> ":"   ").append("High contrast panels: ").append(highContrastUi?"ON":"OFF").append('\n');
  s.append(settingsSelection==6?">> ":"   ").append("Cast Gameplay: System screen mirroring\n");
  s.append(settingsSelection==7?">> ":"   ").append("Reading voice: ").append(voice!=null?VoicePolicy.readingVoiceLabel(voice.enabled(),voice.ready(),voice.failed()):"OFF (unavailable)").append('\n');
  s.append(settingsSelection==8?">> ":"   ").append("Voice style: ").append(voice!=null?VoicePolicy.voiceStyleLabel(voice.currentVoiceLabel(),voice.voiceCount(),voice.failed()):"Unavailable").append('\n');
  s.append(settingsSelection==9?">> ":"   ").append("Character voices: ").append(voice!=null&&voice.characterVoicesEnabled()?"ON":"OFF").append('\n');
  s.append(settingsSelection==10?">> ":"   ").append("Passive telemetry: ").append(telemetryEnabled?"ON":"OFF").append('\n');
  s.append(settingsSelection==11?">> ":"   ").append("RAMEN QA LAB: on-demand device checks\n");
  s.append(settingsSelection==12?">> ":"   ").append("21-Lesson Field Manual: replay full moves guide\n");
  s.append(settingsSelection==13?">> ":"   ").append("Longer prompts: ").append(controllers.longerPrompts?"ON":"OFF").append('\n');
  if(settingsSelection==1) s.append("   Automatic currently applies Balanced until device\n   measurements drive a dynamic choice.\n");
  if(settingsSelection==3) s.append("   Quick-time prompts accept holding the button\n   instead of mashing it.\n");
  if(settingsSelection==4) s.append("   Walking into an open gate crosses to the next\n   district without a Confirm press. Guarded gates\n   still stop you.\n");
  if(settingsSelection==5) s.append("   Darker, more opaque text panels for legibility.\n");
  if(settingsSelection==6) s.append("   Informational only: Confirm changes nothing here.\n   Use Android Quick Settings > Screen cast. It mirrors the\n   whole screen, not just the game, and shares notifications.\n   App-only casting (Ramen Time Cast) is not built yet.\n");
  if(settingsSelection>=7 && settingsSelection<=9 && voice==null) s.append("   Voice is unavailable on this device; Confirm\n   changes nothing on this row.\n");
  if(settingsSelection==7 && music!=null && music.muted()) s.append("   Music is muted, and the reading voice honors the music mute.\n");
  if(settingsSelection==8 && voice!=null) s.append(VoicePolicy.voiceStyleActs(voice.voiceCount(),voice.ready())?"   Picks the highest-quality local neural voice on this device.\n   "+(touchOnly()?"Select cycles":"Press "+glyphName("Confirm")+" to cycle")+" through installed natural voices.\n":"   Only one usable voice is installed on this device,\n   so there is nothing to cycle through.\n");
  if(settingsSelection==9) s.append("   Gives NPCs, ramen chefs, and bosses their own distinct voices.\n");
  if(settingsSelection==10) s.append("   Records frame and thermal summaries on this device only.\n   Nothing leaves the device.\n");
  if(settingsSelection==11) s.append("   One-tap checks that run only when you tap them.\n   Nothing runs on its own; your save is never touched.\n");
  if(settingsSelection==13) s.append("   Gives timed prompts half a second more. Applies to\n   boss cinematics and moves practice.\n");
  return s.toString();
 }
 // RAMEN QA LAB (validation P5): one-tap on-device checks. Every
 // check runs ONLY on an explicit tap, on a daemon worker thread,
 // against scratch state; nothing here runs on launch, in the
 // background, or on a timer, and nothing touches the player's
 // save. Results are recorded to the qa/ directory via the P4
 // store mechanism (same retention caps, separate directory and
 // filename prefix); retrieval is Boss's explicit adb pull.
 private String qaLabText() {
  qaLabSelection=PauseMenu.clampCursor(qaLabSelection,4);
  StringBuilder s=new StringBuilder(touchOnly()?"RAMEN QA LAB (Up / Down: move | Select: run | Back: back)\n":"RAMEN QA LAB (D-pad: move | Press "+glyphName("Confirm")+": run | "+glyphName("Dodge")+": back)\n");
  boolean running=qaLabRunner.isRunning();
  for(int i=0;i<3;i++) {
   String value=running && QaLabPolicy.CHECKS[i].equals(qaLabRunner.runningCheck())?"RUNNING...":qaLabRunner.lastOutcome(QaLabPolicy.CHECKS[i]);
   if(value==null) value="Not run yet";
   s.append(qaLabSelection==i?">> ":"   ").append(QaLabPolicy.NAMES[i]).append(": ").append(value).append('\n');
  }
  s.append(qaLabSelection==3?">> ":"   ").append(running?"STOP: cancel the running check":"Back: return to Settings").append('\n');
  if(qaLabSelection<3) {
   appendQaFootnote(s,QaLabPolicy.NOTES[qaLabSelection]);
   String summary=qaLabRunner.lastSummary(QaLabPolicy.CHECKS[qaLabSelection]);
   if(summary!=null) appendQaFootnote(s,summary);
  }
  return s.toString();
 }
 private void appendQaFootnote(StringBuilder s,String text) {
  // Wrap at ~52 columns so the footnote reads on the HUD; every
  // line keeps the 3-space indent the voice parser expects.
  StringBuilder line=new StringBuilder("   ");
  for(String word:text.split(" ")) {
   if(line.length()>3 && line.length()+1+word.length()>55) { s.append(line).append('\n'); line=new StringBuilder("   "); }
   if(line.length()>3) line.append(' ');
   line.append(word);
  }
  s.append(line).append('\n');
 }
 private void activateQaLabRow() {
  qaLabSelection=PauseMenu.clampCursor(qaLabSelection,4);
  if(qaLabRunner.isRunning()) { if(qaLabSelection==3) qaLabRunner.cancel(); return; } // only STOP acts while a check runs
  if(qaLabSelection==3) { pausePanel=3; settingsSelection=PauseMenu.SETTINGS_QA_LAB; controllers.reclaim=-1; return; } // Back returns to the Settings row that opened the Lab
  startQaCheck(QaLabPolicy.CHECKS[qaLabSelection]);
 }
 // Lint ThreadConstraint false positive: the worker below calls runRenderCheck, which only
 // touches the GLSurfaceView through requestRender()/queueEvent(), both documented thread-safe.
 @android.annotation.SuppressLint("ThreadConstraint")
 private void startQaCheck(String checkId) {
  if(!qaLabRunner.start(checkId)) return; // already running, or not a check
  final int generation=qaLabRunner.generation();
  final long startedMs=System.currentTimeMillis();
  refreshPauseHud(); // shows RUNNING on the selected row
  Thread worker=new Thread(()->{
   QaLabRunner.Verdict verdict;
   try {
    if(QaLabPolicy.CHECK_REPLAY.equals(checkId)) verdict=runReplayCheck();
    else if(QaLabPolicy.CHECK_CODEC.equals(checkId)) verdict=runCodecCheck();
    else verdict=runRenderCheck();
    if(qaLabRunner.cancelRequested()) verdict=cancelledQaVerdict();
   } catch(Exception error) {
    verdict=new QaLabRunner.Verdict(QaLabPolicy.ERROR,"exception: "+String.valueOf(error),"ERROR: "+String.valueOf(error));
   }
   final long finishedMs=System.currentTimeMillis();
   final QaLabRunner.Verdict done=verdict;
   recordQaResult(checkId,done,startedMs,finishedMs);
   runOnUiThread(()->{
    if(qaLabRunner.generation()!=generation) return; // a newer run started; the stale result must not overwrite the panel
    qaLabRunner.finish(checkId,done.outcome,done.summary);
    refreshPauseHud();
   });
  });
  worker.setDaemon(true);
  worker.start();
 }
 private QaLabRunner.Verdict cancelledQaVerdict() { return new QaLabRunner.Verdict(QaLabPolicy.CANCELLED,"cancelled by the player","CANCELLED"); }
 private QaLabRunner.Verdict runReplayCheck() {
  String text;
  try { text=readQaReplayAsset(); } catch(Exception error) { return new QaLabRunner.Verdict(QaLabPolicy.ERROR,"cannot read the replay asset: "+String.valueOf(error),"ERROR: cannot read the replay asset"); }
  if(qaLabRunner.cancelRequested()) return cancelledQaVerdict();
  String run1=qaRunReplayOnce(text);
  if(qaLabRunner.cancelRequested()) return cancelledQaVerdict();
  String run2=qaRunReplayOnce(text);
  return QaLabRunner.replayVerdict(run1,run2);
 }
 private String readQaReplayAsset() throws java.io.IOException {
  java.io.ByteArrayOutputStream body=new java.io.ByteArrayOutputStream();
  try(java.io.InputStream in=getAssets().open(QaLabPolicy.REPLAY_ASSET_PATH)) {
   byte[] buffer=new byte[8192]; int read;
   while((read=in.read(buffer))>=0) body.write(buffer,0,read);
  }
  return body.toString("UTF-8");
 }
 private QaLabRunner.Verdict runCodecCheck() {
  if(qaLabRunner.cancelRequested()) return cancelledQaVerdict();
  return QaLabRunner.codecVerdict(qaCodecRoundTrip());
 }
 private QaLabRunner.Verdict runRenderCheck() {
  // Arm + scene on the GL thread, in order, then poll for the
  // one-frame capture. The scene restore runs on EVERY exit path.
  if(!runOnGlThreadAndWait(()->{ qaArmRenderProbe(); setGraphicsProbeScene(QaLabPolicy.RENDER_PROBE_SCENE); },2000))
   return new QaLabRunner.Verdict(QaLabPolicy.ERROR,"could not arm the render probe","ERROR: could not arm the render probe");
  if(qaLabRunner.cancelRequested()) { restoreProbeScene(); return cancelledQaVerdict(); }
  long deadline=System.currentTimeMillis()+QaLabPolicy.RENDER_DEADLINE_MS;
  String result=null;
  while(true) {
   if(qaLabRunner.cancelRequested()) { restoreProbeScene(); return cancelledQaVerdict(); }
   try { requestFrame(); } catch(RuntimeException ignored) {}
   result=qaRenderProbeResult();
   if(result!=null && "1".equals(QaLabRunner.parseResultLine(result).get("captured"))) break;
   if(System.currentTimeMillis()>=deadline) break;
   try { Thread.sleep(QaLabPolicy.RENDER_POLL_MS); } catch(InterruptedException ignored) { Thread.currentThread().interrupt(); restoreProbeScene(); return new QaLabRunner.Verdict(QaLabPolicy.ERROR,"interrupted while waiting for the frame","ERROR: interrupted"); }
  }
  restoreProbeScene();
  java.util.Map<String,String> fields=QaLabRunner.parseResultLine(result);
  return QaLabRunner.renderVerdict("1".equals(fields.get("captured")),parseQaLong(fields.get("draws")),(int)parseQaLong(fields.get("gl_error")),qaProbeScene());
 }
 private void restoreProbeScene() {
  runOnGlThreadAndWait(()->setGraphicsProbeScene(0),2000);
  try { requestFrame(); } catch(RuntimeException ignored) {} // repaint the normal scene
 }
 private boolean runOnGlThreadAndWait(Runnable task,long timeoutMs) {
  // Bounded: a gone surface or a stuck GL thread reports ERROR,
  // never hangs the panel. The task runs on the GL thread, so
  // scene changes stay ordered with frames.
  final Object gate=new Object(); final boolean[] done={false};
  try { queueRenderEvent(()->{ try { task.run(); } finally { synchronized(gate) { done[0]=true; gate.notifyAll(); } } }); }
  catch(RuntimeException ignored) { return false; }
  long deadline=System.currentTimeMillis()+timeoutMs;
  synchronized(gate) {
   while(!done[0]) {
    long left=deadline-System.currentTimeMillis();
    if(left<=0) return false;
    try { gate.wait(left); } catch(InterruptedException ignored) { Thread.currentThread().interrupt(); return false; }
   }
  }
  return true;
 }
 private static long parseQaLong(String value) { if(value==null) return -1; try { return Long.parseLong(value); } catch(NumberFormatException ignored) { return -1; } }
 private void recordQaResult(String checkId,QaLabRunner.Verdict verdict,long startedMs,long finishedMs) {
  try {
   if(qaLabStore==null) qaLabStore=new TelemetryStore(new java.io.File(getFilesDir(),QaLabPolicy.DIR_NAME),QaLabPolicy.MAX_FILES,QaLabPolicy.MAX_BYTES_PER_FILE,QaLabPolicy.FILE_PREFIX);
   String versionName="unknown"; int versionCode=0;
   try { android.content.pm.PackageInfo info=getPackageManager().getPackageInfo(getPackageName(),0); versionName=info.versionName; versionCode=info.versionCode; } catch(Exception ignored) {}
   String abi=android.os.Build.SUPPORTED_ABIS.length>0?android.os.Build.SUPPORTED_ABIS[0]:"unknown";
   qaLabStore.append(QaLabRecords.qaRun(getPackageName(),versionName,versionCode,android.os.Build.MODEL,android.os.Build.VERSION.SDK_INT,abi,checkId,startedMs)+"\n"+QaLabRecords.qaResult(++qaLabSeq,checkId,verdict.outcome,startedMs,finishedMs,finishedMs-startedMs,verdict.detail)+"\n");
  } catch(RuntimeException ignored) {} // a storage failure must never affect the game or the panel
 }
 // Window height (Operation Big Screen D1): the HUD is half the
 // current WINDOW, not half the display. WindowMetrics (API 30+)
 // returns the window bounds; older devices fall back to the display.
 private int windowHeightPx() {
  if(android.os.Build.VERSION.SDK_INT>=30) return getWindowManager().getCurrentWindowMetrics().getBounds().height();
  return getResources().getDisplayMetrics().heightPixels;
 }
 private void restartPractice() { cancelControls(); videoStopSilent(); restartPractice=true; paused=false; updateRendering(); }
 private void showRestartDialog() { android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setMessage("Restart the fight? Fight progress will be lost. Campaign progress is safe.").setPositiveButton("Restart fight",(d,w)->restartPractice()).setNegativeButton("Cancel",null).create(); dialog.show(); Button cancel=dialog.getButton(android.app.AlertDialog.BUTTON_NEGATIVE); if(cancel!=null) cancel.requestFocus(); }
 private void showReplayOpeningDialog() { android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setMessage("Replay the opening? The current fight will be reset. Campaign progress is safe.").setPositiveButton("Replay opening",(d,w)->{ cancelControls(); videoStopSilent(); replayOpening=true; paused=false; updateRendering(); }).setNegativeButton("Cancel",null).create(); dialog.show(); Button cancel=dialog.getButton(android.app.AlertDialog.BUTTON_NEGATIVE); if(cancel!=null) cancel.requestFocus(); }
 private void replayOpening() { showReplayOpeningDialog(); }
 // The controller touchpad (Boss play-test 2026-12-13): a click hides the text panel and reads it aloud
 // in the narrator voice; the next click shows it again. Every touchpad event is consumed so the pad's
 // pointer never taps an on-screen button.
 private boolean isSonyTouchpad(InputDevice device) {
  if(device==null) return false;
  boolean touchpad=device.supportsSource(InputDevice.SOURCE_TOUCHPAD);
  boolean mouse=device.supportsSource(InputDevice.SOURCE_MOUSE);
  boolean gamepad=device.supportsSource(InputDevice.SOURCE_GAMEPAD) || device.supportsSource(InputDevice.SOURCE_JOYSTICK);
  return TextHidePolicy.padTouchpad(device.getVendorId(),touchpad,mouse,gamepad);
 }
 private void updateTouchpadCapture() {
  if(android.os.Build.VERSION.SDK_INT<37 || rootLayout==null) return;
  boolean capture=false;
  if(focused) for(int id:InputDevice.getDeviceIds()) {
   if(isSonyTouchpad(InputDevice.getDevice(id))) { capture=true; break; }
  }
  if(capture && !rootLayout.hasPointerCapture()) {
   if(!rootLayout.hasFocus()) rootLayout.requestFocus();
   rootLayout.requestPointerCapture(View.POINTER_CAPTURE_MODE_ABSOLUTE);
  } else if(!capture && rootLayout.hasPointerCapture()) rootLayout.releasePointerCapture();
 }
 private boolean fromPadTouchpad(MotionEvent e) {
  return (e.isFromSource(InputDevice.SOURCE_TOUCHPAD) || e.isFromSource(InputDevice.SOURCE_MOUSE))
    && isSonyTouchpad(e.getDevice());
 }
 private void padTouchpadClicked() {
  long now=android.os.SystemClock.uptimeMillis();
  if(!TextHidePolicy.touchpadClickCounts(lastTouchpadMs,now)) return;
  lastTouchpadMs=now;
  android.util.Log.i("RamenInput","touchpad click hidden="+textHidden+" paused="+paused);
  if(TextHidePolicy.touchpadReads(textHidden)) {
   String shown=hud!=null?hud.getText().toString():"";
   if(voice!=null && !shown.isEmpty()) { voice.setMuted(music!=null && music.muted()); voice.speakNarrator(VoicePolicy.clean(HudText.readable(shown,this::controlName))); }
  } else if(voice!=null) voice.stop();
  toggleTextHidden();
 }
 @Override public boolean dispatchTouchEvent(MotionEvent e) {
  if(fromPadTouchpad(e)) { if(e.getActionMasked()==MotionEvent.ACTION_DOWN && (e.getButtonState()&MotionEvent.BUTTON_PRIMARY)!=0) padTouchpadClicked(); return true; }
  return super.dispatchTouchEvent(e);
 }
 @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
  if(fromPadTouchpad(e)) { if(e.getActionMasked()==MotionEvent.ACTION_BUTTON_PRESS && e.getActionButton()==MotionEvent.BUTTON_PRIMARY) padTouchpadClicked(); return true; }
  if(controllers!=null && controllers.motion(e)) {
   if(paused) {
    if(focused) { movePauseSelection(menuNavigation.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_Y),e.getAxisValue(MotionEvent.AXIS_Y),android.os.SystemClock.uptimeMillis())); int adjust=menuNavigationX.axis(e.getDeviceId(),e.getAxisValue(MotionEvent.AXIS_HAT_X),0f,android.os.SystemClock.uptimeMillis()); if(adjust!=0 && pausePanel==3) { adjustSettings(adjust,false); refreshPauseHud(); } }
    return true;
   }
   int p=controllers.assignments.slot(e.getDeviceId());
   if(p>=0) { float value=triggerValue(p); if(value<=.1f) { chargeHeld[p]=false; triggerArmed[p]=true; } else if(value>=.2f) chargeHeld[p]=true; exploreAxis(p); mapHatAxis(e.getDeviceId()); publish(); }
   return true;
  }
  return super.dispatchGenericMotionEvent(e);
 }
 // Axis-only Explore (Stage C): the left trigger rising past .5 sets the
 // same exploreRequested flag the Explore key sets; the frame loop
 // consumes it once, so key + axis in one frame still explore once.
 private void exploreAxis(int p) {
  if(!focused || mapOpen()) { exploreAxisHeld[p]=false; return; }
  Map<Integer,Float> a=controllers.axes.getOrDefault(controllers.assignments.devices[p],Collections.emptyMap());
  boolean pressed=a.getOrDefault(MotionEvent.AXIS_LTRIGGER,NO_AXIS)>=.5f;
  if(pressed && !exploreAxisHeld[p] && !inFight()) { exploreRequested=true; hudDirty=true; } // in a fight L2 is aim-hold (publish packs it), never Explore
  exploreAxisHeld[p]=pressed;
 }
 // Hat-X map cycling (Stage C): edge-triggered, so holding the hat does
 // not repeat. The key path (D-pad left/right) is unchanged.
 private void mapHatAxis(int deviceId) {
  if(!mapOpen()) { mapHatDir=0; return; }
  int player=controllers.assignments.slot(deviceId);
  if(player!=mapOwner()) return;
  Map<Integer,Float> a=controllers.axes.getOrDefault(deviceId,Collections.emptyMap());
  float hat=a.getOrDefault(MotionEvent.AXIS_HAT_X,NO_AXIS);
  int dir=hat>.5f?1:hat<-.5f?-1:0;
  if(dir!=0 && dir!=mapHatDir && mapCycle(player,dir)) hudDirty=true;
  mapHatDir=dir;
 }
 private void dismissVisibleXpPopup() {
  if(xpPopup==null || xpPopup.getVisibility()!=View.VISIBLE || xpDismissPending) return;
  xpDismissPending=true;
  xpPopup.animate().cancel();
  xpPopup.setVisibility(View.GONE);
  lastXpPopup="";
  queueRenderEvent(()->{
   dismissXpPopups();
   hudDirty=true;
   runOnUiThread(()->xpDismissPending=false);
  });
 }
 private boolean xpDismissKey(KeyEvent event) {
  long key=((long)event.getDeviceId()<<32)|Integer.toUnsignedLong(event.getKeyCode());
  if(event.getAction()==KeyEvent.ACTION_UP) return xpDismissKeys.remove(key);
  if(xpDismissKeys.contains(key)) return true;
  if(event.getAction()!=KeyEvent.ACTION_DOWN || event.getRepeatCount()!=0 || !focused || paused
     || controllers.binding!=null || controllers.reclaim>=0 || controllers.assignments.slot(event.getDeviceId())<0
     || xpPopup==null || xpPopup.getVisibility()!=View.VISIBLE
     || event.getKeyCode()!=controllers.keyCodeFor(event.getDeviceId(),"Confirm")) return false;
  xpDismissKeys.add(key);
  dismissVisibleXpPopup();
  return true;
 }
 @Override public boolean dispatchKeyEvent(KeyEvent e) {
  if(controllers==null || !Controllers.gamepad(InputDevice.getDevice(e.getDeviceId()))) return super.dispatchKeyEvent(e);
  if(xpDismissKey(e)) return true;
  // D7: capture the reclaim state BEFORE controllers.key(e): an armed
  // reclaim answers to this press inside key(), and the paused branch
  // below must consume that press instead of also activating a menu row.
  boolean reclaimArmed=controllers.reclaim>=0; int slotBefore=controllers.assignments.slot(e.getDeviceId()); boolean bindingCapture=controllers.binding!=null;
  // N-4 (G-065): an unassigned pad's Confirm on a reclaim row arms the reclaim WITHOUT joining: controllers.key(e) below would join it to a fresh slot first, and a device holding a slot can never answer the reclaim it just armed, so every later X falls through to menu Confirm (re-arm, or the lobby row). The lobby row keeps the normal path: joining, then opening the lobby, is harmless there.
  if(paused && focused && pausePanel==4 && !reclaimArmed && e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0 && e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Confirm") && slotBefore<0 && controllersSelection<controllerReclaimSlots().length) { activateControllerPanel(); refreshPauseHud(); return true; }
  controllers.key(e); int p=controllers.assignments.slot(e.getDeviceId());
  if(e.getKeyCode()==KeyEvent.KEYCODE_BUTTON_SELECT) android.util.Log.i("RamenInput","create action="+e.getAction()+" repeat="+e.getRepeatCount()+" slot="+p+" paused="+paused+" focused="+focused+" bound="+createBoundToAction(e.getDeviceId())+" hidden="+textHidden); // Create-button diagnosis 2026-11-16
  if(paused) {
   if(!focused) return true;
   if(!MenuControls.pausePressActs(slotBefore,bindingCapture)) { refreshPauseHud(); return true; } // menus depth 5 joiner rule: the press that joins/reconnects/binds never also drives the pause menu
   int key=e.getKeyCode(); boolean down=e.getAction()==KeyEvent.ACTION_DOWN;
   if(key==KeyEvent.KEYCODE_DPAD_UP || key==KeyEvent.KEYCODE_DPAD_DOWN) {
    movePauseSelection(menuNavigation.key(e.getDeviceId(),key==KeyEvent.KEYCODE_DPAD_UP?-1:1,down,android.os.SystemClock.uptimeMillis()));
   } else if(key==KeyEvent.KEYCODE_DPAD_LEFT || key==KeyEvent.KEYCODE_DPAD_RIGHT) {
    int adjust=menuNavigationX.key(e.getDeviceId(),key==KeyEvent.KEYCODE_DPAD_LEFT?-1:1,down,android.os.SystemClock.uptimeMillis());
    if(adjust!=0 && pausePanel==3) { adjustSettings(adjust,false); refreshPauseHud(); } // D-pad left/right is never a Confirm (menus depth 5 signature)
   } else if(down && e.getRepeatCount()==0) {
    if(key==controllers.keyCodeFor(e.getDeviceId(),"Pause")) togglePause();
    else if(key==controllers.keyCodeFor(e.getDeviceId(),"Confirm")) { if(cues!=null) cues.playMenuConfirm();
     if(reclaimArmed && slotBefore<0 && pausePanel==4) { /* this press answered the armed reclaim in controllers.key(e): consume it, no menu action */ }
     else if(!MenuControls.confirmAfterMove(lastPauseMoveAt,android.os.SystemClock.uptimeMillis())) { /* menus depth 4: Confirm inside the nav window after a move would activate the newly shown row unread; a fresh press activates what is shown */ }
     else activatePauseSelection(); // G-1 Ruling 1 (Boss, 2026-11-18) lives in the shared path: journal Confirm toggles the active quest and stays; Dodge remains the exit path. The Map bridge still calls setActiveQuest, never the toggle.
    } else if(controllers.isBackKey(e.getDeviceId(),key)) { if(cues!=null) cues.playMenuCancel(); backPause(); } // F3: Back never strands on a remapped profile (isBackKey falls back to the physical Circle button); every panel backs out, the menu list resumes, and the Lab backs out to Settings. D7: leaving a panel disarms the pause-menu reclaim; Dodge during a Lab check cancels the check
    else if(pausePanel==2 && controllers.keyCodeFor(e.getDeviceId(),"Map")!=0 && key==controllers.keyCodeFor(e.getDeviceId(),"Map")) runJournalBridge(p); // Batch C (R2): the journal-to-map bridge; Map in other paused panels keeps its current behavior (consumed, no effect).
    refreshPauseHud();
   }
   return true; // Menu input never reaches combat while paused, even before joining.
  }
  // TextHidePolicy controller access (Boss device finding 2026-12-01): Create toggles from any
  // gamepad, joined or not (the slot gate below silently dropped it before joining), and while
  // the toggle button is offered, D-pad up/down focuses it and Confirm activates it, so a pad
  // with Create bound to an action still has a controller path. The offered states exclude every
  // menu and map surface, so focus never steals a menu key; an activating Confirm is consumed
  // here and never publishes an interact.
  if(e.getAction()==KeyEvent.ACTION_DOWN && e.getRepeatCount()==0) {
   if(TextHidePolicy.createToggles(e.getKeyCode(),KeyEvent.KEYCODE_BUTTON_SELECT,createBoundToAction(e.getDeviceId()))) { toggleTextHidden(); return true; }
   if(!menuActive() && !choiceModalCached && !(bossSuite && !fightActiveCached) && !mapOpen()) {
    if(TextHidePolicy.confirmActivates(textToggleFocused,textToggleOffered,e.getKeyCode(),controllers.keyCodeFor(e.getDeviceId(),"Confirm"))) { toggleTextHidden(); return true; } // Confirm first: a profile with Confirm on the D-pad still activates on the second press
    if(TextHidePolicy.focusKey(e.getKeyCode(),KeyEvent.KEYCODE_DPAD_UP,KeyEvent.KEYCODE_DPAD_DOWN,textToggleOffered)) { textToggleFocused=true; refreshTextToggle(); return true; }
    if(textToggleFocused && controllers.isBackKey(e.getDeviceId(),e.getKeyCode())) { textToggleFocused=false; refreshTextToggle(); } // Back drops focus; the dodge below still runs
   }
  }
  if(p>=0) {
   boolean down=e.getAction()==KeyEvent.ACTION_DOWN;
   if((menuActive() || choiceModalCached || (bossSuite && !fightActiveCached) || !down) && (e.getKeyCode()==KeyEvent.KEYCODE_DPAD_UP || e.getKeyCode()==KeyEvent.KEYCODE_DPAD_DOWN)) { // choiceModalCached: digital D-pad keys set the same menu held flags the hat folds into, so choice modals (incl. Miss Ramen ordering) accept them too
    if(e.getKeyCode()==KeyEvent.KEYCODE_DPAD_UP) menuUpHeld[p]=down; else menuDownHeld[p]=down;
    publish(); return true;
   }
   if(!mapOpen() && (menuActive() || choiceModalCached || (bossSuite && !fightActiveCached) || !down) && (e.getKeyCode()==KeyEvent.KEYCODE_DPAD_LEFT || e.getKeyCode()==KeyEvent.KEYCODE_DPAD_RIGHT)) { // D8 fix: D-pad Left/Right switches Counter Hub tabs identically to Left Stick
    if(e.getKeyCode()==KeyEvent.KEYCODE_DPAD_LEFT) menuLeftHeld[p]=down; else menuRightHeld[p]=down;
    publish(); return true;
   }
   if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Confirm")) { synchronized(inputLock) { interacting[p]=down; if(down) interactLatched[p]=true; } publish(); }
   if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Charge")) {
    chargeButton[p]=down;
    if(!down) triggerArmed[p]=true;
    chargeHeld[p]=triggerValue(p)>=.2f; publish();
   }
   if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Guard")) { guardHeld[p]=down; publish(); } // L1 Guard is held, not one-shot (D6)
   if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Explore")) { exploreKeyHeld[p]=down; publish(); } // L2 held: aim-hold in fights
   if(down && e.getRepeatCount()==0) {
    if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Pause")) { togglePause(); if(!paused) mapDestination(12); }
    else if(mapOpen()) { // the map is open: D-pad left/right cycles the destination, Dodge or Map closes it (owner only)
     if(e.getKeyCode()==KeyEvent.KEYCODE_DPAD_LEFT) { if(mapCycle(p,-1)) hudDirty=true; }
     else if(e.getKeyCode()==KeyEvent.KEYCODE_DPAD_RIGHT) { if(mapCycle(p,1)) hudDirty=true; }
     else if(controllers.isBackKey(e.getDeviceId(),e.getKeyCode()) ||
         e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Map")) toggleMapFor(p);
    }
    else if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Map")) toggleMapFor(p);
    else if(focused) synchronized(inputLock) {
     if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Soy sauce")) { openSoyRequested=true; hudDirty=true; }
     if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Explore") && !inFight()) { exploreRequested=true; hudDirty=true; } // in a fight L2 aims instead
     if(e.getKeyCode()!=0 && e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Lock on")) pending[p*STRIDE+11]=1; // R3 lock-on toggle, one-shot; an unbound Lock on (0) never matches
     if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Collect")) collectPending|=1<<p;
     if(e.getKeyCode()==controllers.keyCodeFor(e.getDeviceId(),"Throw")) pending[p*STRIDE+4]=1;
     if(controllers.isBackKey(e.getDeviceId(),e.getKeyCode())) { if(inSoy) pending[p*STRIDE+6]=1; else if(inCounter) { if(counterPanel>=2 && counterPanel<=4) counterBackRequested=true; else pending[p*STRIDE+6]=1; hudDirty=true; } else pending[p*STRIDE+6]=1; } // F3/F4: Circle counts as Dodge even on a pad whose stored profile lost its Dodge binding; at the counter with a story branch pending (panel 5) this dodge reaches the native branch, which lets it fall through to the counter close.
    }
   }
  }
  return true;
 }
 private byte[] logoRgba; // cached Kuru Kuru logo RGBA, decoded once; null until the first surface creation, or when the asset is missing/corrupt.
 private native boolean uploadLogoTexture(byte[] rgba,int w,int h); // GL-thread-only; additive JNI, the 156/139 frame contract is untouched.
 private void uploadLogo() { // GL thread only (called from onSurfaceCreated). Decode failure skips the upload and the sign stays flat red.
  if(logoRgba==null) {
   try(java.io.InputStream in=getAssets().open(LogoTexture.ASSET_PATH)) {
    android.graphics.Bitmap bmp=android.graphics.BitmapFactory.decodeStream(in);
    if(bmp!=null) {
     android.graphics.Bitmap scaled=android.graphics.Bitmap.createScaledBitmap(bmp,LogoTexture.SIZE,LogoTexture.SIZE,true);
     int[] argb=new int[LogoTexture.SIZE*LogoTexture.SIZE];
     scaled.getPixels(argb,0,LogoTexture.SIZE,0,0,LogoTexture.SIZE,LogoTexture.SIZE);
     logoRgba=LogoTexture.packRgba(argb,LogoTexture.SIZE,LogoTexture.SIZE);
     if(scaled!=bmp) scaled.recycle();
     bmp.recycle();
    }
   } catch(Exception e) { android.util.Log.e("RamenGfx","Kuru Kuru logo decode failed: "+e); }
  }
  if(logoRgba!=null) uploadLogoTexture(logoRgba,LogoTexture.SIZE,LogoTexture.SIZE);
 }
 // Pre-rendered video cutscenes: the Java playback controller. All
 // player/view calls run on the main thread (the MusicController
 // ownership pattern); the GL thread only polls videoRequest() and
 // posts edge changes here. Every failure reports videoEnded(error)
 // exactly once and falls back to the beats silently: no black frame,
 // no spinner, no dialog. No skip hint, no TTS branch, no telemetry.
 private boolean videoAssetsAvailable() {
  try {
   // Ids come from CutsceneVideos; builds without the videos (controller diagnostics) report 0.
   final int depthsId=com.ramentime.game.CutsceneVideos.resourceId(1),voidId=com.ramentime.game.CutsceneVideos.resourceId(2);
   if(depthsId==0 || voidId==0) return false;
   try(android.content.res.AssetFileDescriptor depths=getResources().openRawResourceFd(depthsId)) { if(depths==null) return false; }
   try(android.content.res.AssetFileDescriptor voidVideo=getResources().openRawResourceFd(voidId)) { if(voidVideo==null) return false; }
   return true;
  } catch(Exception error) { android.util.Log.w("RamenVideo","Video assets unavailable; beats will play instead: "+error); return false; }
 }
 private void videoAssertArmed() {
  if(surface==null) return;
  final boolean armed=videoArmedComputed && !bossSuite; // Batch S1: suite fights never arm videos; beats run, L2-skippable.
  try { queueRenderEvent(()->setVideoArmed(armed)); } catch(RuntimeException ignored) { android.util.Log.w("RamenVideo","setVideoArmed could not be queued; beats will play instead"); }
 }
 private void videoPoll() {
  int request=videoRequest();
  if(request==videoPlayingId) return;
  videoPlayingId=request; videoActive=request!=0;
  final int wanted=request;
  runOnUiThread(()->videoApplyRequest(wanted));
 }
 private void videoApplyRequest(int wanted) {
  if(videoView==null) return;
  if(wanted!=0 && wanted==videoStartedId && videoPlayer!=null) return; // already playing this video
  if(wanted==0) { videoStopSilent(); return; } // native skip, handoff, or reset: stop, hide, release, send NOTHING
  videoStopSilent(); // a previous player is stale; native already moved on, so no report
  videoStartedId=wanted; videoReported=false; videoPrepared=false; videoPausedForMenu=false; videoStartPending=true;
  videoSetVisible(View.VISIBLE);
  if(videoView.isAvailable()) videoStartPlayer(wanted); // otherwise onSurfaceTextureAvailable starts it
 }
 private void videoStartPlayer(int id) {
  if(videoView==null || id!=videoStartedId || videoPlayer!=null) return;
  applyVideoFrame(); // both cutscenes: the second start must not keep a surface sized for the padded box
  if(!videoFrameLaidOut()) {
   if(videoLayoutRetries<8) { videoLayoutRetries++; videoStartPending=true; videoView.post(()->{ if(videoStartedId==id) videoStartPlayer(id); }); return; }
  }
  videoLayoutRetries=0; videoStartPending=false;
  android.graphics.SurfaceTexture texture=videoView.getSurfaceTexture();
  if(texture==null) { videoStartPending=true; return; } // onSurfaceTextureAvailable starts it once the surface exists
  texture.setDefaultBufferSize(videoView.getWidth(),videoView.getHeight());
  applyVideoMatrix();
  final int resourceId=com.ramentime.game.CutsceneVideos.resourceId(id);
  if(resourceId==0) { videoFinish(id,1); return; } // no such video in this build: beats play instead
  try {
   videoSurface=new android.view.Surface(texture);
   android.media.MediaPlayer player=new android.media.MediaPlayer(); videoPlayer=player;
   player.setAudioAttributes(new android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_GAME).setContentType(android.media.AudioAttributes.CONTENT_TYPE_MOVIE).build());
   player.setSurface(videoSurface);
   try(android.content.res.AssetFileDescriptor fd=getResources().openRawResourceFd(resourceId)) {
    player.setDataSource(fd.getFileDescriptor(),fd.getStartOffset(),fd.getLength());
   }
   player.setLooping(false);
   player.setOnPreparedListener(p->{ if(videoPlayer==p) { videoPrepared=true; if(!videoPausedForMenu) { try { p.start(); } catch(RuntimeException error) { videoFinish(id,1); } } } });
   player.setOnCompletionListener(p->{ if(videoPlayer==p) videoFinish(id,0); });
   player.setOnErrorListener((p,what,extra)->{ if(videoPlayer==p) videoFinish(id,1); return true; });
   player.setOnVideoSizeChangedListener((p,w,h)->{ if(p!=videoPlayer || w<=0 || h<=0) return; videoFrameWidth=w; videoFrameHeight=h; applyVideoMatrix(); });
   player.prepareAsync();
  } catch(Exception error) { android.util.Log.w("RamenVideo","Video "+id+" could not start; falling back to beats: "+error); videoFinish(id,1); }
 }
 private void videoFinish(int id,int reason) { // completion (0) / error (1), exactly once per player; main thread only
  if(videoReported || id!=videoStartedId) return;
  videoReported=true;
  videoReleasePlayer();
  if(surface==null && renderHandler==null) return;
  final int reportId=id,reportReason=reason;
  try { queueRenderEvent(()->videoEnded(reportId,reportReason)); } catch(RuntimeException ignored) { android.util.Log.w("RamenVideo","videoEnded could not be queued for video "+reportId); }
 }
 private void videoStopSilent() { // native-driven stop: release everything, send nothing to native
  videoReleasePlayer();
 }
 private void videoReleasePlayer() {
  videoStartPending=false; videoLayoutRetries=0; videoPausedForMenu=false; videoPrepared=false;
  videoSetVisible(View.GONE);
  android.media.MediaPlayer player=videoPlayer; videoPlayer=null;
  if(player!=null) { try { player.release(); } catch(RuntimeException ignored) {} }
  android.view.Surface doomed=videoSurface; videoSurface=null;
  if(doomed!=null) { try { doomed.release(); } catch(RuntimeException ignored) {} }
  videoStartedId=0; videoReported=false;
 }
 private void videoPauseForMenu() { // in-game Pause / focus loss: pause + hide, position retained
  if(videoStartedId==0) return;
  // C2: set the flag even before the player exists. A pause issued in
  // the surface-availability window (request applied, SurfaceTexture
  // not yet available) must still defer the start until resume:
  // onPrepared honors the flag and does not start while it is set.
  videoPausedForMenu=true;
  if(videoPlayer!=null) { try { if(videoPlayer.isPlaying()) videoPlayer.pause(); } catch(RuntimeException ignored) {} }
  // INVISIBLE, not GONE: the SurfaceTexture (and the retained player
  // position) must survive the pause; the pause menu draws below and
  // shows through. Stopped/idle uses GONE (videoReleasePlayer).
  videoSetVisible(View.INVISIBLE);
 }
 private void videoResumeFromMenu() {
  if(!videoPausedForMenu || videoStartedId==0) return;
  videoPausedForMenu=false;
  videoSetVisible(View.VISIBLE);
  if(videoPlayer==null) return; // not created yet (C2): onPrepared starts it now that the pause lifted
  if(!videoPrepared) return; // still preparing: onPrepared starts it now that the pause lifted
  try { videoPlayer.start(); } catch(RuntimeException error) { videoFinish(videoStartedId,1); }
 }
 private void videoSetVisible(int visibility) { // plate and video move together; INVISIBLE keeps the SurfaceTexture, GONE releases it
  if(videoBackdrop!=null) videoBackdrop.setVisibility(visibility);
  if(videoView!=null) videoView.setVisibility(visibility);
  if(visibility==View.VISIBLE) applyVideoFrame();
 }
 private boolean videoFrameLaidOut() { // the TextureView's measured size is the full window, not the padded box and not the previous video's rect
  if(videoView==null || rootLayout==null) return false;
  int[] plate=VideoFramePolicy.platePlacement(rootLayout.getWidth(),rootLayout.getHeight(),rootLayout.getPaddingLeft(),rootLayout.getPaddingTop());
  return plate[0]>0 && videoView.getWidth()==plate[0] && videoView.getHeight()==plate[1];
 }
 private void applyVideoMatrix() { // zoom the letterboxed frame until it covers this view; both cutscenes, including when the reported size did not change
  if(videoView==null) return;
  int w=videoView.getWidth(),h=videoView.getHeight();
  if(w<=0 || h<=0) return;
  float scale=VideoFramePolicy.coverScale(w,h,videoFrameWidth,videoFrameHeight);
  android.graphics.Matrix matrix=new android.graphics.Matrix();
  matrix.setScale(scale,scale,w/2f,h/2f);
  videoView.setTransform(matrix);
 }
 private void placeVideoChild(View child,int[] place) { // exact window size, zero margins, translation cancels the safe-area padding
  if(!(child.getLayoutParams() instanceof FrameLayout.LayoutParams)) return;
  FrameLayout.LayoutParams params=(FrameLayout.LayoutParams)child.getLayoutParams();
  if(params.width!=place[0] || params.height!=place[1] || params.gravity!=(Gravity.TOP|Gravity.LEFT) || params.leftMargin!=0 || params.topMargin!=0 || params.rightMargin!=0 || params.bottomMargin!=0) {
   params.width=place[0]; params.height=place[1]; params.gravity=Gravity.TOP|Gravity.LEFT;
   params.leftMargin=params.topMargin=params.rightMargin=params.bottomMargin=0;
   child.setLayoutParams(params);
  }
  if(Math.round(child.getTranslationX())!=place[2]) child.setTranslationX(place[2]);
  if(Math.round(child.getTranslationY())!=place[3]) child.setTranslationY(place[3]);
 }
 private void applyVideoFrame() { // plate and video both fill the window; the matrix crops the 16:9 frame. Runs again for the second cutscene.
  if(videoBackdrop==null || videoView==null || rootLayout==null) return;
  int[] place=VideoFramePolicy.platePlacement(rootLayout.getWidth(),rootLayout.getHeight(),rootLayout.getPaddingLeft(),rootLayout.getPaddingTop());
  if(place[0]==0 || place[1]==0) return;
  placeVideoChild(videoBackdrop,place);
  placeVideoChild(videoView,place);
  applyVideoMatrix();
 }
 private void videoRestartAfterBackground() { // Activity resume: restart from 0 if native still waits; no position is kept
  if(videoPlayingId!=0 && videoStartedId==0) videoApplyRequest(videoPlayingId);
 }
 private void queueRenderEvent(Runnable task) { if(surface!=null) surface.queueEvent(task); else if(renderHandler!=null) renderHandler.post(task); } // Vulkan wiring Batch A: render-thread queue mirrors GLSurfaceView.queueEvent
 private void requestFrame() { if(surface!=null) surface.requestRender(); else if(renderHandler!=null) renderHandler.post(this::drawFrame); }
 private void startVulkanRenderThread(android.view.Surface nativeSurface) {
  renderThread=new android.os.HandlerThread("RamenRender"); renderThread.start(); renderHandler=new android.os.Handler(renderThread.getLooper());
  renderHandler.post(()->{ if(vulkanSurfaceCreated(nativeSurface)) { vulkanActive=true; surfaceReady(false); } else runOnUiThread(this::fallbackToGlSurface); });
 }
 private void stopVulkanRenderThread() {
  if(renderHandler==null) return;
  final android.os.HandlerThread thread=renderThread; final android.os.Handler handler=renderHandler;
  renderHandler=null; renderThread=null;
  handler.post(()->{ vulkanActive=false; ready=false; vulkanSurfaceDestroyed(); thread.quitSafely(); });
 }
 private void installSurfaceTouchListener(android.view.View target) { // the surface touch path (touch move + tap-to-interact), shared by onCreate and the GLES fallback view
  target.setOnTouchListener((v,e)->{
   int action=e.getActionMasked();
   int index=e.getActionIndex();
   int pointerId=index>=0&&index<e.getPointerCount()?e.getPointerId(index):-1;
   if(action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_CANCEL) {
    // Only the drag pointer's release (or a cancel) ends the drag and
    // restores any still-held move button; another finger lifting
    // must not strand or zero the drag (touch depth 4).
    if(action==MotionEvent.ACTION_CANCEL || pointerId==surfaceDragPointer) {
     surfaceDragPointer=-1;
     touchX=MenuControls.touchAxisX(touchDirectionMask); touchZ=MenuControls.touchAxisZ(touchDirectionMask);
    }
   } else if(MenuControls.surfaceTapAllowed(focused,paused,mapOpen(),videoActive) && touchSlotAvailable()) {
    // MOVE reports action index 0, not the drag finger: read the drag
    // pointer's own coordinates, and never index a corrupt table
    // (touch depth 5).
    int readIndex=action==MotionEvent.ACTION_MOVE?e.findPointerIndex(surfaceDragPointer):index;
    if(MenuControls.touchPointerIndexValid(readIndex,e.getPointerCount())) {
     float x=e.getX(readIndex),y=e.getY(readIndex);
     if((action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN) && x>v.getWidth()/2f && (touchPlayer || inOpening || inCounter || inWorld || inFortune)) { touchPlayer=true; synchronized(inputLock) { pending[4]=1; } }
     else if(x<v.getWidth()/2f && MenuControls.surfaceMoveAllowed(focused,paused,mapOpen(),videoActive,menuActive()) && (action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_POINTER_DOWN || action==MotionEvent.ACTION_MOVE)) {
      if(action!=MotionEvent.ACTION_MOVE && surfaceDragPointer<0) surfaceDragPointer=pointerId;
      if(action==MotionEvent.ACTION_MOVE || pointerId==surfaceDragPointer) {
       touchPlayer=true;
       touchX=MenuControls.touchSurfaceAxis(x,v.getWidth(),.25f,6);
       touchZ=MenuControls.touchSurfaceAxis(y,v.getHeight(),.6f,4);
      }
     }
    }
   }
   publish(); return true;
  });
 }
 private void fallbackToGlSurface() { // UI thread: Vulkan failed closed; recreate the surface on GLES and run the original path
  if(surface!=null) return;
  stopVulkanRenderThread();
  if(vulkanSurface!=null && rootLayout!=null) rootLayout.removeView(vulkanSurface);
  vulkanSurface=null;
  surface=new GLSurfaceView(this); surface.setEGLContextClientVersion(3); surface.setRenderer(this); surface.setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
  if(rootLayout!=null) { rootLayout.addView(surface,0); applyArenaViewport(); }
  installSurfaceTouchListener(surface); updateRendering(); // Vulkan wiring Batch A fix: the recovered GLES surface must be touch-live and pump-live, not just present
  android.util.Log.i("RamenTime","Renderer: Vulkan unavailable, using the OpenGL path");
  clearVulkanPending(); // no longer rendering with Vulkan; error-reported failures retry Vulkan next launch
 }
 // Native picks Vulkan only when opted in (debug.ramen.vulkan_backend=1) and the build has
 // it; RenderBackendGuard adds the crash guard (a process killed
 // inside a fresh Vulkan session makes the next launch of this version use GLES).
 private boolean chooseVulkanBackend() {
  try { appVersionCode=getPackageManager().getPackageInfo(getPackageName(),0).versionCode; } catch(Exception ignored) { appVersionCode=0; }
  android.content.SharedPreferences prefs=getSharedPreferences(RenderBackendGuard.PREFS,MODE_PRIVATE);
  int pending=prefs.getInt(RenderBackendGuard.KEY_PENDING,0);
  int blocked=RenderBackendGuard.blockedAfterStartup(pending,prefs.getInt(RenderBackendGuard.KEY_BLOCKED,0));
  if(pending!=0) android.util.Log.w("RamenGfx","The last Vulkan session (app version "+pending+") ended without a clean pause; using OpenGL ES for this version");
  boolean vulkan=RenderBackendGuard.useVulkan(vulkanBackendSelected(),blocked,appVersionCode);
  prefs.edit().putInt(RenderBackendGuard.KEY_BLOCKED,blocked).putInt(RenderBackendGuard.KEY_PENDING,vulkan?appVersionCode:0).commit(); // commit: the record must be on disk before the driver runs
  vulkanFrames=0;
  android.util.Log.i("RamenGfx","Render backend: "+(vulkan?"Vulkan (opt-in)":"OpenGL ES"));
  return vulkan;
 }
 private void markVulkanPending() { vulkanFrames=0; getSharedPreferences(RenderBackendGuard.PREFS,MODE_PRIVATE).edit().putInt(RenderBackendGuard.KEY_PENDING,appVersionCode).commit(); }
 private void clearVulkanPending() { getSharedPreferences(RenderBackendGuard.PREFS,MODE_PRIVATE).edit().putInt(RenderBackendGuard.KEY_PENDING,0).apply(); }
 @Override public void onSurfaceCreated(GL10 gl,EGLConfig config) { surfaceReady(true); }
 // Vulkan wiring Batch A: the surface-ready sequence (restores, settings)
 // is backend-shared; only GL-context work is guarded by glContext.
 private void surfaceReady(boolean glContext) {
  framePacing.attach(android.os.Process.myTid(),renderBudget.fps());
  setGraphicsMode(renderFallback?0:graphicsProbe?getIntent().getIntExtra("gfxMode",2):2);
  ready=glContext?initialize():true; renderer=glContext?GLES30.glGetString(GLES30.GL_RENDERER):"Vulkan"; android.util.Log.i("RamenTime","Renderer: "+renderer); last=0; accumulator=0;
  reducedMotionUi=controllers.reducedMotion;
  setReducedMotion(controllers.reducedMotion); // cinematic camera reduced motion (M5)
  setAccessibilityOptions(controllers.reducedMotion,autoCrossStreets,holdToMash,controllers.longerPrompts);
  setRenderQuality(renderQuality); applyUiScale(); // display settings (D8/D11)
  setUpscaleMode(upscaleMode); // Upscaler milestone 1: re-apply the mode after context recreation; the native mode also survives initialize().
  setVideoArmed(videoArmedComputed && !bossSuite); // Video cutscene: re-apply arming after context recreation (GL thread, direct call like the flags above). Batch S1: suite fights never arm videos.
  setSoloOptions(soloCrewEnabled && !graphicsProbe,soloSecondWindEnabled && !graphicsProbe);
  if(glContext) uploadLogo(); // Kuru Kuru logo: re-upload after context recreation; initialize() reset the GL texture and the cached bytes make this cheap.
  if(resetRequested) {
   boolean restoreHadRecords=JournalBridgePolicy.anyRecordPresent(restoredFight!=null,restoredOpening!=null,restoredMeal!=null,restoredStory!=null,restoredCat!=null,restoredWeather!=null,restoredCooking!=null,restoredCustomer!=null,restoredWorld!=null,restoredWinter!=null,restoredFortune!=null,restoredChats!=null,restoredQuests!=null,restoredHospital!=null,restoredProgress!=null,restoredLevels!=null,restoredLoadouts!=null,restoredMastery!=null,restoredProfiles!=null,restoredCampaign!=null,restoredCreditLog!=null,restoredClock!=null,restoredStuggle!=null,restoredTurtle!=null,restoredMissRamen!=null,restoredMissInterior!=null,restoredTotalityWall!=null,restoredWorcesterCommon!=null,restoredUnionStation!=null,restoredMechanicsHall!=null,restoredHistoricalEasterEggs!=null,restoredHistoricalMap!=null,restoredBlackstoneCanal!=null,restoredBancroftTower!=null,restoredGreenHillPark!=null,restoredAntiquarianSociety!=null,restoredBettysExterior!=null,restoredBettysInterior!=null,restoredConvergence!=null,restoredSouthbridgeNpcs!=null,restoredHistoricalNpcs!=null,restoredGear!=null,restoredBrothWalkers!=null,restoredNpcs!=null,restoredNpcMemory!=null,restoredTechnocopia!=null,restoredKaedama!=null,restoredWave3Lore!=null,restoredWooBoxes!=null,restoredRamenPassport!=null,restoredBoss!=null,restoredDomain!=null); // Batch C (R2): captured before the restore block consumes the fields; see the clear at the end of this block.
   prepareFortuneRestore(); // data restoration only, rearmed unconditionally below before rendering
   profiling=false; profileCallbacks=0; configureProfile(false,true);
   upscaleMode=0; setUpscaleMode(0); runOnUiThread(()->{ if(upscaleButton!=null) upscaleButton.setText("UPSCALE OFF"); }); // Upscaler milestone 1: a restored session starts in Off mode.
   boolean fight=restoredFight!=null && restoreArena(restoredFight); if(!fight) resetArena();
   // A fight checkpoint from before the opening existed resumes the fight; otherwise a new session starts at the market.
   if(restoredOpening==null || !restoreOpening(restoredOpening)) startOpening(fight);
   if(restoredMeal!=null && !restoreMeal(restoredMeal)) noteRejected("Meal record rejected; using defaults");
   beginProgressRestore();
   if(restoredProgress!=null && !restoreProgress(restoredProgress)) noteRejected("Progress record rejected; keeping safe defaults");
   restoredProgress=null; int restoredStatus=progressStatus(); lastProgressRevision=restoredStatus/8; lastRunResult=restoredStatus&3;
   beginLevelRestore();
   if(restoredLevels!=null && !restoreLevels(restoredLevels)) noteRejected("Levels record rejected; using defaults");
   restoredLevels=null;
   beginLoadoutRestore();
   if(restoredLoadouts!=null && !restoreLoadouts(restoredLoadouts)) noteRejected("Loadouts record rejected; using defaults");
   restoredLoadouts=null;
   beginMasteryRestore();
   if(restoredMastery!=null && !restoreMastery(restoredMastery)) noteRejected("Mastery record rejected; using defaults");
   restoredMastery=null;
   beginProfileRestore();
   if(restoredProfiles!=null && !restoreProfiles(restoredProfiles)) noteRejected("Profiles record rejected; using defaults");
   restoredProfiles=null;
   beginCampaignRestore();
   boolean campaignRestored=restoredCampaign!=null && restoreCampaign(restoredCampaign);
   if(restoredCampaign!=null && !campaignRestored) noteRejected("Campaign record rejected; assigning a fresh campaign id");
   restoredCampaign=null;
   if(!campaignRestored) assignFreshCampaignId(System.nanoTime());
   if(restoredCreditLog!=null && !restoreCreditLog(restoredCreditLog)) noteRejected("Credit log rejected; keeping the current log");
   restoredCreditLog=null;
   // Phase F: the lobby's character select rides the Intent. Bindings apply after every restore (a restore clears them); each bind derives that slot from its profile, overwriting the legacy slot arrays loaded above. No bindings means ungoverned legacy load, exactly as before.
   long[] lobbyBindings=getIntent().getLongArrayExtra("profileBindings");
   if(lobbyBindings!=null) for(int b=0;b<Math.min(12,lobbyBindings.length);b++) if(lobbyBindings[b]>0) bindSlotProfile(b,lobbyBindings[b]);
   long lobbyHost=getIntent().getLongExtra("hostProfile",0);
   if(lobbyHost>0) setHostProfile(lobbyHost);
   beginClockRestore();
   if(restoredClock!=null && !restoreClock(restoredClock)) noteRejected("Clock record rejected; using defaults");
   restoredClock=null;
   beginStuggleRestore();
   if(restoredStuggle!=null && !restoreStuggle(restoredStuggle)) noteRejected("Stuggle record rejected; using defaults");
   restoredStuggle=null;
   beginTurtleRestore();
   if(restoredTurtle!=null && !restoreTurtle(restoredTurtle)) noteRejected("Turtle record rejected; using defaults");
   restoredTurtle=null;
   beginMissRamenRestore();
   if(restoredMissRamen!=null && !restoreMissRamen(restoredMissRamen)) noteRejected("Miss Ramen record rejected; using defaults");
   restoredMissRamen=null;
   beginMissInteriorRestore();
   if(restoredMissInterior!=null && !restoreMissInterior(restoredMissInterior)) noteRejected("Miss Ramen interior record rejected; using defaults");
   restoredMissInterior=null;
   beginTotalityWallRestore();
   if(restoredTotalityWall!=null && !restoreTotalityWall(restoredTotalityWall)) noteRejected("Totality wall record rejected; using defaults");
   restoredTotalityWall=null;
   beginWorcesterCommonRestore();
   if(restoredWorcesterCommon!=null && !restoreWorcesterCommon(restoredWorcesterCommon)) noteRejected("Worcester Common record rejected; using defaults");
   restoredWorcesterCommon=null;
   beginUnionStationRestore();
   if(restoredUnionStation!=null && !restoreUnionStation(restoredUnionStation)) noteRejected("Union Station record rejected; using defaults");
   restoredUnionStation=null;
   beginMechanicsHallRestore();
   if(restoredMechanicsHall!=null && !restoreMechanicsHall(restoredMechanicsHall)) noteRejected("Mechanics Hall record rejected; using defaults");
   restoredMechanicsHall=null;
   beginBlackstoneCanalRestore();
   if(restoredBlackstoneCanal!=null && !restoreBlackstoneCanal(restoredBlackstoneCanal)) noteRejected("Blackstone Canal record rejected; using defaults");
   restoredBlackstoneCanal=null;
   beginBancroftTowerRestore();
   if(restoredBancroftTower!=null && !restoreBancroftTower(restoredBancroftTower)) noteRejected("Bancroft Tower record rejected; using defaults");
   restoredBancroftTower=null;
   beginGreenHillParkRestore();
   if(restoredGreenHillPark!=null && !restoreGreenHillPark(restoredGreenHillPark)) noteRejected("Green Hill Park record rejected; using defaults");
   restoredGreenHillPark=null;
   beginAntiquarianSocietyRestore();
   if(restoredAntiquarianSociety!=null && !restoreAntiquarianSociety(restoredAntiquarianSociety)) noteRejected("Antiquarian Society record rejected; using defaults");
   restoredAntiquarianSociety=null;
   beginHistoricalEasterEggsRestore();
   if(restoredHistoricalEasterEggs!=null && !restoreHistoricalEasterEggs(restoredHistoricalEasterEggs)) noteRejected("Historical Easter eggs record rejected; using defaults");
   restoredHistoricalEasterEggs=null;
   beginHistoricalMapRestore();
   if(restoredHistoricalMap!=null && !restoreHistoricalMap(restoredHistoricalMap)) noteRejected("Historical map record rejected; using defaults");
   restoredHistoricalMap=null;
   beginBettysExteriorRestore();
   if(restoredBettysExterior!=null && !restoreBettysExterior(restoredBettysExterior)) noteRejected("Hurricane Betty's exterior record rejected; using defaults");
   restoredBettysExterior=null;
   beginBettysInteriorRestore();
   if(restoredBettysInterior!=null && !restoreBettysInterior(restoredBettysInterior)) noteRejected("Hurricane Betty's interior record rejected; using defaults");
   restoredBettysInterior=null;
   beginSouthbridgeNpcsRestore();
   if(restoredSouthbridgeNpcs!=null && !restoreSouthbridgeNpcs(restoredSouthbridgeNpcs)) noteRejected("Southbridge NPCs record rejected; using defaults");
   restoredSouthbridgeNpcs=null;
   beginHistoricalNpcsRestore();
   if(restoredHistoricalNpcs!=null && !restoreHistoricalNpcs(restoredHistoricalNpcs)) noteRejected("Historical NPCs record rejected; using defaults");
   restoredHistoricalNpcs=null;
   beginGearRestore();
   if(restoredGear!=null && !restoreGear(restoredGear)) noteRejected("Gear record rejected; using defaults");
   restoredGear=null;
   beginConvergenceRestore();
   if(restoredConvergence!=null && !restoreConvergence(restoredConvergence)) noteRejected("Convergence record rejected; using defaults");
   restoredConvergence=null;
   beginBrothWalkersRestore();
   if(restoredBrothWalkers!=null && !restoreBrothWalkers(restoredBrothWalkers)) noteRejected("Broth Walkers record rejected; using defaults");
   restoredBrothWalkers=null;
   beginNpcRestore();
   if(restoredNpcs!=null && !restoreNpcs(restoredNpcs)) noteRejected("NPC record rejected; using defaults");
   restoredNpcs=null;
   beginNpcMemoryRestore();
   if(restoredNpcMemory!=null && !restoreNpcMemory(restoredNpcMemory)) noteRejected("NPC memory record rejected; using defaults");
   restoredNpcMemory=null;
   beginTechnocopiaRestore();
   if(restoredTechnocopia!=null && !restoreTechnocopia(restoredTechnocopia)) noteRejected("Technocopia record rejected; using defaults");
   restoredTechnocopia=null;
   beginKaedamaRestore();
   if(restoredKaedama!=null && !restoreKaedama(restoredKaedama)) noteRejected("Kaedama cycle record rejected; using defaults");
   restoredKaedama=null;
   beginWave3LoreRestore();
   if(restoredWave3Lore!=null && !restoreWave3Lore(restoredWave3Lore)) noteRejected("Worcester plaques record rejected; using defaults");
   restoredWave3Lore=null;
   beginWooBoxesRestore();
   if(restoredWooBoxes!=null && !restoreWooBoxes(restoredWooBoxes)) noteRejected("WooBoxes record rejected; using defaults");
   restoredWooBoxes=null;
   beginRamenPassportRestore();
   if(restoredRamenPassport!=null && !restoreRamenPassport(restoredRamenPassport)) noteRejected("Ramen Passport record rejected; using defaults");
   restoredRamenPassport=null;
   beginBossRestore();
   if(restoredBoss!=null && !restoreBossProgress(restoredBoss)) noteRejected("Boss record rejected; using defaults");
   restoredBoss=null;
   beginDomainRestore();
   if(restoredDomain!=null && !restoreDomain(restoredDomain)) noteRejected("Domain record rejected; using defaults");
   restoredDomain=null;
   beginStoryRestore();
   if(restoredStory!=null && !restoreStory(restoredStory)) noteRejected("Story record rejected; using defaults");
   beginCatRestore();
   if(restoredCat!=null && !restoreCat(restoredCat)) noteRejected("Cat record rejected; using defaults");
   beginWeatherRestore();
   if(restoredWeather!=null && !restoreWeather(restoredWeather)) noteRejected("Weather record rejected; using clear defaults");
   beginCookingRestore();
   if(restoredCooking!=null && !restoreCooking(restoredCooking)) noteRejected("Cooking record rejected; using defaults");
   beginCustomerRestore();
   if(restoredCustomer!=null && !restoreCustomer(restoredCustomer)) noteRejected("Customer record rejected; using defaults");
   beginWorldRestore();
   if(restoredWorld!=null && !restoreWorld(restoredWorld)) noteRejected("World record rejected; using Market defaults");
   // Continue resumes at the furthest valid ramen-shop checkpoint
   // (Boss design 2026-12-09), never mid-fight and never inside the
   // shop's order trigger. Fresh games and the suite never place.
   if(continuePlacementPending) { applyCheckpointPlacement(presence); continuePlacementPending=false; }
   beginWinterRestore();
   if(restoredWinter!=null && !restoreWinter(restoredWinter)) noteRejected("Winter record rejected; using module defaults");
   beginChatRestore();
   if(restoredChats!=null && !restoreChats(restoredChats)) noteRejected("Chat record rejected; using defaults");
   if(restoredQuests!=null && !restoreQuests(restoredQuests)) noteRejected("Quest record rejected; using defaults");
   if(restoredHospital!=null && !restoreHospital(restoredHospital)) noteRejected("Hospital record rejected; using defaults");
   restoredQuests=null; restoredHospital=null; // 2026-12-09: these two were never cleared, so captureQuests/captureHospital kept returning the launch-time record and quest progress after a Continue was never saved
   restoredChats=null;
   beginFortuneRestore(); // ALWAYS arm the main-story gate, including missing/corrupt/older records.
   if(restoredFortune!=null && !restoreFortune(restoredFortune)) noteRejected("Fortune record rejected; mandatory reading remains pending");
   restoredFortune=null;
   lastProgressRevision=AutosaveRetryPolicy.watermarkAfterRestore(lastProgressRevision,progressStatus()/8,restoreNotices!=null); // D19: the Continue placement is an autosave trigger, except after a rejected record: then the slot keeps its original bytes until the next real change or onPause
   if(restoreHadRecords) clearActiveQuest(); // Batch C (R2): Continue clears the player-picked active quest (the Session is not reconstructed on restore, so the transient pick would otherwise survive into the loaded campaign). Fresh campaigns and boss-suite entry reconstruct via newCampaign and present no records, so the gate keeps this clear restore-only.
   restoredFight=null; restoredOpening=null; restoredMeal=null; restoredStory=null; restoredCat=null; restoredWeather=null; restoredCooking=null; restoredCustomer=null; restoredWorld=null; restoredWinter=null; resetRequested=false;
  }
  if(bossSuite) enterBossSuite(); // Boss Suite stub (S0): arm the native stub flag after the restore block, on every surface creation; entering never resets the session, so lobby bindings applied above survive.
  else clearBossSuiteStub(); // Campaign entry (S0 fix round, G1): clear a stub flag leaked by an unfinished suite activity in this process, on every surface creation; the clear resets only the three stub fields, never the session, so the restore overlay and lobby bindings applied above survive.
  setGraphicsProbeScene(graphicsProbe?getIntent().getIntExtra("gfxProbeScene",0):0);
  setGpuLoad(graphicsProbe?getIntent().getIntExtra("gfxGpuLoad",1):1);
  if(graphicsProbe) configureProfile(true,true);
  else if(getIntent().getBooleanExtra("perfProfile",false)) { profiling=true; profileCallbacks=0; configureProfile(true,true); } // capture tools: profiling on without tapping the debug button
  inFortune=fortuneActive();
  if(!ready) rendererFailed("initialization failed");
 }
 @Override public void onSurfaceChanged(GL10 gl,int w,int h) { resize(w,h); }
 // Cinematic prompt: the C++ side emits TITLE / ACTION / SECONDS. The
 // ACTION is mapped here to the player's configured button label, so a
 // remapped controller shows its own button (Section 4).
 // The name a player should press for an action. A live touch fallback
 // (touch-only, or P1 disconnected beside assigned pads) gets the on-screen
 // button name where touch has one (HudText.touchLabel); everyone else
 // gets the bound controller button. The controller-mapping panel still
 // lists real bindings via buttonLabel.
 private boolean touchFallback() { return MenuControls.touchFallbackActive(controllers.assignments.devices,controllers.assignments.identities,touchPlayer); }
 private String controlName(String action) {
  String touch=touchFallback()?HudText.touchLabel(action):null;
  if(touch!=null) return touch;
  return buttonLabel(controllers.keyCodeFor(-1,"Retreat".equals(action)?"Collect":action));
 }
 private String hudControlName(String action) {
  String touch=touchFallback()?HudText.touchLabel(action):null;
  if(touch!=null) return touch;
  int key=controllers.keyCodeFor(-1,"Retreat".equals(action)?"Collect":action);
  return MappingProfile.isBindableKey(key)?PadLabels.visualLabel(controllers.padFamilyForDevice(-1),key):buttonLabel(key);
 }
 /** The HUD's name for an action's button: a marked run (ButtonGlyphs) that the
  * HUD draws as a button symbol, labelled with the printed name, for the pad
  * family of the first assigned pad. A live touch fallback keeps the on-screen
  * button word (those buttons are labelled with words), and a binding that is
  * not a pad button keeps its key name as plain text. Voice keeps controlName. */
 private String glyphName(String action) {
  String touch=touchFallback()?HudText.touchLabel(action):null;
  if(touch!=null) return touch;
  int keycode=controllers.keyCodeFor(-1,"Retreat".equals(action)?"Collect":action);
  String label=buttonLabel(keycode);
  if(!MappingProfile.isBindableKey(keycode)) return label;
  return ButtonGlyphs.mark(keycode,controllers.padFamilyForDevice(-1)==PadLabels.Family.SONY,label);
 }
 /** A binding's button as a HUD symbol run (controller options list). */
 private String glyphKey(int keycode) {
  String label=buttonLabel(keycode);
  return MappingProfile.isBindableKey(keycode)?ButtonGlyphs.mark(keycode,controllers.padFamilyForDevice(-1)==PadLabels.Family.SONY,label):label;
 }
 private String buttonLabel(int keycode) {
  // Pad-family naming: prompts name the buttons printed on the first
  // assigned pad (PadLabels); Sony naming is unchanged. Legacy or
  // non-button bindings keep the Android key name.
  return buttonLabelFor(-1,keycode);
 }
 private String buttonLabelFor(int deviceId,int keycode) {
  if(MappingProfile.isBindableKey(keycode)) return PadLabels.label(controllers.padFamilyForDevice(deviceId),keycode);
  return KeyEvent.keyCodeToString(keycode);
 }
 // QTE button glyph (Boss playtest 2026-12-01: prompts need a visual representation of the
 // button, not just the word). The cap drawable is the primary representation; the cue text
 // carries symbol plus label plus the instruction word as the secondary label. Shapes are
 // drawn geometrically (cross, ring, square, triangle, shoulder ticks, stick ring, D-pad plus)
 // mirroring the tutorial button model's vocabulary, so no font glyph carries the meaning and
 // colour never does either.
 private void setQteGlyph(PromptLabels.Glyph glyph) {
  lastQteGlyph=glyph;
  String key=glyph==null?"":glyph.shape+"|"+glyph.symbol+"|"+glyph.label+"|"+glyph.holdRelease+"|"+glyph.repeat+"|"+uiScale;
  if(key.equals(lastQteGlyphKey)) return;
  lastQteGlyphKey=key;
  if(glyph==null) { qtePrompt.setCompoundDrawables(null,null,null,null); return; }
  int size=Math.round(PromptLabels.glyphSizeDp(uiScale)*getResources().getDisplayMetrics().density);
  ButtonCapDrawable drawable=new ButtonCapDrawable(glyph);
  drawable.setBounds(0,0,size,size);
  qtePrompt.setCompoundDrawablePadding(Math.round(8*getResources().getDisplayMetrics().density));
  qtePrompt.setCompoundDrawables(drawable,null,null,null);
 }
 private void updateTutorialButtons(String cue,int device) {
  tutorialButtons.removeAllViews();
  tutorialButtons.setVisibility(cue.isEmpty()?View.GONE:View.VISIBLE);
  if(cue.isEmpty()) return;
  float density=getResources().getDisplayMetrics().density;
  int glyphSize=Math.round(80*density*PromptLabels.uiScaleFactor(uiScale));
  for(String action:cue.split("\\+")) {
   boolean stick=action.equals("Move") || action.equals("Aim stick");
   int key=stick?0:controllers.keyCodeFor(device,action);
   boolean sony=controllers.padFamilyForDevice(device)==PadLabels.Family.SONY;
   String label=stick?(action.equals("Move")?"Left stick":"Right stick"):buttonLabelFor(device,key);
   PromptLabels.Glyph glyph=stick
       ?new PromptLabels.Glyph(PromptLabels.GlyphShape.STICK,"",label,"",false,1)
       :PromptLabels.glyphFor(action.equals("Charge")?"HOLD, THEN RELEASE!":"PRESS CONFIRM!",key,label,sony);
   TextView prompt=new TextView(this);
   prompt.setText(action.equals("Confirm")?"Confirm":action);
   prompt.setTextColor(GlassTextStylePolicy.QTE_TEXT_ARGB);
   prompt.setTextSize(15*PromptLabels.uiScaleFactor(uiScale));
   prompt.setGravity(Gravity.CENTER);
   prompt.setContentDescription(action+", "+label);
   prompt.setBackgroundColor(GlassTextStylePolicy.qteArgb(highContrastUi));
   int padding=Math.round(8*density);
   prompt.setPadding(padding,padding,padding,padding);
   ButtonCapDrawable drawable=new ButtonCapDrawable(glyph);
   drawable.setBounds(0,0,glyphSize,glyphSize);
   prompt.setCompoundDrawables(null,drawable,null,null);
   android.widget.LinearLayout.LayoutParams params=new android.widget.LinearLayout.LayoutParams(-2,-2);
   params.leftMargin=padding;
   tutorialButtons.addView(prompt,params);
  }
 }
 private String cineHud(String raw) {
  if(FightHudPolicy.isBeatSkipText(raw)) return FightHudPolicy.beatTitle(raw); // beats display: the title reads, the skip token never displays (Batch P2, A10); the fight branch composes the skip line separately
  String[] parts=raw.split("\n",-1);
  if(parts.length<2) return raw;
  String action=parts[1];
  String button="";
  // Per-player labels (Phase F): a targeted prompt resolves through the target slot's device profile; untargeted prompts keep the global resolution (device -1). Stick actions have no button.
  int targetSlot=PromptLabels.targetSlot(parts[0]);
  int targetDevice=targetSlot>=0?controllers.assignments.devices[targetSlot]:-1;
  String mappedAction=PromptLabels.actionFor(action);
  int glyphKey=mappedAction!=null?controllers.keyCodeFor(targetDevice,mappedAction):0;
  PromptLabels.Glyph glyph=PromptLabels.glyphFor(action,glyphKey,mappedAction!=null?buttonLabelFor(targetDevice,glyphKey):"",controllers.padFamilyForDevice(targetDevice)==PadLabels.Family.SONY);
  if(glyph!=null) button=glyph.text()+(glyph.holdRelease?" (hold, then release)":"");
  else if(action.equals("DODGE LEFT!")) button="Left stick left";
  else if(action.equals("DODGE RIGHT!")) button="Left stick right";
  else if(mappedAction!=null) button=buttonLabel(glyphKey)+(mappedAction.equals("Charge")?" (hold, then release)":"");
  StringBuilder out=new StringBuilder(parts[0]).append('\n').append(action);
  if(!button.isEmpty()) out.append(" [").append(button).append(']');
  if(parts.length>2 && !parts[2].isEmpty()) out.append('\n').append(parts[2]).append(" SECONDS");
  if(parts.length>3 && !parts[3].isEmpty()) out.append('\n').append(parts[3]);
  return out.toString();
 }
 // Live-gameplay measurement: Java time before/after the native frame call, and runtime allocation and collection totals per timing window.
 private long lastJavaPost,windowAllocBytes=-1,windowGcCount=-1;
 private final StringBuilder fightPrompts=new StringBuilder(256),fightParty=new StringBuilder(256),fightTransient=new StringBuilder(256); private final String[] fightTokens=new String[12]; // D9: fight HUD scratch, render thread only
 private static long runtimeStat(String name) { try { return Long.parseLong(android.os.Debug.getRuntimeStat(name)); } catch(RuntimeException unavailable) { return -1; } }
 private String runtimeDelta() {
  final long bytes=runtimeStat("art.gc.bytes-allocated"),collections=runtimeStat("art.gc.gc-count");
  final String text=windowAllocBytes<0 || bytes<0?" alloc_bytes_per_frame=unsampled gc_count=unsampled":String.format(java.util.Locale.ROOT," alloc_bytes_per_frame=%.0f gc_count=%d",(bytes-windowAllocBytes)/600.0,collections-windowGcCount);
  windowAllocBytes=bytes; windowGcCount=collections; return text; // process-wide totals: every thread, not only this one
 }
 @Override public void onDrawFrame(GL10 gl) { drawFrame(); }
 private void drawFrame() {
  if(!ready) return;
  final long drawStart=System.nanoTime();
  // Per-frame allocation: cinematicText() returns the same cached String while the text is
  // unchanged (native cachedJString), and the paused flag is compared directly instead of
  // concatenating a "paused:" key every frame.
  String practiceCue=paused?"":tutorialCue();
  int tutorialPad=controllers.assignments.devices[0];
  if(!practiceCue.equals(lastTutorialCue) || tutorialPad!=lastTutorialPad || uiScale!=lastTutorialUiScale || highContrastUi!=lastTutorialHighContrast) {
   lastTutorialCue=practiceCue; lastTutorialPad=tutorialPad; lastTutorialUiScale=uiScale; lastTutorialHighContrast=highContrastUi;
   runOnUiThread(()->updateTutorialButtons(practiceCue,tutorialPad));
  }
  String qte=cinematicText();
  if(paused!=lastQtePaused || !qte.equals(lastQte)) {lastQte=qte;lastQtePaused=paused;final String display=qte;runOnUiThread(()->{
   String[] parts=display.split("\n",-1);boolean shown=HudFocus.cueShown(paused,FightHudPolicy.isLiveQtePrompt(display),display);
   int promptSlot=shown?PromptLabels.targetSlot(parts[0]):-1;
   String rawAction=shown?parts[1]:"";
   PromptLabels.TouchGesture gesture=shown && promptSlot<=0 && touchSlotAvailable()
       ?PromptLabels.touchGesture(rawAction):null;
   String cueKey=gesture==null?"":parts[0]+"\n"+rawAction;
   synchronized(inputLock) {
    if(!cueKey.equals(touchCueKey)) clearTouchCue();
    touchCueKey=cueKey;
    touchCueGesture=gesture;
   }
   qtePrompt.setVisibility(shown?View.VISIBLE:View.GONE);
   if(shown && touchCombatBar.getVisibility()==View.VISIBLE) {
    touchCombatBar.setVisibility(View.GONE);
    synchronized(inputLock) { clearTouchCombatInput(); }
    publish();
   }
   if(shown) {
    float density=getResources().getDisplayMetrics().density;
    FrameLayout.LayoutParams promptLayout=(FrameLayout.LayoutParams)qtePrompt.getLayoutParams();
    float cueScale=PromptLabels.uiScaleFactor(uiScale); // accessibility sweep 2: cue box grows with UI Scale
    promptLayout.width=Math.round(350*density*cueScale);promptLayout.height=Math.round(180*density*cueScale);
    promptLayout.gravity=Gravity.CENTER;
    promptLayout.setMargins(0,0,0,0);qtePrompt.setLayoutParams(promptLayout);
    int promptDevice=promptSlot>=0?controllers.assignments.devices[promptSlot]:-1;
    String promptAction=PromptLabels.actionFor(rawAction);
    int promptKey=promptAction!=null?controllers.keyCodeFor(promptDevice,promptAction):0;
    PromptLabels.Glyph glyph=PromptLabels.glyphFor(rawAction,promptKey,promptAction!=null?buttonLabelFor(promptDevice,promptKey):"",controllers.padFamilyForDevice(promptDevice)==PadLabels.Family.SONY);
    boolean anyController=false;
    for(int device:controllers.assignments.devices) anyController|=device>=0;
    boolean touchOnly=gesture!=null && (promptSlot==0 || !anyController);
    String button=touchOnly?gesture.instruction:glyph!=null?glyph.text()+"\n"+glyph.instruction:rawAction;
    if(gesture!=null && !touchOnly) button+="\nP1 touch: "+gesture.instruction;
    String cueStatus=parts.length>3?PromptLabels.wrapStatus(parts[3]):"";
    lastCueStatus=cueStatus;
    qtePrompt.setTextSize(PromptLabels.cueTextSizeSp(cueStatus,uiScale));
    setQteGlyph(touchOnly?null:glyph);
    qtePrompt.setText((parts[0].startsWith("PHOENIX FLOWER - P")?parts[0].substring(parts[0].lastIndexOf("P"))+"\n":"")
        +button+(parts.length>2?"\n"+parts[2]+" seconds":"")+(cueStatus.isEmpty()?"":"\n"+cueStatus));
    qtePrompt.setContentDescription("Quick time event: "+(touchOnly?gesture.instruction:cineHud(display))
        +(gesture!=null && !touchOnly?" | P1 touch: "+gesture.instruction:""));
   }
  });}
  long now=System.nanoTime(); long interval=last==0?0:now-last; if(last!=0 && focused && !paused && !graphicsProbe) accumulator+=Math.min(.1,(now-last)/1e9); last=now;
  int steps=focused && !paused && !graphicsProbe?Math.min(6,(int)(accumulator*60)):0; accumulator-=steps/60.0;
  if(restartPractice) { int players; synchronized(inputLock) { players=presence; } if(bossSuite) restartSuiteFight(players); else if(regionalActive()) restartRegionalFight(players); else restartFight(players); restartPractice=false; } // Batch S0, A7: the pause menu cannot tell which fight is paused at arm time, so the dispatch reads the live fight kind at consumption time; pause stops stepping, so the kind cannot change between arming and consumption. Batch S1: suite fights restart through the guard-free helper, which restarts rematch/Susano fights the campaign restart refuses.
  if(abandonSuiteFightRequested) { abandonSuiteFight(); abandonSuiteFightRequested=false; hudDirty=true; } // Batch S1: Back to Boss Select abandons the live suite fight; no defeat, no best time.
  if(exploreRequested) { int players; synchronized(inputLock) { players=presence; } exploreRefused=!beginExploration(players); exploreRequested=false; hudDirty=true; }
  if(openSoyRequested) { openSoy(); openSoyRequested=false; hudDirty=true; }
  if(openBowlBuilderRequested) { openBowlBuilder(); openBowlBuilderRequested=false; hudDirty=true; }
  if(openCounterRequested) { counterRefused=!openCounter(); if(counterRefused) counterRefusedAtMs=android.os.SystemClock.uptimeMillis(); openCounterRequested=false; hudDirty=true; }
  if(restRequested) { restRefused=!restUntilMorning(); restRequested=false; hudDirty=true; }
  if(npcChatRequested) { int players; synchronized(inputLock) { players=presence; } openNpcChat(players); npcChatRequested=false; hudDirty=true; }
  if(openWinterRequested) { int players; synchronized(inputLock) { players=presence; } openWinter(players); openWinterRequested=false; hudDirty=true; }
  if(counterShortcut!=0) { focusCounterAction(counterShortcutActor,counterShortcut); counterShortcut=0; hudDirty=true; }
  if(counterBackRequested) { backToCounter(); counterBackRequested=false; hudDirty=true; }
  if(openCatRequested) { catRefused=!openCat(); openCatRequested=false; hudDirty=true; }
  if(replayOpening) { startOpening(false); resetArena(); replayOpening=false; }
  int mask,collectMask;
  synchronized(inputLock) { System.arraycopy(pending,0,controls,0,pending.length); mask=presence; applyTouchCue(qte,steps,mask); collectMask=steps>0?collectPending:0; if(steps>0) collectPending=0; if(steps>0) for(int p=0;p<12;p++) { pending[p*STRIDE+4]=pending[p*STRIDE+6]=pending[p*STRIDE+8]=pending[p*STRIDE+11]=0; if(interactLatched[p]) { interactLatched[p]=false; pending[p*STRIDE+9]=interacting[p]?1:0; } } }
  if(steps>0 && menuActive()) synchronized(inputLock) {
   for(int p=0;p<12;p++) if(touchMenuNav[p]!=0) { controls[p*STRIDE+1]=touchMenuNav[p]; touchMenuNav[p]=0; }
  }
  final boolean fortuneWasActive=inFortune;
  if(graphicsProbe && ++profileCallbacks%120==0) android.util.Log.i("RamenProbe",profileJson());
  // Stage B pickup cues: a collect edge at the egg cap plays the
  // already-full cue and a throw edge with no egg plays the dry
  // click. Both read the PRE-step snapshot (this frame's grants
  // have not landed yet, so a pickup granted by this very edge
  // never reads as "already full") and are suppressed under
  // Limitless Ajitama (pickups suppressed, throws limitless; see
  // PickupFeedbackPolicy). At most one cue of each kind per frame;
  // CuePlayer throttles bound repetition. The two JNIs run only
  // when an edge exists this frame.
  if(steps>0 && !videoActive) {
   boolean collectEdge=false,fireEdge=false;
   for(int p=0;p<12;p++) { if((collectMask&(1<<p))!=0) collectEdge=true; if(controls[p*STRIDE+4]>0) fireEdge=true; }
   if(collectEdge||fireEdge) {
    boolean domain=domainActive(); int cap=eggCap(); boolean wantFull=false,wantEmpty=false;
    for(int p=0;p<12;p++) {
     if(PickupFeedbackPolicy.fullCue((collectMask&(1<<p))!=0,(int)snapshot[p*10+2],cap,domain)) wantFull=true;
     if(PickupFeedbackPolicy.emptyCue(controls[p*STRIDE+4]>0,(int)snapshot[p*10+2],domain)) wantEmpty=true;
    }
    if(wantFull) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPickupFull(); });
    if(wantEmpty) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playEmptyThrow(); });
   }
  }
  long submissionStart=System.nanoTime();try {frame(controls,mask,collectMask,steps,snapshot);} catch(RuntimeException failure) {rendererFailed(failure.toString());return;} long submission=System.nanoTime()-submissionStart;
  if(vulkanActive && !vulkanBackendActive()) { vulkanActive=false; runOnUiThread(this::fallbackToGlSurface); return; }
  if(vulkanActive && RenderBackendGuard.cleanAfter(++vulkanFrames)) clearVulkanPending(); // the Vulkan session came up clean // Vulkan died mid-session: recreate the surface on GLES
  framePacing.report(submission,renderBudget.fps());
  videoPoll(); // Video cutscene: poll the pending request AFTER frame(), on the GL thread; edges drive the player on the main thread.
  if(bossSuite && !suiteExitPosted && bossSuiteExitRequested()) { suiteExitPosted=true; runOnUiThread(()->finish()); } // Boss Suite (S1): the host Back edge on the select screen leaves the suite; finish() runs the exit hygiene before the activity ends.
  final long afterNative=submissionStart+submission;
 // Join-gate fight signal (Phase E): cached once per frame; the
 // true-to-false edge drains boss-deferred joins on the UI thread.
 boolean fight=bossFightActive();
 boolean openingViewport=fight && openingArenaActive();
 if(openingViewportCached!=openingViewport) {
  openingViewportCached=openingViewport;
  runOnUiThread(()->{ arenaViewportExtended=openingViewport; applyArenaViewport(); });
 }
 if(!fightActiveCached && fight) runOnUiThread(()->{ if(voice!=null) voice.stop(); });
if(fightActiveCached && !fight) runOnUiThread(()->{ if(controllers!=null) controllers.drainDeferredJoins(); });
 fightActiveCached=fight; controllers.fightActive=fight;
 // DualSense adaptive triggers (Bluetooth relay, else USB-C), live fights only:
 // R2 builds with the DualSense player's throw charge
 // (snapshot p*10+6, TriggerFeelPolicy.rightFeel); L2 stiffens with depth, pulses while held, and warns of
 // the boss's telegraph/execute (snapshot 122). Off elsewhere.
 { DualSenseTriggers t=triggers; if(t!=null) { if(++triggerSlotFrames>=60) { triggerSlotFrames=0; triggerSlot=dualSenseSlot(); } float triggerCharge=triggerSlot>=0?snapshot[triggerSlot*10+6]:0f; boolean idle=paused||!focused; t.setFeels(triggerSlot<0?0:TriggerFeelPolicy.rightFeel(fight,idle,triggerCharge),triggerSlot<0?0:TriggerFeelPolicy.leftFeel(fight,idle,(int)snapshot[122],android.os.SystemClock.uptimeMillis())); } }
 choiceModalCached=choiceModalActive();
  inFortune=fortuneActive();
  int progress=progressStatus(); inSoy=(progress&4)!=0;
  inBuilder=bowlBuilderStatus()!=0;
  inChallenge=pressureChallengeStatus()!=0;
  inCooking=cookingStatus()!=0;
  counterPanel=counterPanel();
  // Haptic event loops cover all 12 players (controller Stage F); the sound/flash loops below grew to 12 in Phase F.
  // Audio-depth-6: the result edge advances only when it can be
  // felt/heard (or back to no-result, which is stale); a victory
  // or wipe landing while paused/unfocused/under video cues on
  // return while its banner stands instead of being consumed.
  { int runResult=progress&3;
   if(runResult!=lastRunResult && (runResult==0 || (focused&&!paused&&!videoActive))) {
    if(runResult==2) { final int participants=mask; runOnUiThread(()->{ for(int p=0;p<Assignments.LIMIT;p++) if(HapticRouter.isParticipant(participants,p)) controllers.feedback.play(p,Feedback.Event.BossDefeated); if(cues!=null) cues.playVictory(); }); }
    if(runResult==1) { final int participants=mask; runOnUiThread(()->{ for(int p=0;p<Assignments.LIMIT;p++) if(HapticRouter.isParticipant(participants,p)) controllers.feedback.play(p,Feedback.Event.PartyDefeated); if(cues!=null) cues.playDefeat(); }); } // defeat edge: wipe is felt and heard, banner carries same news
    lastRunResult=runResult;
   } }
  if(AutosaveRetryPolicy.due(progress/8,lastProgressRevision,android.os.SystemClock.uptimeMillis(),autosaveNextRetryMs)) { long saveStart=System.nanoTime(); boolean saved=persistFight(); int saveOutcome=AutosaveRetryPolicy.outcome(saved,lastSaveRefusal); android.util.Log.i("RamenSave","progress revision "+lastProgressRevision+"->"+progress/8+" saved="+saved+" outcome="+saveOutcome+" ms="+(System.nanoTime()-saveStart)/1000000); if(AutosaveRetryPolicy.advancesWatermark(saveOutcome)) { lastProgressRevision=progress/8; autosaveFailures=0; autosaveNextRetryMs=0; saveFailureWarned=false; } else if(!AutosaveRetryPolicy.countsAsFailure(saveOutcome)) { autosaveNextRetryMs=0; /* refused mid-fight: watermark stands, retry next frame so the save lands when the fight ends */ } else { autosaveFailures++; autosaveNextRetryMs=AutosaveRetryPolicy.nextRetryAfterFailure(android.os.SystemClock.uptimeMillis(),autosaveFailures); android.util.Log.w("RamenTime","Autosave failed; retry "+autosaveFailures+" scheduled, progress not yet saved"); if(!bossSuite && !saveFailureWarned) { saveFailureWarned=true; runOnUiThread(()->{ android.widget.Toast.makeText(this,"Save failed; your progress may be lost.",android.widget.Toast.LENGTH_SHORT).show(); if(focused && !videoActive && cues!=null) cues.playSaveFailed(); }); } } hudDirty=true; }
  if(fortuneWasActive && !inFortune) persistFortuneNow();
  if(profiling && focused && !paused && interval>0) {
   profileCallbacks=(profileCallbacks+1)%600;
   long memory=-1;
   if(profileCallbacks%120==0) { Runtime runtime=Runtime.getRuntime(); memory=Math.max(0L,runtime.totalMemory()-runtime.freeMemory()); }
   recordProfileFrame(interval,memory);
   if(profileCallbacks==0) android.util.Log.i("RamenProfile",profileJson());
  }
  if(!PerfCapturePolicy.logWindows(focused,paused,graphicsProbe)) { frameTiming.reset(); windowAllocBytes=-1; } // T2: the probe runs paused but keeps drawing, so capture.sh probe now logs RamenPerf windows
  else if(interval>0) { frameTiming.recordJava(submissionStart-drawStart,lastJavaPost); // post is the previous frame's: this frame's is not over yet
   if(frameTiming.record(interval,submission)) { android.util.Log.i("RamenPerf",frameTiming.summary()+runtimeDelta()+" bossState="+(int)snapshot[122]+" players="+Integer.bitCount(mask)); if(PerfCapturePolicy.storeTelemetry(graphicsProbe)) telemetryWindow((int)snapshot[122],Integer.bitCount(mask)); frameTiming.reset(); } }
  try {
  // Haptic event loop (controller Stage F): all 12 players; HapticRouter owns the cluck mask + priority chain.
  for(int p=0;p<Assignments.LIMIT;p++) { final int player=p; final Feedback.Event event=HapticRouter.resolve((int)snapshot[p*10+4]); if(event!=null) runOnUiThread(()->{ if(!focused || paused) return; controllers.feedback.play(player,event); }); if(HapticRouter.maskedImpact((int)snapshot[p*10+4])) mainHandler.postDelayed(()->{ if(focused&&!paused) controllers.feedback.play(player,Feedback.Event.EggImpact); },HapticRouter.maskedImpactDelayMs((int)snapshot[p*10+4])); }
  // Hunger growl: one consume-on-read poll per frame (never per player). Reminder plays now, after-fight waits so it misses the victory/wipe haptics; both re-check the guard when they fire.
  final int growls=takeHungerGrowls();
  if(growls!=0) for(int p=0;p<Assignments.LIMIT;p++) { final int player=p; if(HapticRouter.growlNow(growls,p)) runOnUiThread(()->{ if(!focused || paused) return; controllers.feedback.play(player,Feedback.Event.HungerGrowl); }); if(HapticRouter.growlAfterFight(growls,p)) mainHandler.postDelayed(()->{ if(focused&&!paused) controllers.feedback.play(player,Feedback.Event.HungerGrowl); },HapticRouter.GROWL_AFTER_FIGHT_DELAY_MS); }
  int damaged=0; for(int p=0;p<12;p++) if(((int)snapshot[p*10+4]&32)!=0) damaged|=1<<p;
  if(damaged!=0) { final int hitPlayers=damaged; runOnUiThread(()->{ if(focused&&!paused&&!videoActive) { hud.damage(hitPlayers,controllers.reducedMotion); if(cues!=null) cues.playDamage(); } }); }
  int impactEvents=0; for(int p=0;p<12;p++) impactEvents|=(int)snapshot[p*10+4];
  if((impactEvents&32768)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playGroundImpact(); });
  if((impactEvents&65536)!=0) { final boolean loudCluck=CueMixer.arenaCluckBoom((int)snapshot[122],(int)snapshot[123]); runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) { if(loudCluck) cues.playArenaCluck(); else cues.playCluck(); } }); } // the Arena Cluck boom plays the loud cue; the idle cluck keeps its own
  if((impactEvents&4)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playHit(); });
  if((impactEvents&1)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPickup(); });
  if((impactEvents&2)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playThrow(); });
  // Living Arena prop moves: the grab, each prop's own impact, and the Chicken's thrown prop landing.
  if((impactEvents&HapticRouter.PROP_MOVE_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropGrab(); });
  if((impactEvents&HapticRouter.PROP_SLAM_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropSlam(); });
  if((impactEvents&HapticRouter.PROP_PIN_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropPin(); });
  if((impactEvents&HapticRouter.PROP_ROLL_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropRoll(); });
  if((impactEvents&HapticRouter.PROP_BLAZE_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropBlaze(); });
  if((impactEvents&HapticRouter.PROP_LAUNCH_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropLaunch(); });
  if((impactEvents&HapticRouter.PROP_LANDING_BIT)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPropLanding(); });
  if((impactEvents&8)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playDodge(); });
  // Audio cue audit 2026-12-09: these arena event bits had haptics
  // and visuals but no sound. 16 charge-ready, 128 revived / 256
  // helper (the revive chime recipe existed unwired), 2048 boss
  // phase change, 4096 poison dose. One shared cue per frame each;
  // CuePlayer throttles bound 12-player bursts.
  if((impactEvents&16)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playChargeReady(); });
  if((impactEvents&(128|256))!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playReviveChime(); });
  if((impactEvents&2048)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPhaseChime(); });
  if((impactEvents&4096)!=0) runOnUiThread(()->{ if(focused&&!paused&&!videoActive&&cues!=null) cues.playPoison(); });
  // Audio-depth-2: low-HP warning on the crossing edge only
  // (below the 35 HP diamond threshold, live fight, present
  // players); staying low never retriggers, healing re-arms.
  { int lowMask=0; if(fight) for(int p=0;p<Assignments.LIMIT;p++) { int hp=(int)snapshot[p*10+3]; if((mask&(1<<p))!=0 && hp>0 && hp<35) lowMask|=1<<p; }
   if(CueMixer.lowHpEdge(lastLowHpMask,lowMask) && focused&&!paused&&!videoActive) runOnUiThread(()->{ if(cues!=null) cues.playLowHp(); });
   if(focused&&!paused&&!videoActive) lastLowHpMask=lowMask; } // audio-depth-6: crossing held while inaudible, still-low cues on return
  walkingScene=!inFortune && (int)snapshot[126]>=3; inOpening=(int)snapshot[126]!=2; inCounter=!inOpening && snapshot[130]>0; inWorld=!inOpening && snapshot[125]==3;
  final int musicScene=MusicPolicy.scene(inFortune,(int)snapshot[126],inCounter,inWorld,(int)snapshot[125],snapshot[120]>0);
  // Video cutscene (Q4): silence game music while a video is up, for
  // both videos. The override rides the existing change detector, so
  // the derived scene restores on handoff with no extra call.
  final int effectiveMusicScene=videoActive?2:musicScene;
  if(effectiveMusicScene!=lastMusicScene) { lastMusicScene=effectiveMusicScene; runOnUiThread(()->{ if(music!=null) { if(effectiveMusicScene==2) music.silence(); else music.scene(effectiveMusicScene==1); } }); }
  // Option 1B Tensor G5 NPC Social Brain: proximity pre-warm poll at HUD cadence (every 10 exploring
  // non-combat frames). Non-blocking: governor enforces combat rail-idle lock, thermal status < 2,
  // proximity radius <= 4.5 (cancel > 5.5), and <= 4 Hz burst cap; worker thread runs TPU off-GL.
  if(npcTpuBrain!=null && npcTpuBrain.isReady() && inWorld && !paused && !fightActiveCached && ++npcTpuPollFrames%10==0) {
   final int npcSlot=pollNpcTpuRequest(mask,android.os.SystemClock.uptimeMillis(),npcTpuInput);
   if(npcSlot>=0) npcTpuBrain.submitAsync(npcSlot,npcTpuInput);
  }
  // Voice milestone (C4): poll the native utterance queue at the HUD cadence (a change flag or every 10th frame). The sequence/stop pair is claimed on this thread so each event is queued once; speech itself runs on the UI thread, like the chat cue.
  // Batch 3 hardening (H1): while paused, the pause menu owns the voice (speakPauseMenu in showHud). The native queue still refreshes on steps=0 renders, so a presence change during the pause is claimed on resume and speaks then; polling here would speak covered content over the menu.
  if(voice!=null && !paused && (hudDirty || ++voicePollFrames%10==0)) {
   final String voiceEventText=voiceEvent();
   final long voiceSeq=VoicePolicy.parseSequence(voiceEventText),voiceStop=VoicePolicy.parseStop(voiceEventText);
   final String voiceText=VoicePolicy.parseText(voiceEventText);
   final boolean voiceSeqChanged=voiceSeq>=0 && voiceSeq!=lastVoiceSequence,voiceStopChanged=voiceStop>=0 && voiceStop!=lastVoiceStop;
   if(voiceSeqChanged || voiceStopChanged) {
    lastVoiceSequence=voiceSeq; lastVoiceStop=voiceStop;
    float rateMul=1.0f,pitchMul=1.0f;
    if(inWorld && voiceSeqChanged && !voiceText.isEmpty() && npcTpuBrain!=null && npcTpuBrain.isReady()) {
     npcTpuVoiceProsody(android.os.SystemClock.uptimeMillis(),npcTpuProsody);
     rateMul=npcTpuProsody[0]; pitchMul=npcTpuProsody[1];
    }
    final float speakRate=rateMul,speakPitch=pitchMul;
    runOnUiThread(()->{ if(voice==null) return; voice.setMuted(music!=null && music.muted()); if(voiceStopChanged) voice.stop(); if(voiceSeqChanged && !voiceText.isEmpty()) voice.speak(VoicePolicy.clean(HudText.readable(voiceText,this::controlName)),speakRate,speakPitch); });
   }
  }
  if(bossSuite && !fightActiveCached) { // Boss Suite (S1): the select/results text owns the HUD while no fight is live; suite fights fall through to the fight branch below. The pause overlay still wins when paused, inside showHud.
   if(hudDirty || ++frames%10==0) { hudDirty=false; final String label=suiteResultsDisplay(bossSuiteText()); runOnUiThread(()->showHud(label)); }
  }
  else if(inChallenge) {
   if(hudDirty || ++frames%10==0) { hudDirty=false; final String label="RAMEN TIME | PERFECT PRESSURE\n"+pressureChallengeText(); runOnUiThread(()->showHud(label)); }
  }
  else if(inCooking) {
   if(hudDirty || ++frames%10==0) { hudDirty=false; final String label="RAMEN TIME | COOKING\n"+cookingText(mask); runOnUiThread(()->showHud(label)); }
  }
  else if(inBuilder) {
   if(hudDirty || ++frames%10==0) { hudDirty=false; final String label="RAMEN TIME | BOWL BUILDER\n"+bowlBuilderText(mask); runOnUiThread(()->showHud(label)); }
  }
  else if(inSoy) {
   if(hudDirty || ++frames%10==0) { hudDirty=false; final String label="RAMEN TIME | SOY SAUCES\n"+progressText(mask); runOnUiThread(()->showHud(label)); }
  }
  else if(inFortune && (hudDirty || ++frames%10==0)) {
   hudDirty=false; final String label=profileLabel("RAMEN TIME | WORCESTER PUBLIC MARKET"+(paused?" | PAUSED":"")+"\n"+fortuneText());
   runOnUiThread(()->showHud(label));
  }
  else if(!inFortune && inWorld && (hudDirty || ++frames%10==0)) {
   hudDirty=false;
   // Day 3 G10: "Press Map" renders through the same replace() as
   // "Press Confirm". Touch-only players (no controller assigned) get
   // the WORLD MAP button instead of a controller keycode.
   // Phase F: "Press Confirm" here stays global on purpose: guide text is untargeted (any player may press). Targeted QTE prompts resolve per-player in cineHud.
   boolean noController=true; for(int id:controllers.assignments.devices) noController&=id<0;
   // "Press Confirm (X)" / "Press Collect" / "Press Map" now resolve inside
   // HudText.readable as tokens, so the button shows once as its symbol;
   // replacing here first printed "Press X (X)" (2026-12-14).
   final String worldContent=noController?worldText(mask).replace("Press Map","Tap WORLD MAP"):worldText(mask);
   genoSceneShown=worldContent.startsWith(HudFocus.GENO_LESSON_HEADER);
   // DEV-131: the disconnected token rides directly under the guide's
   // title line (HudFocus.withDisconnected), derived from the slot
   // assignments. The earlier form appended it after the whole guide,
   // below the fold, and read the frame input flags, which report a
   // touch-driven P1 as connected even after its pad dropped.
   final String label=HudFocus.underTitle(HudFocus.withDisconnected(worldContent,controllers.assignments.identities,controllers.assignments.devices),counterRefusalLine());
   final boolean cuesAudible=CueMixer.gameplayCueAudible(focused,paused,videoActive);
   if(!label.equals(lastWorldPostedLabel) || !worldContent.equals(lastWorldCueContent) || cuesAudible!=lastWorldCuesAudible || shownMapText!=null) {
    final boolean labelChanged=!label.equals(lastWorldPostedLabel);
    lastWorldPostedLabel=label; lastWorldCueContent=worldContent; lastWorldCuesAudible=cuesAudible; lastCounterLabel=""; lastOpeningLabel=""; lastFightLabel="";
    runOnUiThread(()->{ if(labelChanged) showHud(label); String scrollKey=shownMapText!=null?"MAP\n"+shownMapText:label; if(!scrollKey.equals(lastWorldScrollKey)) hudScroll.scrollTo(0,0); lastWorldScrollKey=scrollKey; java.util.EnumSet<CueMixer.Kind> textCues=textCueEdges.updateWorld(worldContent,cuesAudible); if(cues!=null) { if(textCues.contains(CueMixer.Kind.CHAT)) { int cue=chatCue(); if(cue!=0) cues.playChatCue(cue>>>16,cue&0xffff); } if(textCues.contains(CueMixer.Kind.CHEF_CHIME)) cues.playChefChime(); if(textCues.contains(CueMixer.Kind.LEVEL_UP)) cues.playLevelUp(); if(textCues.contains(CueMixer.Kind.QUEST_COMPLETE)) cues.playQuestComplete(); if(textCues.contains(CueMixer.Kind.UNLOCK)) cues.playUnlock(); if(textCues.contains(CueMixer.Kind.GATE)) cues.playGate(); if(textCues.contains(CueMixer.Kind.GATE_LOCKED)) cues.playGateLocked(); if(textCues.contains(CueMixer.Kind.PET_CHIME)) cues.playPetChime(); }
    String nextQuestCue=""; int qIdx=worldContent.indexOf("Quest: ");
    if(qIdx>=0) { int qEnd=worldContent.indexOf('\n',qIdx); nextQuestCue=qEnd>=0?worldContent.substring(qIdx,qEnd):worldContent.substring(qIdx); }
    if(!nextQuestCue.isEmpty() && !nextQuestCue.equals(lastQuestCueLine) && cuesAudible && controllers!=null) {
     int actor=MenuControls.actor(controllers.assignments.devices);
     if(actor>=0 && actor<Assignments.LIMIT && controllers.assignments.devices[actor]>=0) controllers.feedback.play(actor,Feedback.Event.ChargeReady);
    }
    if(!nextQuestCue.isEmpty()) lastQuestCueLine=nextQuestCue;
    lastWorldContent=label; });
   }
  }
  else if(!inFortune && !inWorld && inCounter && (hudDirty || ++frames%10==0)) {
   hudDirty=false; String counterRefusal=counterRefusalLine();
   final String counterContent=restaurantText(mask);
   StringBuilder text=new StringBuilder("RAMEN TIME | "+MenuControls.counterTitle(counterPanel,paused)+"\n").append(weatherText()).append('\n').append(counterContent);
   String counterFooter=MenuControls.counterFooter(counterPanel,glyphName("Dodge"));
   if(!counterFooter.isEmpty()) text.append('\n').append(counterFooter);
   String exploreReason=exploreRefusalText();
   if(exploreReason.isEmpty()) exploreRefused=false; // once nothing refuses, a later block (opening the cat menu) never brings the old refusal back unasked
   if(exploreRefused && !exploreReason.isEmpty()) text.append("\n").append(exploreReason);
   else if(exploreReason.isEmpty()) text.append("\nPress "+glyphName("Explore")+" to leave the market.");
   // The cat refusal names the guard that refused, read live, and
   // clears itself once nothing refuses (the stray arrived, the chat
   // closed), instead of one fixed line that stayed until the next tap.
   if(catRefused) { String catReason=catRefusalText(); if(catReason.isEmpty()) catRefused=false; else text.append("\n").append(catReason); }
   if(!counterRefusal.isEmpty()) text.append("\n").append(counterRefusal);
   final String label=profileLabel(HudFocus.withDisconnected(text.toString(),controllers.assignments.identities,controllers.assignments.devices)); final boolean labelChanged=!label.equals(lastCounterLabel); lastCounterLabel=label; lastWorldPostedLabel=""; lastOpeningLabel=""; lastFightLabel=""; runOnUiThread(()->{ boolean changed=!counterContent.equals(lastCounterContent); if(labelChanged) { showHud(label); if(changed) hudScroll.scrollTo(0,0); } if(textCueEdges.updateCounter(counterContent,CueMixer.gameplayCueAudible(focused,paused,videoActive)) && cues!=null) cues.playSlurp(); lastCounterContent=counterContent; }); // audio-depth-6: slurp edge evaluated every counter frame, so a held inaudible eat cues on return even when the label never changes again
  }
  else if(!inFortune && !inWorld && !inCounter && inOpening && (hudDirty || ++frames%10==0)) {
   hudDirty=false;
   final String openingShown=openingText();
   StringBuilder text=new StringBuilder("RAMEN TIME | WORCESTER PUBLIC MARKET"+(paused?" | PAUSED - Press "+glyphName("Confirm")+" to resume / "+glyphName("Dodge")+" controllers":"")+"\n").append(openingShown).append('\n');
   String cine=cinematicText(); if(!cine.isEmpty() && !FightHudPolicy.isLiveQtePrompt(cine)) text.append(cineHud(cine)).append('\n'); // single-surface rule: the central cue carries a live prompt (including tutorial practice), so the body never duplicates it; unlike the fight branch there is no live-fight gate because the cue shows for any live prompt
   // Intuitiveness (F5): the walking footer names movement input
   // during unpaused walking too, so declining the tutorial offer
   // never leaves movement unnamed.
   boolean showOpeningFooter=practiceCue.isEmpty() && !FightHudPolicy.isLiveQtePrompt(cine);
   if(showOpeningFooter && snapshot[126]>=3) text.append("Left stick: walk | Confirm: interact");
   else if(showOpeningFooter && (!walkingScene || paused)) text.append(snapshot[126]<1?(HudText.openingNamesContinue(openingShown)?"Left stick up/down: choose":"Press "+glyphName("Confirm")+" or "+glyphName("Throw")+" (touch: tap right side): continue | Left stick up/down: choose"):snapshot[126]==1?(touchFallback()?"Hold SKIP ARRIVAL to skip the entrance. "+glyphName("Confirm")+" still only advances dialogue.":"Hold "+glyphName("Charge")+" to skip the entrance (touch: hold SKIP ARRIVAL). Confirm still only advances dialogue."):"");
   // Single-surface rule: the opening names disconnected players only; ready players state nothing (the lobby already taught assignments). The token rides under the title line, as in the world branch (DEV-131).
   final String label=profileLabel(HudFocus.withDisconnected(text.toString(),controllers.assignments.identities,controllers.assignments.devices));
   if(!label.equals(lastOpeningLabel)) { lastOpeningLabel=label; lastWorldPostedLabel=""; lastCounterLabel=""; lastFightLabel=""; runOnUiThread(()->showHud(label)); }
  }
  else if(!inFortune && !inWorld && !inOpening && !inCounter && (hudDirty || ++frames%10==0)) {
   hudDirty=false;
   boolean regional=regionalActive();
   String bossName=regional?regionalBossName():"";
   // Fight HUD priority order (Batch P2, A10): the branch composes
   // four sections in priority order through FightHudPolicy: boss,
   // party, prompts, transient. There is no priority mechanism;
   // order IS composition order, and the 40% cap scrolls with the
   // top pinned, so transient lines drop first and the boss line
   // never drops. Every pre-existing appended literal below is
   // unchanged apart from the noted revive change and the Susano
   // suffix moving to the phase line; the phase and skip lines are
   // the only additions. The revive prompt loses its leading blank
   // line (it is no longer last) and gains a trailing newline.
   StringBuilder boss=new StringBuilder("RAMEN TIME | "+(paused?"PAUSED - Press "+glyphName("Confirm")+" to resume":(regional?bossName+" HP ":snapshot[124]>=3?"POLTRIUMPH - PHASE III HP ":snapshot[124]>=2?"PHOENIX FLOWER - PHASE II HP ":"THE GOLDEN CHICKEN - PHASE I HP ")+(int)snapshot[120])+(!paused && FightHudPolicy.enraged(regional,bossName,(int)snapshot[120],fightMaxHealth(),(int)snapshot[124])?" ENRAGED":"")+(bossSuite && !paused && fightActiveCached?" | "+FightHudPolicy.suiteTime((int)snapshot[121]):"")+"\n");
   if(snapshot[125]==1 || snapshot[125]==2) {
    String result=progressText(mask); int firstLine=result.indexOf('\n');
    boss.setLength(0);
    boss.append(snapshot[125]==1?"Victory!\nThe chicken returns to normal and leaves.\n\n":"You're cooked\nYour campaign progress is safe.\n\n");
    boss.append(firstLine>=0?result.substring(firstLine+1):result);
   }
   // The phase/stage line reads second in the boss section, from
   // snapshot slot 124 and the single-home phase-count table
   // (FightHudPolicy rule 7). Suppressed on result screens.
   if(snapshot[125]!=1 && snapshot[125]!=2) { String phase=FightHudPolicy.phaseLine(regional,bossName,(int)snapshot[124]); if(!phase.isEmpty()) boss.append(phase).append('\n'); }

   String cine=cinematicText();
   StringBuilder prompts=fightPrompts; prompts.setLength(0); // D9: the fight HUD builders and token array are reused across rebuilds (render thread only)
   // One persistent skip line during the transition beats, naming
   // the player's own Explore binding (FightHudPolicy rule 8). The
   // beats title rides the transient section below; the token never
   // displays (cineHud strips it).
   if(FightHudPolicy.isBeatSkipText(cine)) prompts.append(FightHudPolicy.skipLine(glyphName("Explore"))).append('\n');
   int crewMask=companionMask();
   int displayMask=mask | crewMask;
   boolean humanDown=false,anyDown=false;
   for(int p=0;p<12;p++) {
    if((displayMask&(1<<p))!=0 && snapshot[p*10+3]<=0) anyDown=true;
    if((mask&(1<<p))!=0 && snapshot[p*10+3]<=0) humanDown=true;
   }
   if(humanDown && crewMask!=0) prompts.append("Your crew is coming to revive you!\n");
   else if(anyDown && Integer.bitCount(displayMask)>1) prompts.append("Hold "+glyphName("Confirm")+" near a downed teammate to revive. A second player beside them makes it faster. A downed player can hold "+glyphName("Confirm")+" to pass eggs. Stand on the boss, not charging, to cover a friend who is charging.\n");
   if(paused) prompts.append("Move: left stick | Aim: right stick | "+glyphName("Throw")+" throw | "+glyphName("Dodge")+" dodge | Hold/release "+glyphName("Charge")+" charge | "+glyphName("Collect")+" pickup at piles | "+glyphName("Guard")+" guard | Hold "+glyphName("Guard")+" + Press "+glyphName("Confirm")+": Antidote | "+glyphName("Soy sauce")+" soy sauces | "+glyphName("Explore")+" explore\n");
   if(!regional && (snapshot[125]==1 || snapshot[125]==2)) prompts.append(glyphName("Explore")+" (Explore binding) / EXPLORE DISTRICT: walk Market and Canal District.\n");
   // HUD reformat: a live fight shows one compact party line (P-number
   // + HP or flag per present player) instead of a row per player, so
   // the party block is gone and the block lands well under the 40%
   // cap. Result screens keep the full rows. The predicate mirrors
   // showHud's liveFight exactly; paused text is discarded there.
   boolean liveFightText=FightHudPolicy.liveFightText(paused,fightActiveCached,(int)snapshot[125]);
   StringBuilder party=fightParty; party.setLength(0);
   if(liveFightText) {
    String[] tokens=fightTokens; int tokenCount=0;
    int cap=eggCap();
    for(int p=0;p<12;p++) if((displayMask&(1<<p))!=0) {
     boolean isComp=(crewMask&(1<<p))!=0;
     if(isComp) {
      int hp=(int)snapshot[p*10+3];
      tokens[tokenCount++]=FightHudPolicy.companionToken(playerName(p),hp);
     } else {
      tokens[tokenCount++]=FightHudPolicy.partyToken(p,(int)snapshot[p*10+3],(int)snapshot[p*10+2],HudFocus.disconnected(controllers.assignments.identities[p],controllers.assignments.devices[p]),pickupDelta(p),cap);
     }
    }
    if(tokenCount>0) party.append(FightHudPolicy.partyLine(tokens,tokenCount)).append('\n');
   } else {
    for(int p=0;p<12;p++) if((displayMask&(1<<p))!=0) {
     boolean isComp=(crewMask&(1<<p))!=0;
     party.append(isComp?"NPC ":"P"+(p+1)+" ").append(playerName(p)).append(snapshot[p*10+3]<=0?" DOWN":(!isComp && HudFocus.disconnected(controllers.assignments.identities[p],controllers.assignments.devices[p]))?" DISCONNECTED":"").append(" | HP ").append((int)snapshot[p*10+3]).append(" | Eggs ").append((int)snapshot[p*10+2]);
     int pickup=pickupDelta(p); if(pickup>0) party.append(" +").append(pickup).append(pickup==1?" egg":" eggs"); // RT-10: "+5 eggs" in words, never colour
     if(snapshot[p*10+9]>0) party.append(" | Helping ").append((int)(snapshot[p*10+9]*100)).append('%');
     party.append('\n');
    }
   }
   StringBuilder transientText=fightTransient; transientText.setLength(0);
   if(!cine.isEmpty() && !(fightActiveCached && FightHudPolicy.isLiveQtePrompt(cine))) transientText.append(cineHud(cine)).append("\n"); // phase cinematics (M15/M16) and regional intros (M17) show their prompt here, except a live QTE prompt during a live fight: the central cue carries it, so the HUD body does not duplicate it (fight-text fix). The opening branch has its own copy
   if(exploreRefused) { String reason=exploreRefusalText(); if(!reason.isEmpty()) transientText.append(reason).append("\n"); else exploreRefused=false; }
   String counterRefusal=counterRefusalLine(); if(!counterRefusal.isEmpty()) transientText.append(counterRefusal).append("\n");
   if(paused) transientText.append(progressText(mask));
   final String label=profileLabel(FightHudPolicy.composeFightHud(boss.toString(),party.toString(),prompts.toString(),transientText.toString()));
   if(!label.equals(lastFightLabel)) { lastFightLabel=label; lastWorldPostedLabel=""; lastCounterLabel=""; lastOpeningLabel=""; runOnUiThread(()->showHud(label)); }
  }
  } finally { lastJavaPost=System.nanoTime()-afterNative; }
 }
 // The refused RAMEN COUNTER tap's reason, read live, while it is fresh
 // (MenuControls.refusalFresh); afterwards, or once nothing refuses, it
 // clears and returns "".
 private String counterRefusalLine() {
  if(!counterRefused) return "";
  String reason=MenuControls.refusalFresh(counterRefusedAtMs,android.os.SystemClock.uptimeMillis())?counterRefusalText():"";
  if(reason.isEmpty()) counterRefused=false;
  return reason;
 }
 private byte[] captureFight() {
  // Before the first surface, do not overwrite an existing checkpoint with global defaults.
  return restoredFight!=null?restoredFight:saveArena();
 }
 private byte[] captureOpening() {
  if(restoredOpening!=null) return restoredOpening;
  return resetRequested?null:saveOpening(); // before the first surface the native opening is still unset
 }
 private byte[] captureMeal() {
  if(restoredMeal!=null) return restoredMeal;
  return resetRequested?null:saveMeal();
 }
 private byte[] captureStory() {
  if(restoredStory!=null) return restoredStory;
  return resetRequested?null:saveStory();
 }
 private byte[] captureCat() {
  if(restoredCat!=null) return restoredCat;
  return resetRequested?null:saveCat();
 }
 private byte[] captureWeather() {
  if(restoredWeather!=null) return restoredWeather;
  return resetRequested?null:saveWeather();
 }
 private byte[] captureCooking() {
  if(restoredCooking!=null) return restoredCooking;
  return resetRequested?null:saveCooking();
 }
 private byte[] captureCustomer() {
  if(restoredCustomer!=null) return restoredCustomer;
  return resetRequested?null:saveCustomer();
 }
 private byte[] captureWorld() {
  if(restoredWorld!=null) return restoredWorld;
  return resetRequested?null:saveWorld();
 }
 private byte[] captureWinter() {
  if(restoredWinter!=null) return restoredWinter;
  return resetRequested?null:saveWinter();
 }
 private byte[] captureChats() {
  if(restoredChats!=null) return restoredChats;
  return resetRequested?null:saveChats();
 }
 private byte[] captureQuests() {
  if(restoredQuests!=null) return restoredQuests;
  return resetRequested?null:saveQuests();
 }
 private byte[] captureHospital() {
  if(restoredHospital!=null) return restoredHospital;
  return resetRequested?null:saveHospital();
 }
 private byte[] captureFortune() {
  if(restoredFortune!=null) return restoredFortune;
  return resetRequested?null:saveFortune();
 }
 // Boss Suite best times (Batch S3, D-S2): read the persisted best for this result from the suite-only prefs file, build the displayed card through BossSuiteTimes, and store a new record. Runs only from the suite HUD branch (bossSuite is true there); the guard below keeps campaign text out even if called elsewhere. The display is computed BEFORE the store, so the delta compares against the prior best, never the just-written one. The latch (lastSuiteResultKey/Text) keeps the once-per-result discipline: the frame loop re-polls every 10 frames. This is the ONLY reader/writer of "boss-suite-times": no campaign code reads it, shouldPersist() never gates it (it is false in suite mode by design), and the newGame prefs clear targets the checkpoint file only, so suite times survive it. A corrupt prefs file fails closed: unreadable values read as no best, a failed write leaves the previous best intact, and nothing here throws into the frame loop.
 private String suiteResultsDisplay(String text) {
  if(!bossSuite || text==null) return text==null?"":text;
  BossSuiteTimes.Result parsed=BossSuiteTimes.parseTrailer(text);
  if(parsed==null) return BossSuiteTimes.stripTrailer(text);
  String key=BossSuiteTimes.resultKey(parsed);
  if(key.equals(lastSuiteResultKey) && lastSuiteResultText!=null) return lastSuiteResultText;
  android.content.SharedPreferences times=null;
  Long priorBest=null;
  String fingerprint=null;
  boolean schemaOk=true;
  try {
   times=getSharedPreferences(BossSuiteTimes.PREFS_NAME,MODE_PRIVATE);
   int schema=times.getInt(BossSuiteTimes.KEY_SCHEMA,-1);
   if(schema!=-1 && schema!=BossSuiteTimes.SCHEMA_VERSION) schemaOk=false; // a future schema version: read nothing, write nothing
   if(schemaOk) {
    if(times.contains(BossSuiteTimes.bestKey(parsed.row,parsed.tier))) { long stored=times.getLong(BossSuiteTimes.bestKey(parsed.row,parsed.tier),-1); if(stored>=0) priorBest=stored; }
    fingerprint=times.getString(BossSuiteTimes.recordKey(parsed.row,parsed.tier),null);
   }
  } catch(RuntimeException bad) { priorBest=null; fingerprint=null; schemaOk=true; }
  String shown=BossSuiteTimes.augment(text,priorBest,fingerprint);
  if(schemaOk && times!=null && BossSuiteTimes.shouldStore(parsed,priorBest)) {
   try { times.edit().putLong(BossSuiteTimes.bestKey(parsed.row,parsed.tier),parsed.ticks).putString(BossSuiteTimes.recordKey(parsed.row,parsed.tier),BossSuiteTimes.fingerprint(parsed)).putInt(BossSuiteTimes.KEY_SCHEMA,BossSuiteTimes.SCHEMA_VERSION).commit(); } catch(RuntimeException bad) { android.util.Log.w("RamenTime","Boss Suite best time could not be stored; the previous best stands"); }
  }
  lastSuiteResultKey=key;
  lastSuiteResultText=shown;
  return shown;
 }
 // Boss Suite no-write guard (Batch S0, B6 Layer 2): the suite
 // never persists. Every campaign write point calls this helper,
 // following the graphicsProbe short-circuit precedent, so a
 // future write point that calls it is guarded by construction.
 // Display, telemetry, music, and voice prefs are NOT campaign
 // progress and are deliberately not gated here.
 private boolean shouldPersist() { return !graphicsProbe && !bossSuite; }
 private void persistFortuneNow() {
  if(!shouldPersist()) return;
  byte[] record=saveFortune();
  boolean stored=record!=null && getSharedPreferences(checkpointName,MODE_PRIVATE).edit().putString("fortune",android.util.Base64.encodeToString(record,android.util.Base64.NO_WRAP)).commit();
  if(!stored) android.util.Log.w("RamenTime","One-shot completion write failed; lifecycle save will retry");
 }
 // Phase C: the roster commits to the separate "profiles" prefs file
 // (key "roster", Base64 RTPROFILE record) with the lifecycle save, so
 // profile mutations between pauses stay pending (M-4) until the next
 // lifecycle save commits them. The watermark advances only when the
 // commit succeeds; a failed commit leaves new ids pending.
 private void persistProfiles() {
  if(!shouldPersist()) return;
  byte[] record=restoredProfiles!=null?restoredProfiles:resetRequested?null:saveProfiles();
  if(record==null) return;
  byte[] credit=restoredCreditLog!=null?restoredCreditLog:resetRequested?null:saveCreditLog();
  android.content.SharedPreferences.Editor profilesEditor=getSharedPreferences("profiles",MODE_PRIVATE).edit().putString("roster",android.util.Base64.encodeToString(record,android.util.Base64.NO_WRAP));
  if(credit!=null) profilesEditor.putString("creditApplied",android.util.Base64.encodeToString(credit,android.util.Base64.NO_WRAP));
  boolean stored=profilesEditor.commit();
  if(stored) confirmProfilesCommitted(); else android.util.Log.w("RamenTime","Profiles record could not be persisted; new ids stay pending");
 }
 private volatile String restoreNotices; // A27: restore rejections, shown in the HUD (volatile: written on the init path, read in showHud).
 private String lockedSummary; // A32: visible locked touch-bar buttons + reasons, from the previous refresh.
 private void noteRejected(String message) { android.util.Log.w("RamenTime",message); restoreNotices=restoreNotices==null?message:restoreNotices+"\n"+message; }
 private String lockedReason(int tag) { switch(tag) { case 1<<2: return "visit the ramen counter first"; case 1<<3: return "begin a quest first"; case 1<<4: return "visit the ramen counter or explore a district"; case 1<<8: return "wait for the stray cat to arrive"; case 1<<9: return "visit the Canal first"; case 1<<10: return "finish the fight first"; default: return "keep playing to unlock"; } }
 private boolean persistFight() {
  if(!shouldPersist()) { lastSaveRefusal=null; return true; }
  // Save rule (Boss design 2026-12-09): saving never happens
  // mid-fight. A refused save writes nothing; the last checkpoint
  // save stands and Continue resumes there.
  if(campaignMode && !canSaveNow()) { lastSaveRefusal=saveRefusalReason(); return true; }
  lastSaveRefusal=null;
  byte[] state=captureFight(); if(state==null) return false; // nothing captured, nothing written: never report saved (save depth pass 2)
  byte[] market=captureOpening();
  android.content.SharedPreferences.Editor editor=getSharedPreferences(checkpointName,MODE_PRIVATE).edit();
  if(market!=null) editor.putString("opening",android.util.Base64.encodeToString(market,android.util.Base64.NO_WRAP));
  byte[] food=captureMeal(); if(food!=null) editor.putString("meal",android.util.Base64.encodeToString(food,android.util.Base64.NO_WRAP));
  byte[] story=captureStory(); if(story!=null) editor.putString("story",android.util.Base64.encodeToString(story,android.util.Base64.NO_WRAP));
  byte[] cat=captureCat(); if(cat!=null) editor.putString("cat",android.util.Base64.encodeToString(cat,android.util.Base64.NO_WRAP));
  byte[] weather=captureWeather(); if(weather!=null) editor.putString("weather",android.util.Base64.encodeToString(weather,android.util.Base64.NO_WRAP));
  byte[] cooking=captureCooking(); if(cooking!=null) editor.putString("cooking",android.util.Base64.encodeToString(cooking,android.util.Base64.NO_WRAP));
  byte[] customer=captureCustomer(); if(customer!=null) editor.putString("customer",android.util.Base64.encodeToString(customer,android.util.Base64.NO_WRAP));
  byte[] world=captureWorld(); if(world!=null) editor.putString("world",android.util.Base64.encodeToString(world,android.util.Base64.NO_WRAP));
  byte[] winter=captureWinter(); if(winter!=null) editor.putString("winter",android.util.Base64.encodeToString(winter,android.util.Base64.NO_WRAP));
  byte[] chats=captureChats(); if(chats!=null) editor.putString("chats",android.util.Base64.encodeToString(chats,android.util.Base64.NO_WRAP));
  byte[] quests=captureQuests(); if(quests!=null) editor.putString("quests",android.util.Base64.encodeToString(quests,android.util.Base64.NO_WRAP));
  byte[] hospital=captureHospital(); if(hospital!=null) editor.putString("hospital",android.util.Base64.encodeToString(hospital,android.util.Base64.NO_WRAP));
  byte[] fortune=captureFortune(); if(fortune!=null) editor.putString("fortune",android.util.Base64.encodeToString(fortune,android.util.Base64.NO_WRAP));
  byte[] progression=restoredProgress!=null?restoredProgress:resetRequested?null:saveProgress(); if(progression!=null) editor.putString("progress",android.util.Base64.encodeToString(progression,android.util.Base64.NO_WRAP));
  byte[] levels=restoredLevels!=null?restoredLevels:resetRequested?null:saveLevels(); if(levels!=null && levels.length>0) editor.putString("levels",android.util.Base64.encodeToString(levels,android.util.Base64.NO_WRAP));
  byte[] loadouts=restoredLoadouts!=null?restoredLoadouts:resetRequested?null:saveLoadouts(); if(loadouts!=null && loadouts.length>0) editor.putString("loadouts",android.util.Base64.encodeToString(loadouts,android.util.Base64.NO_WRAP));
  byte[] mastery=restoredMastery!=null?restoredMastery:resetRequested?null:saveMastery(); if(mastery!=null && mastery.length>0) editor.putString("mastery",android.util.Base64.encodeToString(mastery,android.util.Base64.NO_WRAP));
  byte[] campaign=restoredCampaign!=null?restoredCampaign:resetRequested?null:saveCampaign(); if(campaign!=null && campaign.length>0) editor.putString("campaign",android.util.Base64.encodeToString(campaign,android.util.Base64.NO_WRAP));
  byte[] clock=restoredClock!=null?restoredClock:resetRequested?null:saveClock(); if(clock!=null) editor.putString("clock",android.util.Base64.encodeToString(clock,android.util.Base64.NO_WRAP));
  byte[] stuggle=restoredStuggle!=null?restoredStuggle:resetRequested?null:saveStuggle(); if(stuggle!=null) editor.putString("stuggle",android.util.Base64.encodeToString(stuggle,android.util.Base64.NO_WRAP));
  byte[] turtle=restoredTurtle!=null?restoredTurtle:resetRequested?null:saveTurtle(); if(turtle!=null) editor.putString("turtle",android.util.Base64.encodeToString(turtle,android.util.Base64.NO_WRAP));
  byte[] missRamen=restoredMissRamen!=null?restoredMissRamen:resetRequested?null:saveMissRamen(); if(missRamen!=null) editor.putString("missRamen",android.util.Base64.encodeToString(missRamen,android.util.Base64.NO_WRAP)); byte[] missInterior=restoredMissInterior!=null?restoredMissInterior:resetRequested?null:saveMissInterior(); if(missInterior!=null) editor.putString("missInterior",android.util.Base64.encodeToString(missInterior,android.util.Base64.NO_WRAP)); byte[] totalityWall=restoredTotalityWall!=null?restoredTotalityWall:resetRequested?null:saveTotalityWall(); if(totalityWall!=null) editor.putString("totalityWall",android.util.Base64.encodeToString(totalityWall,android.util.Base64.NO_WRAP)); byte[] worcesterCommon=restoredWorcesterCommon!=null?restoredWorcesterCommon:resetRequested?null:saveWorcesterCommon(); if(worcesterCommon!=null) editor.putString("worcesterCommon",android.util.Base64.encodeToString(worcesterCommon,android.util.Base64.NO_WRAP)); byte[] unionStation=restoredUnionStation!=null?restoredUnionStation:resetRequested?null:saveUnionStation(); if(unionStation!=null) editor.putString("unionStation",android.util.Base64.encodeToString(unionStation,android.util.Base64.NO_WRAP)); byte[] mechanicsHall=restoredMechanicsHall!=null?restoredMechanicsHall:resetRequested?null:saveMechanicsHall(); if(mechanicsHall!=null) editor.putString("mechanicsHall",android.util.Base64.encodeToString(mechanicsHall,android.util.Base64.NO_WRAP)); byte[] blackstoneCanal=restoredBlackstoneCanal!=null?restoredBlackstoneCanal:resetRequested?null:saveBlackstoneCanal(); if(blackstoneCanal!=null) editor.putString("blackstoneCanal",android.util.Base64.encodeToString(blackstoneCanal,android.util.Base64.NO_WRAP)); byte[] bancroftTower=restoredBancroftTower!=null?restoredBancroftTower:resetRequested?null:saveBancroftTower(); if(bancroftTower!=null) editor.putString("bancroftTower",android.util.Base64.encodeToString(bancroftTower,android.util.Base64.NO_WRAP)); byte[] greenHillPark=restoredGreenHillPark!=null?restoredGreenHillPark:resetRequested?null:saveGreenHillPark(); if(greenHillPark!=null) editor.putString("greenHillPark",android.util.Base64.encodeToString(greenHillPark,android.util.Base64.NO_WRAP)); byte[] antiquarianSociety=restoredAntiquarianSociety!=null?restoredAntiquarianSociety:resetRequested?null:saveAntiquarianSociety(); if(antiquarianSociety!=null) editor.putString("antiquarianSociety",android.util.Base64.encodeToString(antiquarianSociety,android.util.Base64.NO_WRAP)); byte[] historicalEasterEggs=restoredHistoricalEasterEggs!=null?restoredHistoricalEasterEggs:resetRequested?null:saveHistoricalEasterEggs(); if(historicalEasterEggs!=null) editor.putString("historicalEasterEggs",android.util.Base64.encodeToString(historicalEasterEggs,android.util.Base64.NO_WRAP)); byte[] historicalMap=restoredHistoricalMap!=null?restoredHistoricalMap:resetRequested?null:saveHistoricalMap(); if(historicalMap!=null) editor.putString("historicalMap",android.util.Base64.encodeToString(historicalMap,android.util.Base64.NO_WRAP)); byte[] bettysExterior=restoredBettysExterior!=null?restoredBettysExterior:resetRequested?null:saveBettysExterior(); if(bettysExterior!=null) editor.putString("bettysExterior",android.util.Base64.encodeToString(bettysExterior,android.util.Base64.NO_WRAP)); byte[] bettysInterior=restoredBettysInterior!=null?restoredBettysInterior:resetRequested?null:saveBettysInterior(); if(bettysInterior!=null) editor.putString("bettysInterior",android.util.Base64.encodeToString(bettysInterior,android.util.Base64.NO_WRAP)); byte[] southbridgeNpcs=restoredSouthbridgeNpcs!=null?restoredSouthbridgeNpcs:resetRequested?null:saveSouthbridgeNpcs(); if(southbridgeNpcs!=null) editor.putString("southbridgeNpcs",android.util.Base64.encodeToString(southbridgeNpcs,android.util.Base64.NO_WRAP)); byte[] historicalNpcs=restoredHistoricalNpcs!=null?restoredHistoricalNpcs:resetRequested?null:saveHistoricalNpcs(); if(historicalNpcs!=null) editor.putString("historicalNpcs",android.util.Base64.encodeToString(historicalNpcs,android.util.Base64.NO_WRAP)); byte[] gear=restoredGear!=null?restoredGear:resetRequested?null:saveGear(); if(gear!=null) editor.putString("gear",android.util.Base64.encodeToString(gear,android.util.Base64.NO_WRAP)); byte[] brothWalkers=restoredBrothWalkers!=null?restoredBrothWalkers:resetRequested?null:saveBrothWalkers(); if(brothWalkers!=null) editor.putString("brothWalkers",android.util.Base64.encodeToString(brothWalkers,android.util.Base64.NO_WRAP));
  byte[] npcs=restoredNpcs!=null?restoredNpcs:resetRequested?null:saveNpcs(); if(npcs!=null) editor.putString("npcs",android.util.Base64.encodeToString(npcs,android.util.Base64.NO_WRAP)); byte[] npcMemory=restoredNpcMemory!=null?restoredNpcMemory:resetRequested?null:saveNpcMemory(); if(npcMemory!=null) editor.putString("npcMemory",android.util.Base64.encodeToString(npcMemory,android.util.Base64.NO_WRAP));
  byte[] technocopia=restoredTechnocopia!=null?restoredTechnocopia:resetRequested?null:saveTechnocopia(); if(technocopia!=null) editor.putString("technocopia",android.util.Base64.encodeToString(technocopia,android.util.Base64.NO_WRAP));
  byte[] kaedama=restoredKaedama!=null?restoredKaedama:resetRequested?null:saveKaedama(); if(kaedama!=null) editor.putString("kaedama",android.util.Base64.encodeToString(kaedama,android.util.Base64.NO_WRAP));
  byte[] wave3Lore=restoredWave3Lore!=null?restoredWave3Lore:resetRequested?null:saveWave3Lore(); if(wave3Lore!=null) editor.putString("wave3Lore",android.util.Base64.encodeToString(wave3Lore,android.util.Base64.NO_WRAP));
  byte[] wooBoxes=restoredWooBoxes!=null?restoredWooBoxes:resetRequested?null:saveWooBoxes(); if(wooBoxes!=null) editor.putString("wooBoxes",android.util.Base64.encodeToString(wooBoxes,android.util.Base64.NO_WRAP));
  byte[] ramenPassport=restoredRamenPassport!=null?restoredRamenPassport:resetRequested?null:saveRamenPassport(); if(ramenPassport!=null) editor.putString("ramenPassport",android.util.Base64.encodeToString(ramenPassport,android.util.Base64.NO_WRAP));
  byte[] boss=restoredBoss!=null?restoredBoss:resetRequested?null:saveBossProgress(); if(boss!=null) editor.putString("boss",android.util.Base64.encodeToString(boss,android.util.Base64.NO_WRAP));
  byte[] domain=restoredDomain!=null?restoredDomain:resetRequested?null:saveDomain(); if(domain!=null) editor.putString("domain",android.util.Base64.encodeToString(domain,android.util.Base64.NO_WRAP));
  byte[] convergence=restoredConvergence!=null?restoredConvergence:resetRequested?null:saveConvergence(); if(convergence!=null) editor.putString("convergence",android.util.Base64.encodeToString(convergence,android.util.Base64.NO_WRAP));
  if(campaignMode) { byte[] slotMeta=saveSlotMeta(saveSlot); if(slotMeta!=null) editor.putString("slot",android.util.Base64.encodeToString(slotMeta,android.util.Base64.NO_WRAP)); }
  boolean stored=editor
   .putString("fight",android.util.Base64.encodeToString(state,android.util.Base64.NO_WRAP))
   .putBoolean("paused",paused).putBoolean("touchPlayer",touchPlayer).commit();
  if(!stored) android.util.Log.w("RamenTime","Fight checkpoint could not be persisted");
  persistProfiles();
  return stored;
 }
 @Override public void finish() {
  // Boss Suite exit hygiene (Batch S0, B6): every finish path
  // (pause menu, touch buttons, system Back) funnels through
  // here, so the native session is reset to defaults BEFORE the
  // activity ends and no stub transient state can leak into the
  // next campaign launch in this process. The !isDestroyed guard
  // (S0 fix round): a finish() posted by the stub-exit poll can
  // land after rotation destroyed this instance and a new one
  // recreated the session; a destroyed instance must not reset
  // the new instance's session.
  if(bossSuite && nativeLoaded && !isDestroyed()) exitBossSuite();
  if(controllers!=null) {
   Intent result=new Intent(); result.putExtra("identities",controllers.assignments.identities.clone()); result.putExtra("devices",controllers.assignments.devices.clone()); result.putStringArrayListExtra("ambiguous",new ArrayList<>(controllers.ambiguous)); setResult(RESULT_OK,result);
  }
  super.finish();
 }
 @Override protected void onStart() {
  super.onStart();
  getSystemService(InputManager.class).registerInputDeviceListener(touchpadDevices,null);
 }
 @Override protected void onStop() {
  getSystemService(InputManager.class).unregisterInputDeviceListener(touchpadDevices);
  super.onStop();
 }
 @Override protected void onResume() { super.onResume(); if(vulkanSurface!=null) markVulkanPending(); if(triggers==null) triggers=new DualSenseTriggers(this); triggers.start(); if(power!=null) power.addThermalStatusListener(getMainExecutor(),thermalListener); if(controllers!=null) { controllers.start(); queueRenderEvent(()->{ last=0; accumulator=0; }); if(surface!=null) surface.onResume(); } videoAssertArmed(); videoRestartAfterBackground(); }
 @Override protected void onPause() { clearVulkanPending(); if(triggers!=null) triggers.stop(); videoStopSilent(); framePump=false; qaLabRunner.cancel(); if(telemetryEnabled) telemetryDrainToStore(); Choreographer.getInstance().removeFrameCallback(renderTick); if(power!=null) power.removeThermalStatusListener(thermalListener); if(music!=null) music.active(false); if(voice!=null) voice.stop(); focused=false; if(controllers!=null) { cancelControls(); controllers.close(); if(surface!=null) surface.onPause(); boolean saved=persistFight(); if(!bossSuite) android.widget.Toast.makeText(this,lastSaveRefusal!=null?lastSaveRefusal:(saved?"Saved. "+checkpointLabel():"Save failed; your progress may be lost."),android.widget.Toast.LENGTH_SHORT).show(); /* Suite mode suppresses the toast: the suite deliberately saves nothing, so "Saved." would be a lie. */ } super.onPause(); }
 @Override public void onWindowFocusChanged(boolean focus) { super.onWindowFocusChanged(focus); focused=focus; if(!focus) xpDismissKeys.clear(); updateTouchpadCapture(); if(focus) immersiveGame(); if(!focus) videoPauseForMenu(); else if(!paused) videoResumeFromMenu(); if(!focus && controllers!=null) cancelControls(); updateRendering(); }
 @Override protected void onDestroy() { if(triggers!=null) { triggers.shutdown(); triggers=null; } videoStopSilent(); if(npcTpuBrain!=null) { npcTpuBrain.close(); npcTpuBrain=null; } if(music!=null) music.close(); if(cues!=null) cues.close(); if(voice!=null) voice.close(); framePacing.detach(); super.onDestroy(); }
 @Override public void onTrimMemory(int level) {
  super.onTrimMemory(level);
  if(level>=android.content.ComponentCallbacks2.TRIM_MEMORY_UI_HIDDEN) {
   if(!(paused && pausePanel==2)) { journalTargets=null; journalTargetsLoaded=false; }
   lastWorldPostedLabel=""; lastWorldCueContent=""; lastCounterLabel=""; lastOpeningLabel=""; lastFightLabel="";
   lastHudSource=""; hudDirty=true;
   if(!focused && voice!=null) voice.stop();
  }
 }
 @Override public void onLowMemory() {
  super.onLowMemory();
  if(!(paused && pausePanel==2)) { journalTargets=null; journalTargetsLoaded=false; }
  lastWorldPostedLabel=""; lastWorldCueContent=""; lastCounterLabel=""; lastOpeningLabel=""; lastFightLabel="";
  lastHudSource=""; hudDirty=true;
  if(!focused && voice!=null) voice.stop();
 }
 private static byte[] nonEmpty(byte[] record) { return record!=null && record.length>0?record:null; } // Phase H: a suppressed legacy save (empty array) must not reach the Bundle; null falls back to the stored fossil on restore.
 // Boss Suite (Batch S0, B6 Layer 2): in suite mode the record
 // capture is skipped so no suite record enters the Bundle, while
 // the roster and UI puts after the records still run: onCreate
 // reads the roster from the saved Bundle on recreation, so
 // skipping them would lose the party on rotation.
 private static final int BUNDLE_SPILL_THRESHOLD_BYTES=256*1024;
 private static final String BUNDLE_SPILL_FILE="instance-records.bin";
 private void restoreSpilledRecords(Bundle saved) {
 if(saved==null || !saved.containsKey("recordsFile")) return;
String name=saved.getString("recordsFile");
saved.remove("recordsFile");
if(!BUNDLE_SPILL_FILE.equals(name)) return;
java.io.File file=new java.io.File(getNoBackupFilesDir(),BUNDLE_SPILL_FILE);
 if(!file.isFile()) return;
android.os.Parcel parcel=android.os.Parcel.obtain();
try {
byte[] bytes;
try(java.io.FileInputStream in=new java.io.FileInputStream(file); java.io.ByteArrayOutputStream buf=new java.io.ByteArrayOutputStream()) {
 byte[] chunk=new byte[8192]; int n;
while((n=in.read(chunk))>0) buf.write(chunk,0,n);
bytes=buf.toByteArray();
}
parcel.unmarshall(bytes,0,bytes.length);
parcel.setDataPosition(0);
 Bundle spilled=parcel.readBundle(getClassLoader());
if(spilled!=null) saved.putAll(spilled);
} catch(Exception ignored) {
} finally {
parcel.recycle();
file.delete();
}
 }
 private void writeRecordsWithSpill(Bundle out,Bundle records) {
android.os.Parcel parcel=android.os.Parcel.obtain();
try {
parcel.writeBundle(records);
if(parcel.dataSize()<=BUNDLE_SPILL_THRESHOLD_BYTES) { out.putAll(records); return; }
 byte[] bytes=parcel.marshall();
java.io.File dir=getNoBackupFilesDir();
java.io.File tmp=new java.io.File(dir,BUNDLE_SPILL_FILE+".tmp");
java.io.File dst=new java.io.File(dir,BUNDLE_SPILL_FILE);
try(java.io.FileOutputStream fos=new java.io.FileOutputStream(tmp)) { fos.write(bytes); fos.getFD().sync(); }
 if(tmp.renameTo(dst)) { out.putString("recordsFile",BUNDLE_SPILL_FILE); return; }
tmp.delete();
out.putAll(records);
} catch(Exception ignored) {
out.putAll(records);
} finally {
parcel.recycle();
}
 }
 @Override protected void onSaveInstanceState(Bundle out) { super.onSaveInstanceState(out); if(controllers!=null && !graphicsProbe) { if(shouldPersist()) { Bundle records=new Bundle(); records.putByteArray("progress",restoredProgress!=null?restoredProgress:resetRequested?null:saveProgress()); records.putByteArray("levels",nonEmpty(restoredLevels!=null?restoredLevels:resetRequested?null:saveLevels())); records.putByteArray("loadouts",nonEmpty(restoredLoadouts!=null?restoredLoadouts:resetRequested?null:saveLoadouts())); records.putByteArray("mastery",nonEmpty(restoredMastery!=null?restoredMastery:resetRequested?null:saveMastery())); records.putByteArray("profiles",restoredProfiles!=null?restoredProfiles:resetRequested?null:saveProfiles()); records.putByteArray("campaign",nonEmpty(restoredCampaign!=null?restoredCampaign:resetRequested?null:saveCampaign())); records.putByteArray("creditApplied",restoredCreditLog!=null?restoredCreditLog:resetRequested?null:saveCreditLog()); records.putByteArray("clock",restoredClock!=null?restoredClock:resetRequested?null:saveClock()); records.putByteArray("stuggle",restoredStuggle!=null?restoredStuggle:resetRequested?null:saveStuggle()); records.putByteArray("turtle",restoredTurtle!=null?restoredTurtle:resetRequested?null:saveTurtle()); records.putByteArray("missRamen",restoredMissRamen!=null?restoredMissRamen:resetRequested?null:saveMissRamen()); records.putByteArray("missInterior",restoredMissInterior!=null?restoredMissInterior:resetRequested?null:saveMissInterior()); records.putByteArray("brothWalkers",restoredBrothWalkers!=null?restoredBrothWalkers:resetRequested?null:saveBrothWalkers()); records.putByteArray("npcs",restoredNpcs!=null?restoredNpcs:resetRequested?null:saveNpcs()); records.putByteArray("npcMemory",restoredNpcMemory!=null?restoredNpcMemory:resetRequested?null:saveNpcMemory()); records.putByteArray("technocopia",restoredTechnocopia!=null?restoredTechnocopia:resetRequested?null:saveTechnocopia()); records.putByteArray("kaedama",restoredKaedama!=null?restoredKaedama:resetRequested?null:saveKaedama()); records.putByteArray("wave3Lore",restoredWave3Lore!=null?restoredWave3Lore:resetRequested?null:saveWave3Lore()); records.putByteArray("wooBoxes",restoredWooBoxes!=null?restoredWooBoxes:resetRequested?null:saveWooBoxes()); records.putByteArray("ramenPassport",restoredRamenPassport!=null?restoredRamenPassport:resetRequested?null:saveRamenPassport()); records.putByteArray("boss",restoredBoss!=null?restoredBoss:resetRequested?null:saveBossProgress()); records.putByteArray("domain",restoredDomain!=null?restoredDomain:resetRequested?null:saveDomain()); records.putByteArray("totalityWall",restoredTotalityWall!=null?restoredTotalityWall:resetRequested?null:saveTotalityWall()); records.putByteArray("worcesterCommon",restoredWorcesterCommon!=null?restoredWorcesterCommon:resetRequested?null:saveWorcesterCommon()); records.putByteArray("unionStation",restoredUnionStation!=null?restoredUnionStation:resetRequested?null:saveUnionStation()); records.putByteArray("mechanicsHall",restoredMechanicsHall!=null?restoredMechanicsHall:resetRequested?null:saveMechanicsHall()); records.putByteArray("blackstoneCanal",restoredBlackstoneCanal!=null?restoredBlackstoneCanal:resetRequested?null:saveBlackstoneCanal()); records.putByteArray("bancroftTower",restoredBancroftTower!=null?restoredBancroftTower:resetRequested?null:saveBancroftTower()); records.putByteArray("greenHillPark",restoredGreenHillPark!=null?restoredGreenHillPark:resetRequested?null:saveGreenHillPark()); records.putByteArray("antiquarianSociety",restoredAntiquarianSociety!=null?restoredAntiquarianSociety:resetRequested?null:saveAntiquarianSociety()); records.putByteArray("historicalEasterEggs",restoredHistoricalEasterEggs!=null?restoredHistoricalEasterEggs:resetRequested?null:saveHistoricalEasterEggs()); records.putByteArray("historicalMap",restoredHistoricalMap!=null?restoredHistoricalMap:resetRequested?null:saveHistoricalMap()); records.putByteArray("bettysExterior",restoredBettysExterior!=null?restoredBettysExterior:resetRequested?null:saveBettysExterior()); records.putByteArray("bettysInterior",restoredBettysInterior!=null?restoredBettysInterior:resetRequested?null:saveBettysInterior()); records.putByteArray("southbridgeNpcs",restoredSouthbridgeNpcs!=null?restoredSouthbridgeNpcs:resetRequested?null:saveSouthbridgeNpcs()); records.putByteArray("historicalNpcs",restoredHistoricalNpcs!=null?restoredHistoricalNpcs:resetRequested?null:saveHistoricalNpcs()); records.putByteArray("gear",restoredGear!=null?restoredGear:resetRequested?null:saveGear()); records.putByteArray("convergence",restoredConvergence!=null?restoredConvergence:resetRequested?null:saveConvergence()); records.putByteArray("fight",captureFight()); records.putByteArray("opening",captureOpening()); records.putByteArray("meal",captureMeal()); records.putByteArray("story",captureStory()); records.putByteArray("cat",captureCat()); records.putByteArray("weather",captureWeather()); records.putByteArray("cooking",captureCooking()); records.putByteArray("customer",captureCustomer()); records.putByteArray("world",captureWorld()); records.putByteArray("winter",captureWinter()); records.putByteArray("fortune",captureFortune()); records.putByteArray("chats",captureChats()); writeRecordsWithSpill(out,records); } out.putBoolean("paused",paused); out.putBoolean("touchPlayer",touchPlayer); out.putStringArray("identities",controllers.assignments.identities.clone()); out.putIntArray("devices",controllers.assignments.devices.clone()); out.putStringArrayList("ambiguous",new ArrayList<>(controllers.ambiguous)); out.putFloat("deadZone",controllers.deadZone); out.putFloat("global",controllers.feedback.global); out.putBoolean("globalEnabled",controllers.feedback.globallyEnabled); out.putBoolean("reduced",controllers.feedback.reduced); out.putBooleanArray("enabled",controllers.feedback.enabled.clone()); out.putFloatArray("intensity",controllers.feedback.intensity.clone()); } }
}
