package com.ramentime.game.controllers;

import java.util.*;
/** Pure assignment policy: disconnected slots are reserved until explicitly released. */
public final class Assignments {
 public static final int LIMIT=12;
 public final String[] identities=new String[LIMIT];
 public final int[] devices={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
 public int slot(int device) { if(device<0) return -1; for(int i=0;i<LIMIT;i++) if(devices[i]==device) return i; return -1; } // -1 is the disconnected marker, never a device
 public int join(int device,String identity,boolean unique) {
  if(device<0 || identity==null || identity.isBlank()) return -1; // fail closed: no phantom joins
  int existing=slot(device); if(existing>=0) return existing;
  if(unique) for(int i=0;i<LIMIT;i++) if(identity.equals(identities[i]) && devices[i]<0) { devices[i]=device; return i; }
  for(int i=0;i<LIMIT;i++) if(identities[i]==null) { identities[i]=identity; devices[i]=device; return i; }
  return -1;
 }
 /** The reserved-disconnected slot holding this identity, or -1. The
  * join path names it when an ambiguous twin takes a fresh slot, so
  * the still-reserved slot is stated instead of silently bypassed.
  * Fail-closed policy unchanged: naming never reclaims. */
 public int reservedSlotFor(String identity) {
  if(identity==null || identity.isBlank()) return -1;
  for(int i=0;i<LIMIT;i++) if(devices[i]<0 && identity.equals(identities[i])) return i;
  return -1;
 }
 public boolean reclaim(int player,int device,String identity) {
  if(player<0 || player>=LIMIT || device<0 || identity==null || identity.isBlank() || devices[player]>=0 || slot(device)>=0 || !identity.equals(identities[player])) return false;
  devices[player]=device; return true;
 }
 public void disconnect(int device) { int p=slot(device); if(p>=0) devices[p]=-1; }
 public void release(int player) { if(player<0 || player>=LIMIT) return; identities[player]=null; devices[player]=-1; }
 // G-068: release every reserved slot whose device is gone (identity kept,
 // no live device: a stale reservation, e.g. a virtual pad from an earlier
 // session that never reconnected). Connected slots are untouched, and a
 // reserved slot is still reclaimable until this runs. Returns how many
 // slots were released. New Game is the caller: a fresh campaign starts
 // with no party, so stale reservations must not ride into the opening
 // fight as DISCONNECTED presence (boss scaling, HUD, and the wipe check
 // all count presence). Continue and the Boss Suite never call this.
 public int releaseReserved() { int n=0; for(int p=0;p<LIMIT;p++) if(identities[p]!=null && devices[p]<0) { release(p); n++; } return n; }
}

