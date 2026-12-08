package com.ramentime.game.controllers;

import android.content.Context;
import android.os.Binder;
import android.os.Parcel;
import android.os.RemoteException;

/**
 * Shizuku user service hosting BtTriggerRelay in a shell-identity process.
 * Shizuku instantiates this class (Context constructor preferred, no-arg as a
 * fallback) and keeps the process alive while the game is bound. The game
 * never calls into the binder: it talks to the relay over its local socket.
 * Transaction 16777114 is Shizuku's reserved destroy call.
 */
public final class BtTriggerUserService extends Binder {
 private static final int SHIZUKU_DESTROY=16777114;
 public BtTriggerUserService() { this(null); }
 public BtTriggerUserService(Context context) {
  Context base=context;
  if(base==null) try { base=BtTriggerRelay.shellContext(); } catch(ReflectiveOperationException e) { throw new IllegalStateException(e); }
  BtTriggerRelay.start(base);
 }
 @Override protected boolean onTransact(int code,Parcel data,Parcel reply,int flags) throws RemoteException {
  if(code==SHIZUKU_DESTROY) { System.exit(0); return true; }
  return super.onTransact(code,data,reply,flags);
 }
}
