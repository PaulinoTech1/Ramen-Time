package com.ramentime.game.controllers;

import java.util.*;
/** Pure assignment policy: disconnected slots are reserved until explicitly released. */
public final class Assignments {
 public static final int LIMIT=12;
 public final String[] identities=new String[LIMIT];
 public final int[] devices={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
 public int slot(int device) { for(int i=0;i<LIMIT;i++) if(devices[i]==device) return i; return -1; }
 public int join(int device,String identity,boolean unique) {
  int existing=slot(device); if(existing>=0) return existing;
  if(unique) for(int i=0;i<LIMIT;i++) if(identity.equals(identities[i]) && devices[i]<0) { devices[i]=device; return i; }
  for(int i=0;i<LIMIT;i++) if(identities[i]==null) { identities[i]=identity; devices[i]=device; return i; }
  return -1;
 }
 public boolean reclaim(int player,int device,String identity) {
  if(player<0 || player>=LIMIT || devices[player]>=0 || slot(device)>=0 || !identity.equals(identities[player])) return false;
  devices[player]=device; return true;
 }
 public void disconnect(int device) { int p=slot(device); if(p>=0) devices[p]=-1; }
 public void release(int player) { identities[player]=null; devices[player]=-1; }
}

