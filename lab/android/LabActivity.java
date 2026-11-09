package com.ramentime.hw;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.os.SystemClock;
import android.view.Display;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;
import org.json.JSONObject;

/** Separate, permission-free laboratory. Never reads or writes game saves. */
public final class LabActivity extends Activity {
  static {
    System.loadLibrary("rtlab");
  }
  private static native String probe();
  private static native String bench(int frames);
  private static native String present(Surface surface, int frames);
  private static native void cancelPresent();
  private static native void resetPresent();
  private final ExecutorService worker = Executors.newSingleThreadExecutor();
  private TextView status;
  private Button run;
  private PowerManager power;
  private final JSONArray thermalEvents = new JSONArray();
  private PowerManager.OnThermalStatusChangedListener thermalListener;
  private boolean busy;
  private long lastHeadroomQuery = -10000;
  private volatile boolean foreground;

  @Override
  public void onCreate(Bundle state) {
    super.onCreate(state);
    power = getSystemService(PowerManager.class);
    LinearLayout column = new LinearLayout(this);
    column.setOrientation(LinearLayout.VERTICAL);
    int pad = (int) (20 * getResources().getDisplayMetrics().density);
    column.setPadding(pad, pad, pad, pad);
    TextView title = new TextView(this);
    title.setText("Ramen Hardware Lab");
    title.setTextSize(25);
    column.addView(title);
    run = new Button(this);
    run.setText("Collect capabilities + GPU smoke test");
    column.addView(run);
    Button screen = new Button(this);
    screen.setText("Run onscreen Vulkan triangle (5 seconds)");
    column.addView(screen);
    screen.setOnClickListener(v -> {
      if (!busy)
        showTriangle();
    });
    status = new TextView(this);
    status.setTextSize(16);
    status.setTextIsSelectable(true);
    column.addView(status);
    ScrollView scroll = new ScrollView(this);
    scroll.addView(column);
    setContentView(scroll);
    thermalListener = value -> {
      try {
        JSONObject e = new JSONObject();
        e.put("elapsed_ms", SystemClock.elapsedRealtime());
        e.put("status", value);
        synchronized (thermalEvents) {
          thermalEvents.put(e);
        }
      } catch (Exception ex) {
        status.setText("Thermal event error: " + ex);
      }
    };
    power.addThermalStatusListener(getMainExecutor(), thermalListener);
    run.setOnClickListener(v -> collect());
    collect();
  }

