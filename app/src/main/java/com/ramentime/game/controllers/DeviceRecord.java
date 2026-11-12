package com.ramentime.game.controllers;

import java.util.*;

/** Snapshot of one detected controller: identity, capabilities, registry state.
 * Android-free: snapshots are built from an InputDevice at the Controllers
 * boundary, so registry policy is unit-testable without android.jar.
 * Identity fields are final. The remaining fields are registry-owned state
 * that only the registry refreshes. The Android device id is session-specific
 * and is never a permanent identity: the identity string is
 * vendorId:productId:descriptor, the same scheme as Controllers.identity(). */
public final class DeviceRecord {
 public final int deviceId;
 public final String name;
 public final int vendorId;
 public final int productId;
 public final String descriptor;
 public final String identity;
 public int sources = 0;
 public int[] axes = new int[0];
 public boolean connected = true;
 public boolean hasVibrator = false;
 public boolean hasAmplitudeControl = false;
 public int slot = -1;
 public String mappingProfile = "default";
 public long lastInputMillis = 0;
 public boolean ambiguous = false;
 public String unregisteredReason = null;

 public DeviceRecord(int deviceId, String name, int vendorId, int productId, String descriptor) {
  this.deviceId = deviceId;
  this.name = name == null ? "" : name;
  this.vendorId = vendorId;
  this.productId = productId;
  this.descriptor = descriptor == null ? "" : descriptor;
  this.identity = vendorId + ":" + productId + ":" + this.descriptor;
 }

 /** Copy constructor: duplicates every field, including registry-owned state. */
 public DeviceRecord(DeviceRecord other) {
  this(other.deviceId, other.name, other.vendorId, other.productId, other.descriptor);
  sources = other.sources;
  setAxes(other.axes);
  connected = other.connected;
  hasVibrator = other.hasVibrator;
  hasAmplitudeControl = other.hasAmplitudeControl;
  slot = other.slot;
  mappingProfile = other.mappingProfile;
  lastInputMillis = other.lastInputMillis;
  ambiguous = other.ambiguous;
  unregisteredReason = other.unregisteredReason;
 }

 /** Defensive copy of the enumerated motion-axis ids, sorted for stable display and tests. */
 public void setAxes(int[] values) {
  axes = values == null ? new int[0] : values.clone();
  Arrays.sort(axes);
 }
}
