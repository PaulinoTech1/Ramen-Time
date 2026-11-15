package com.ramentime.game.controllers.wireless;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import android.util.Log;

/** Foreground service: keeps the party server alive while the game is
 * paused or the lobby is in the background. The server itself lives in
 * {@link RamenPartyHost}; this service owns only the foreground
 * lifetime and the notification. Stopping the service (End Party)
 * stops the server with it: onDestroy calls host.stop().
 *
 * <p>START_NOT_STICKY: a killed party does not restart on its own. A
 * restart would regenerate the party token and strand every connected
 * phone; the host restarts deliberately from the panel instead. */
public final class RamenPartyService extends Service {
 private static final String TAG = "RamenParty";
 private static final String CHANNEL_ID = "ramen_party";
 private static final int NOTIFICATION_ID = 1;

 public static final String ACTION_START = "com.ramentime.game.controllers.wireless.START_PARTY";
 public static final String ACTION_STOP = "com.ramentime.game.controllers.wireless.STOP_PARTY";

 @Override
 public void onCreate() {
  super.onCreate();
  NotificationManager nm = getSystemService(NotificationManager.class);
  if (nm != null && nm.getNotificationChannel(CHANNEL_ID) == null) {
   NotificationChannel channel = new NotificationChannel(CHANNEL_ID,
    "Ramen Party", NotificationManager.IMPORTANCE_LOW);
   channel.setDescription("Keeps the wireless controller server running while you play.");
   nm.createNotificationChannel(channel);
  }
 }

 @Override
 public int onStartCommand(Intent intent, int flags, int startId) {
  if (intent != null && ACTION_STOP.equals(intent.getAction())) {
   stopSelf();
   return START_NOT_STICKY;
  }
  if (!RamenPartyHost.start(this)) {
   Log.w(TAG, "service start failed; stopping");
   stopSelf();
   return START_NOT_STICKY;
  }
  Notification notification = new Notification.Builder(this, CHANNEL_ID)
   .setContentTitle("Ramen Party running")
   .setContentText("Wireless controllers can join. End Party from the lobby to stop.")
   .setSmallIcon(android.R.drawable.ic_dialog_info)
   .setOngoing(true)
   .build();
  if (Build.VERSION.SDK_INT >= 29) {
   startForeground(NOTIFICATION_ID, notification,
    ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE);
  } else {
   startForeground(NOTIFICATION_ID, notification);
  }
  return START_NOT_STICKY;
 }

 @Override
 public void onDestroy() {
  RamenPartyHost.stop();
  super.onDestroy();
 }

 @Override
 public IBinder onBind(Intent intent) {
  return null;
 }
}