  private JSONObject platform() throws Exception {
    JSONObject p = new JSONObject();
    p.put("model", Build.MODEL);
    p.put("device", Build.DEVICE);
    p.put("fingerprint", Build.FINGERPRINT);
    p.put("android", Build.VERSION.RELEASE);
    p.put("sdk", Build.VERSION.SDK_INT);
    p.put("security_patch", Build.VERSION.SECURITY_PATCH);
    p.put("soc", Build.SOC_MODEL);
    p.put("kernel", System.getProperty("os.version"));
    p.put("uid", android.os.Process.myUid());
    ActivityManager am = getSystemService(ActivityManager.class);
    ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
    am.getMemoryInfo(mi);
    JSONObject m = new JSONObject();
    m.put("total_bytes", mi.totalMem);
    m.put("available_bytes", mi.availMem);
    m.put("low_threshold_bytes", mi.threshold);
    m.put("low", mi.lowMemory);
    m.put("java_memory_class_mb", am.getMemoryClass());
    m.put("java_max_bytes", Runtime.getRuntime().maxMemory());
    m.put("process_pss_kib", android.os.Debug.getPss());
    p.put("memory", m);
    p.put("thermal_status", power.getCurrentThermalStatus());
    // At most one headroom query per collection; button is disabled while busy.
    float headroom = Float.NaN;
    long now = SystemClock.elapsedRealtime();
    if (now - lastHeadroomQuery >= 10000) {
      headroom = power.getThermalHeadroom(10);
      lastHeadroomQuery = now;
    }
    p.put("thermal_headroom", Float.isFinite(headroom) ? (Object) headroom : JSONObject.NULL);
    p.put("performance_hint_service_present", getSystemService("performance_hint") != null);
    JSONArray modes = new JSONArray();
    Display display = getDisplay();
    for (Display.Mode mode : display.getSupportedModes()) {
      JSONObject d = new JSONObject();
      d.put("id", mode.getModeId());
      d.put("width", mode.getPhysicalWidth());
      d.put("height", mode.getPhysicalHeight());
      d.put("refresh_hz", mode.getRefreshRate());
      modes.put(d);
    }
    p.put("display_modes", modes);
    p.put("active_display_mode", display.getMode().getModeId());
    p.put("display_refresh_hz", display.getRefreshRate());
    p.put("window_width",
        getSystemService(WindowManager.class).getCurrentWindowMetrics().getBounds().width());
    p.put("window_height",
        getSystemService(WindowManager.class).getCurrentWindowMetrics().getBounds().height());
    Intent b = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
    if (b != null) {
      JSONObject battery = new JSONObject();
      battery.put("level", b.getIntExtra(BatteryManager.EXTRA_LEVEL, -1));
      battery.put("scale", b.getIntExtra(BatteryManager.EXTRA_SCALE, -1));
      battery.put("plugged", b.getIntExtra(BatteryManager.EXTRA_PLUGGED, -1));
      battery.put("temperature_tenths_c", b.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, -1));
      p.put("battery", battery);
    }
    JSONObject cpu = new JSONObject();
    read(cpu, "cpuinfo", "/proc/cpuinfo");
    read(cpu, "online", "/sys/devices/system/cpu/online");
    for (int i = 0; i < 8; i++) {
      JSONObject core = new JSONObject();
      String base = "/sys/devices/system/cpu/cpu" + i + "/";
      for (String key : new String[] {"cpuinfo_max_freq", "cpuinfo_min_freq", "scaling_cur_freq",
               "related_cpus", "scaling_governor"})
        read(core, key, base + "cpufreq/" + key);
      read(core, "capacity", base + "cpu_capacity");
      for (int cache = 0; cache < 4; cache++)
        for (String key : new String[] {"level", "type", "size", "shared_cpu_list"})
          read(core, "cache" + cache + "_" + key, base + "cache/index" + cache + "/" + key);
      cpu.put("cpu" + i, core);
    }
    p.put("cpu", cpu);
    p.put("tpu_execution", "Unknown pending runtime and model test; no inference runtime bundled");
    return p;
  }
  private void read(JSONObject out, String key, String path) throws Exception {
    JSONObject r = new JSONObject();
    try {
      r.put("value", Files.readString(new File(path).toPath()).trim());
      r.put("status", "readable");
    } catch (Exception e) {
      r.put("status", "unavailable to this app");
      r.put("error", e.getClass().getSimpleName() + ": " + e.getMessage());
    }
    out.put(key, r);
  }
  private void collect() {
    if (busy)
      return;
    busy = true;
    run.setEnabled(false);
    status.setText("Collecting ordinary-app capabilities, then rendering an offscreen triangle…");
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    worker.execute(() -> {
      try {
        JSONObject report = new JSONObject();
        report.put("schema", 1);
        report.put("utc", java.time.Instant.now().toString());
        report.put("platform_before", platform());
        report.put("vulkan", new JSONObject(probe()));
        report.put("benchmark", new JSONObject(bench(120)));
        // Do not resample headroom inside its platform rate limit.
        report.put("thermal_status_after", power.getCurrentThermalStatus());
        synchronized (thermalEvents) {
          report.put("thermal_events", new JSONArray(thermalEvents.toString()));
        }
        File target = new File(getExternalFilesDir(null), "report.json");
        Files.writeString(target.toPath(), report.toString(2), StandardCharsets.UTF_8);
        String text = "Report: " + target + "\n\n" + report.getJSONObject("benchmark").toString(2)
            + "\n\n"
            + report.getJSONObject("vulkan").optString("error",
                "Capabilities collected. These are advertised features; only the triangle/timestamp path was exercised.");
        runOnUiThread(() -> status.setText(text));
      } catch (Exception e) {
        runOnUiThread(() -> status.setText("FAILED: " + e));
      } finally {
        runOnUiThread(() -> {
          busy = false;
          run.setEnabled(true);
          getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        });
      }
    });
  }
  private void showTriangle() {
    busy = true;
    resetPresent(); // UI lifecycle owns cancellation; the worker must never reset it.
    SurfaceView surface = new SurfaceView(this);
    setContentView(surface);
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    surface.getHolder().addCallback(new SurfaceHolder.Callback() {
      private boolean started;
      public void surfaceCreated(SurfaceHolder holder) {
        if (started)
          return;
        started = true;
        holder.getSurface().setFrameRate(60, Surface.FRAME_RATE_COMPATIBILITY_FIXED_SOURCE);
        worker.execute(() -> {
          if (!foreground)
            return;
          String result;
          try {
            JSONObject before = platform();
            JSONObject report = new JSONObject(present(holder.getSurface(), 300));
            report.put("utc", java.time.Instant.now().toString());
            report.put("platform_before", before);
            report.put("platform_after", platform());
            synchronized (thermalEvents) {
              report.put("thermal_events", new JSONArray(thermalEvents.toString()));
            }
            result = report.toString(2);
            Files.writeString(new File(getExternalFilesDir(null), "screen.json").toPath(), result,
                StandardCharsets.UTF_8);
          } catch (Exception e) {
            result = "Failed to save onscreen report: " + e;
          }
          final String text = result;
          runOnUiThread(() -> {
            busy = false;
            TextView done = new TextView(LabActivity.this);
            done.setTextSize(16);
            done.setTextIsSelectable(true);
            done.setPadding(25, 65, 25, 25);
            done.setText("Onscreen test complete. Reopen the lab for another test.\n\n" + text);
            ScrollView scroll = new ScrollView(LabActivity.this);
            scroll.addView(done);
            setContentView(scroll);
            getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
          });
        });
      }
      public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {}
      public void surfaceDestroyed(SurfaceHolder holder) {
        cancelPresent();
      }
    });
  }
  @Override
  public void onStart() {
    super.onStart();
    foreground = true;
  }
  @Override
  public void onStop() {
    foreground = false;
    cancelPresent();
    super.onStop();
  }
  @Override
  public void onDestroy() {
    power.removeThermalStatusListener(thermalListener);
    cancelPresent();
    worker.shutdown();
    super.onDestroy();
  }
}
