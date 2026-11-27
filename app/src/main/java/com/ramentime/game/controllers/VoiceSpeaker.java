package com.ramentime.game.controllers;
import android.content.Context;
import android.media.AudioAttributes;
import android.speech.tts.TextToSpeech;
import android.util.Log;
import java.util.Locale;
/** One on-device reading voice for all game text (Voice milestone, C4;
 * Boss decision 2026-11-14: on-device TTS, same voice for everything).
 * Owned by GameActivity like MusicController and CuePlayer. Errors yield
 * silence, like the other audio owners: gameplay never depends on the
 * voice, and a missing TTS engine leaves the game fully playable.
 *
 * Gating (proposed defaults, recorded in DECISIONS.md as PROPOSED
 * awaiting Boss correction): the voice honors the music mute AND has
 * its own toggle, defaulting to ON, in the Settings panel. The toggle
 * lives in a "voice-settings" prefs file, never in the checkpoint save.
 * Muting or toggling off stops in-flight speech at once; re-enabling
 * does not replay the current line (the next new line speaks).
 *
 * One voice, literally: a fixed rate (VoicePolicy.SPEECH_RATE, 1.25x)
 * and pitch, the engine default voice, QUEUE_FLUSH on every utterance
 * (one at a time; a new line interrupts the current one). No
 * per-speaker variation, no queue.
 * Utterances that arrive before the engine finishes initializing are
 * held as ONE pending utterance (the latest wins); if the engine never
 * initializes, the pending utterance is dropped on close. */
final class VoiceSpeaker implements TextToSpeech.OnInitListener {
 private static final String PREFS="voice-settings";
 private static final String UTTERANCE_ID="ramen-line";
 private final Context context;
 private TextToSpeech tts;
 private boolean enabled,muted,ready,closed,loggedMissing;
 private String pending;
 VoiceSpeaker(Context owner) {
  context=owner;
  enabled=owner.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getBoolean("enabled",true);
  try { tts=new TextToSpeech(owner,this); } catch(RuntimeException error) { tts=null; Log.w("RamenVoice","TextToSpeech unavailable: "+error.getClass().getSimpleName()); }
 }
 synchronized boolean enabled() { return enabled; }
 synchronized void toggleEnabled() {
  enabled=!enabled;
  context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).edit().putBoolean("enabled",enabled).apply();
  if(!enabled) stop();
 }
 synchronized void setMuted(boolean value) { if(muted!=value) { muted=value; if(muted) stop(); } }
 synchronized void speak(String text) {
  speak(text,1.0f,1.0f);
 }
 synchronized void speak(String text,float rateScale,float pitchScale) {
  if(closed || text==null || text.isEmpty()) return;
  if(!enabled || muted) { pending=null; return; }
  if(!VoicePolicy.shouldSpeak(enabled,muted,ready,closed)) { pending=text; return; }
  pending=null;
  if(tts==null) return;
  float r=Float.isFinite(rateScale)?Math.max(0.92f,Math.min(1.08f,rateScale)):1.0f;
  float p=Float.isFinite(pitchScale)?Math.max(0.92f,Math.min(1.08f,pitchScale)):1.0f;
  try {
   tts.setSpeechRate(VoicePolicy.SPEECH_RATE*r);
   tts.setPitch(p);
   tts.speak(text,TextToSpeech.QUEUE_FLUSH,null,UTTERANCE_ID);
  } catch(RuntimeException ignored) { /* silence */ }
 }
 synchronized void stop() {
  pending=null;
  if(tts!=null && ready) { try { tts.stop(); } catch(RuntimeException ignored) { /* silence */ } }
 }
 @Override public synchronized void onInit(int status) {
  if(closed) return;
  if(status!=TextToSpeech.SUCCESS || tts==null) {
   ready=false;
   if(!loggedMissing) { loggedMissing=true; Log.w("RamenVoice","No on-device TTS engine; the game stays silent and fully playable."); }
   return;
  }
  try {
   int lang=tts.setLanguage(Locale.US);
   if(lang==TextToSpeech.LANG_MISSING_DATA || lang==TextToSpeech.LANG_NOT_SUPPORTED) {
    int fallback=tts.setLanguage(Locale.getDefault());
    if(fallback==TextToSpeech.LANG_MISSING_DATA || fallback==TextToSpeech.LANG_NOT_SUPPORTED) { /* keep the engine default voice */ }
   }
   tts.setSpeechRate(VoicePolicy.SPEECH_RATE);
   tts.setPitch(1.0f);
   tts.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build());
  } catch(RuntimeException error) { ready=false; return; }
  ready=true;
  if(pending!=null) { String text=pending; pending=null; speak(text); }
 }
 synchronized void close() {
  closed=true;
  stop();
  if(tts!=null) { try { tts.shutdown(); } catch(RuntimeException ignored) { /* silence */ } tts=null; }
 }
}
