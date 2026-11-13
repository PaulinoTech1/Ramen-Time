package android.hardware.input;

import android.os.Handler;
import java.util.*;

/** Fake Android InputManager for the Stage H-virtual harness. Records
 * listener registration; the harness drives enumeration callbacks by
 * calling the listener methods on the Controllers instance directly
 * (they are public), exactly as the framework would after a registry
 * change. Never shipped; see android/content/Context.java. */
public final class InputManager {
 public interface InputDeviceListener {
  void onInputDeviceAdded(int deviceId);
  void onInputDeviceChanged(int deviceId);
  void onInputDeviceRemoved(int deviceId);
 }

 private final List<InputDeviceListener> listeners = new ArrayList<>();

 public void registerInputDeviceListener(InputDeviceListener listener, Handler handler) {
  if (listener != null && !listeners.contains(listener)) listeners.add(listener);
 }
 public void unregisterInputDeviceListener(InputDeviceListener listener) {
  listeners.remove(listener);
 }

 /** Stub-only: the registered listeners, for harness assertions. */
 public List<InputDeviceListener> testListeners() { return new ArrayList<>(listeners); }
}
