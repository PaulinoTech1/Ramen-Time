package com.ramentime.game.controllers;
import android.content.Context;
import android.media.AudioAttributes;
import android.speech.tts.TextToSpeech;
import android.speech.tts.Voice;
import android.util.Log;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.Set;
/** On-device reading voice for all game text (Voice milestone, C4).
 * Automatically selects the highest-quality local neural English voices
 * installed on the device, with natural 1.05x cadence, warm 0.96f base pitch,
 * and distinct per-character voices for NPCs, ramen chefs, and bosses. */
final class VoiceSpeaker implements TextToSpeech.OnInitListener {
 private static final String PREFS="voice-settings";
 private static final String PREF_VOICE="voice_name";
 private static final String PREF_CHAR_VOICES="character_voices";
 private static final String UTTERANCE_ID="ramen-line";
 private static final int MAX_VOICES=6;
 private final Context context;
 private TextToSpeech tts;
 private boolean enabled,characterVoices,muted,ready,failed,closed,loggedMissing;
 private String pending;
 private float pendingRate=1.0f,pendingPitch=1.0f;
 private boolean pendingNarrator;
 private final List<Voice> naturalVoices=new ArrayList<>();
 private int activeVoiceIndex=-1;
 VoiceSpeaker(Context owner) {
  context=owner;
  enabled=owner.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getBoolean("enabled",true);
  characterVoices=owner.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getBoolean(PREF_CHAR_VOICES,true);
  try { tts=new TextToSpeech(owner,this); } catch(RuntimeException error) { tts=null; failed=true; Log.w("RamenVoice","TextToSpeech unavailable: "+error.getClass().getSimpleName()); }
 }
 synchronized boolean enabled() { return enabled; }
 synchronized boolean ready() { return ready; }
 synchronized boolean failed() { return failed; }
 synchronized int voiceCount() { return naturalVoices.size(); }
 synchronized boolean characterVoicesEnabled() { return characterVoices; }
 synchronized void toggleEnabled() {
  enabled=!enabled;
  context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).edit().putBoolean("enabled",enabled).apply();
  if(!enabled) stop();
 }
 synchronized void toggleCharacterVoices() {
  characterVoices=!characterVoices;
  context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).edit().putBoolean(PREF_CHAR_VOICES,characterVoices).apply();
 }
 synchronized String currentVoiceLabel() {
  if(naturalVoices.isEmpty() || activeVoiceIndex<0 || activeVoiceIndex>=naturalVoices.size()) return "Default";
  return VoicePolicy.voiceDisplayName(naturalVoices.get(activeVoiceIndex).getName(),activeVoiceIndex);
 }
 synchronized void cycleVoice() { cycleVoice(1); }
 synchronized void cycleVoice(int direction) {
  if(tts==null || !ready || naturalVoices.size()<=1) return;
  activeVoiceIndex=Math.floorMod(activeVoiceIndex+(direction<0?-1:1),naturalVoices.size());
  Voice chosen=naturalVoices.get(activeVoiceIndex);
  try {
   tts.setVoice(chosen);
   context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).edit().putString(PREF_VOICE,chosen.getName()).apply();
  } catch(RuntimeException ignored) { return; }
  if(enabled && !muted) speak("Voice changed to "+currentVoiceLabel()+".");
 }
 synchronized void setMuted(boolean value) { if(muted!=value) { muted=value; if(muted) stop(); } }
 synchronized void speak(String text) {
  speak(text,1.0f,1.0f);
 }
 /** Narrator surfaces (the pause menu): UI text speaks whole in the
  * one reading voice, never character-voiced and never stripped of
  * its label. */
 synchronized void speakNarrator(String text) {
  speak(text,1.0f,1.0f,true);
 }
 synchronized void speak(String text,float rateScale,float pitchScale) {
  speak(text,rateScale,pitchScale,false);
 }
 private synchronized void speak(String text,float rateScale,float pitchScale,boolean narratorSurface) {
  if(closed || text==null || text.isEmpty()) return;
  if(!enabled || muted) { pending=null; return; }
  // A line queued before the engine is ready keeps its rate,
  // pitch, and narrator surface (audio-depth-4): a pause-menu
  // line spoken after init must not turn into character speech.
  if(!VoicePolicy.shouldSpeak(enabled,muted,ready,closed)) { pending=text; pendingRate=rateScale; pendingPitch=pitchScale; pendingNarrator=narratorSurface; return; }
  pending=null;
  if(tts==null) return;
  float r=Float.isFinite(rateScale)?Math.max(0.92f,Math.min(1.08f,rateScale)):1.0f;
  float p=Float.isFinite(pitchScale)?Math.max(0.92f,Math.min(1.08f,pitchScale)):1.0f;
  String toSpeak=text;
  try {
   String speaker=VoicePolicy.characterSpeaker(text,characterVoices,narratorSurface);
   if(!speaker.isEmpty() && !naturalVoices.isEmpty()) {
    int slot=VoicePolicy.characterVoiceSlot(speaker,naturalVoices.size());
    tts.setVoice(naturalVoices.get(slot));
    r*=VoicePolicy.characterRate(speaker);
    p*=VoicePolicy.characterPitch(speaker);
    String stripped=VoicePolicy.stripSpeakerPrefix(text);
    if(!stripped.isEmpty()) toSpeak=stripped;
   } else if(!naturalVoices.isEmpty() && activeVoiceIndex>=0 && activeVoiceIndex<naturalVoices.size()) {
    tts.setVoice(naturalVoices.get(activeVoiceIndex));
   }
   tts.setSpeechRate(Math.max(0.90f,Math.min(1.22f,VoicePolicy.SPEECH_RATE*r)));
   tts.setPitch(Math.max(0.84f,Math.min(1.10f,VoicePolicy.BASE_PITCH*p)));
   tts.speak(toSpeak,TextToSpeech.QUEUE_FLUSH,null,UTTERANCE_ID);
  } catch(RuntimeException ignored) { /* silence */ }
 }
 synchronized void stop() {
  pending=null;
  if(tts!=null && ready) { try { tts.stop(); } catch(RuntimeException ignored) { /* silence */ } }
 }
 private void selectBestNaturalVoice() {
  naturalVoices.clear();
  activeVoiceIndex=-1;
  if(tts==null) return;
  try {
   Set<Voice> available=tts.getVoices();
   if(available==null || available.isEmpty()) return;
   List<Voice> scored=new ArrayList<>();
   for(Voice v:available) {
    if(v==null || v.getLocale()==null) continue;
    boolean notInstalled=v.getFeatures()!=null && v.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED);
    int s=VoicePolicy.scoreVoice(v.getName(),v.getLocale().getLanguage(),v.getLocale().getCountry(),v.getQuality(),v.isNetworkConnectionRequired(),notInstalled);
    if(s>=0) scored.add(v);
   }
   Collections.sort(scored,(a,b)->{
    boolean aMissing=a.getFeatures()!=null && a.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED);
    boolean bMissing=b.getFeatures()!=null && b.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED);
    int sa=VoicePolicy.scoreVoice(a.getName(),a.getLocale().getLanguage(),a.getLocale().getCountry(),a.getQuality(),a.isNetworkConnectionRequired(),aMissing);
    int sb=VoicePolicy.scoreVoice(b.getName(),b.getLocale().getLanguage(),b.getLocale().getCountry(),b.getQuality(),b.isNetworkConnectionRequired(),bMissing);
    if(sb!=sa) return Integer.compare(sb,sa);
    return a.getName().compareTo(b.getName());
   });
   for(int i=0;i<scored.size() && i<MAX_VOICES;i++) naturalVoices.add(scored.get(i));
   if(naturalVoices.isEmpty()) return;
   String saved=context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getString(PREF_VOICE,null);
   activeVoiceIndex=0;
   if(saved!=null) {
    for(int i=0;i<naturalVoices.size();i++) {
     if(saved.equals(naturalVoices.get(i).getName())) { activeVoiceIndex=i; break; }
    }
   }
   tts.setVoice(naturalVoices.get(activeVoiceIndex));
  } catch(RuntimeException error) {
   Log.w("RamenVoice","Voice ranking fallback: "+error.getClass().getSimpleName());
  }
 }
 @Override public synchronized void onInit(int status) {
  if(closed) return;
  if(status!=TextToSpeech.SUCCESS || tts==null) {
   ready=false; failed=true;
   if(!loggedMissing) { loggedMissing=true; Log.w("RamenVoice","No on-device TTS engine; the game stays silent and fully playable."); }
   return;
  }
  try {
   int lang=tts.setLanguage(Locale.US);
   if(lang==TextToSpeech.LANG_MISSING_DATA || lang==TextToSpeech.LANG_NOT_SUPPORTED) {
    int fallback=tts.setLanguage(Locale.getDefault());
    if(fallback==TextToSpeech.LANG_MISSING_DATA || fallback==TextToSpeech.LANG_NOT_SUPPORTED) { /* keep the engine default voice */ }
   }
   selectBestNaturalVoice();
   tts.setSpeechRate(VoicePolicy.SPEECH_RATE);
   tts.setPitch(VoicePolicy.BASE_PITCH);
   tts.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build());
  } catch(RuntimeException error) { ready=false; failed=true; return; }
  ready=true;
  if(pending!=null) { String text=pending; float r=pendingRate,p=pendingPitch; boolean n=pendingNarrator; pending=null; speak(text,r,p,n); }
 }
 synchronized void close() {
  closed=true;
  stop();
  if(tts!=null) { try { tts.shutdown(); } catch(RuntimeException ignored) { /* silence */ } tts=null; }
 }
}
