package com.ramentime.game.controllers;
import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.*;
import android.os.*;
import android.util.Log;
import java.io.IOException;
/** One offline looping player, owned by the Activity/main thread. Errors yield silence. */
final class MusicController implements AudioManager.OnAudioFocusChangeListener {
 static final String CREDITS="Medieval fair [Loop] - Woli34\nHope (Orchestral battle music) - MintoDog\nBoth CC0 1.0 Universal, from OpenGameArt.org.\nSources/licenses: music/NOTICE.txt and docs/music-attribution.md.";
 private final Context context;
 private final AudioManager audio;
 private final AudioFocusRequest request;
 private MediaPlayer player;
 private String selected="";
 private boolean active,muted,focusGranted,requested,suppressed,prepared,failed,closed;
 MusicController(Context owner) {
  context=owner; audio=(AudioManager)owner.getSystemService(Context.AUDIO_SERVICE);
  muted=owner.getSharedPreferences("music-settings",Context.MODE_PRIVATE).getBoolean("muted",false);
  request=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
   .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
   .setOnAudioFocusChangeListener(this,new Handler(Looper.getMainLooper())).setWillPauseWhenDucked(true).build();
 }
 boolean muted() { return muted; }
 void toggleMute() { muted=!muted; suppressed=false; context.getSharedPreferences("music-settings",Context.MODE_PRIVATE).edit().putBoolean("muted",muted).apply(); refresh(); }
 void active(boolean value) { if(active==value) return; active=value; if(value) suppressed=false; refresh(); }
 void scene(boolean fight) { select(MusicPolicy.asset(fight)); }
 void silence() { select(""); }
 private void select(String next) {
  if(next.equals(selected) || closed) return;
  releasePlayer(); selected=next; failed=false; refresh();
 }
 private void abandon() {
  if(audio!=null && requested) { try { audio.abandonAudioFocusRequest(request); } catch(RuntimeException ignored) {} }
  requested=false; focusGranted=false;
 }
 private void pause() { if(player!=null && prepared) { try { if(player.isPlaying()) player.pause(); } catch(RuntimeException error) { unavailable(); } } }
 private void releasePlayer() {
  MediaPlayer old=player; player=null; prepared=false;
  if(old!=null) { try { old.release(); } catch(RuntimeException ignored) {} }
 }
 private void unavailable() { failed=true; releasePlayer(); abandon(); Log.w("RamenMusic","Music unavailable; gameplay continues silently"); }
 private void refresh() {
  if(closed) return;
  if(selected.isEmpty()) { pause(); abandon(); return; }
  if(failed) { abandon(); return; }
  if(!active || muted) { pause(); abandon(); return; }
  if(!requested && !suppressed && audio!=null) {
   try { focusGranted=audio.requestAudioFocus(request)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED; requested=focusGranted; suppressed=!focusGranted; }
   catch(RuntimeException error) { suppressed=true; focusGranted=false; }
  }
  if(!focusGranted) { pause(); return; }
  if(player==null && !failed && !selected.isEmpty()) {
   try(AssetFileDescriptor fd=context.getAssets().openFd(selected)) {
    final MediaPlayer next=new MediaPlayer(); player=next;
    next.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
    next.setDataSource(fd.getFileDescriptor(),fd.getStartOffset(),fd.getLength()); next.setLooping(true); next.setVolume(.25f,.25f);
    next.setOnPreparedListener(p->{ if(player==p && !closed) { prepared=true; refresh(); } });
    next.setOnErrorListener((p,what,extra)->{ if(player==p) unavailable(); return true; }); next.prepareAsync();
   } catch(IOException | RuntimeException error) { Log.w("RamenMusic","Cannot open music asset "+selected+": "+error.getClass().getSimpleName()); unavailable(); }
  }
  if(MusicPolicy.shouldPlay(active,muted,focusGranted,prepared) && player!=null) { try { if(!player.isPlaying()) player.start(); } catch(RuntimeException error) { unavailable(); } }
 }
 @Override public void onAudioFocusChange(int change) {
  if(closed) return;
  if(change==AudioManager.AUDIOFOCUS_GAIN) { focusGranted=true; suppressed=false; refresh(); }
  else { focusGranted=false; pause(); if(change==AudioManager.AUDIOFOCUS_LOSS) { requested=false; suppressed=true; } }
 }
 void close() { active=false; abandon(); closed=true; releasePlayer(); }
}
