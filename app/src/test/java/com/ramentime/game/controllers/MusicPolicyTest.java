package com.ramentime.game.controllers;
import org.junit.Test;
import static org.junit.Assert.*;
public final class MusicPolicyTest {
 @Test public void backgroundMuteFocusAndPrepareGatePlayback() {
  for(int bits=0;bits<16;bits++) {
   boolean active=(bits&1)!=0,muted=(bits&2)!=0,focus=(bits&4)!=0,prepared=(bits&8)!=0;
   assertEquals(active&&!muted&&focus&&prepared,MusicPolicy.shouldPlay(active,muted,focus,prepared));
  }
 }
 @Test public void openingSilenceCombatAndFarewell() {
  assertEquals(0,MusicPolicy.scene(false,3,false,false,0,true));
  assertEquals(2,MusicPolicy.scene(false,1,false,false,0,true));
  assertEquals(1,MusicPolicy.scene(false,2,false,false,0,true));
  assertEquals(2,MusicPolicy.scene(false,2,false,false,1,false));
  assertEquals(0,MusicPolicy.scene(false,2,true,false,1,false));
  assertEquals(0,MusicPolicy.scene(false,2,false,true,1,false));
  assertEquals(0,MusicPolicy.scene(true,1,false,false,0,true));
 }
 @Test public void distinctBundledSceneAssets() { assertEquals("music/hope-battle.ogg",MusicPolicy.asset(true)); assertEquals("music/medieval-fair-loop.ogg",MusicPolicy.asset(false)); }
}